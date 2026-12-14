/**
 * @file    can_bus.cpp
 * @brief   TWAI (CAN của ESP32).
 *
 * Bit timing TWAI_TIMING_CONFIG_500KBITS (APB 80 MHz):
 *   BRP = 8 -> Tq = 100 ns; 1 bit = 1 (sync) + 15 (TSEG1) + 4 (TSEG2) = 20 Tq = 2 µs
 *   -> 500 kbit/s, điểm lấy mẫu 16/20 = 80 %.
 */
#include "can_bus/can_bus.h"

#include <Arduino.h>
#include <string.h>

#include "driver/twai.h"

#include "config.h"

namespace
{
bool        s_installed  = false;
bool        s_started    = false;
bool        s_recovering = false;
twai_state_t s_state     = TWAI_STATE_STOPPED;
can_stats_t s_stats      = {};
} // namespace

bool can_init(void)
{
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        static_cast<gpio_num_t>(CFG_PIN_CAN_TX),
        static_cast<gpio_num_t>(CFG_PIN_CAN_RX),
        TWAI_MODE_NORMAL);
    g_config.tx_queue_len = CFG_CAN_TX_QUEUE_LEN;
    g_config.rx_queue_len = CFG_CAN_RX_QUEUE_LEN;

    const twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
    const twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK)
    {
        return false;
    }
    s_installed = true;

    if (twai_start() != ESP_OK)
    {
        return false;
    }
    s_started = true;
    s_state   = TWAI_STATE_RUNNING;
    return true;
}

bool can_send(uint32_t id, const uint8_t data[], uint8_t dlc)
{
    if ((!s_started) || (s_state != TWAI_STATE_RUNNING) || (dlc > 8u) ||
        ((data == nullptr) && (dlc > 0u)))
    {
        s_stats.tx_fail++;
        return false;
    }

    twai_message_t msg = {};
    msg.identifier       = id & 0x7FFu;   /* CAN 2.0A: 11 bit */
    msg.data_length_code = dlc;
    if (dlc > 0u)
    {
        (void)memcpy(msg.data, data, dlc);
    }

    esp_err_t err = twai_transmit(&msg, 0);   /* không chờ */
    if (err == ESP_ERR_TIMEOUT)
    {
        /* Hàng đợi đầy (thường do không có node nào ACK): bỏ khung cũ để
         * khi bus thông lại thì khung đầu tiên đi ra là dữ liệu MỚI. */
        (void)twai_clear_transmit_queue();
        err = twai_transmit(&msg, 0);
    }

    if (err == ESP_OK)
    {
        s_stats.tx_ok++;
        return true;
    }
    s_stats.tx_fail++;
    return false;
}

bool can_receive(uint32_t *id, uint8_t data[], uint8_t *dlc)
{
    if ((!s_installed) || (id == nullptr) || (data == nullptr) || (dlc == nullptr))
    {
        return false;
    }

    twai_message_t msg;
    /* bỏ qua khung 29 bit / RTR, lấy khung chuẩn đầu tiên */
    for (uint32_t guard = 0u; guard < CFG_CAN_RX_QUEUE_LEN; guard++)
    {
        if (twai_receive(&msg, 0) != ESP_OK)
        {
            return false;
        }
        if ((msg.extd != 0u) || (msg.rtr != 0u) || (msg.data_length_code > 8u))
        {
            s_stats.rx_ignored++;
            continue;
        }
        *id  = msg.identifier;
        *dlc = msg.data_length_code;
        (void)memcpy(data, msg.data, msg.data_length_code);
        s_stats.rx_ok++;
        return true;
    }
    return false;
}

void can_service(void)
{
    if (!s_installed)
    {
        return;
    }

    twai_status_info_t info;
    if (twai_get_status_info(&info) != ESP_OK)
    {
        return;
    }

    s_state                = info.state;
    s_stats.tx_err_counter = info.tx_error_counter;
    s_stats.rx_err_counter = info.rx_error_counter;
    s_stats.rx_missed      = info.rx_missed_count;
    s_stats.bus_errors     = info.bus_error_count;

    switch (info.state)
    {
        case TWAI_STATE_BUS_OFF:
            /* TEC > 255: controller tự rời bus. Phải chủ động xin phục hồi,
             * nếu không node sẽ "chết" cho tới khi reset. */
            if (!s_recovering)
            {
                if (twai_initiate_recovery() == ESP_OK)
                {
                    s_recovering = true;
                    s_stats.bus_off_count++;
                }
            }
            break;

        case TWAI_STATE_STOPPED:
            /* Phục hồi xong (đã thấy 128 x 11 bit lặn) -> driver ở STOPPED, start lại. */
            if (s_recovering || s_started)
            {
                if (twai_start() == ESP_OK)
                {
                    s_recovering = false;
                    s_state      = TWAI_STATE_RUNNING;
                }
            }
            break;

        case TWAI_STATE_RECOVERING:
        case TWAI_STATE_RUNNING:
        default:
            break;
    }
}

void can_get_stats(can_stats_t *out)
{
    if (out != nullptr)
    {
        *out = s_stats;
    }
}

const char *can_state_str(void)
{
    const char *name = "N/A";
    if (s_installed)
    {
        switch (s_state)
        {
            case TWAI_STATE_RUNNING:    name = "RUN";    break;
            case TWAI_STATE_STOPPED:    name = "STOP";   break;
            case TWAI_STATE_BUS_OFF:    name = "BUSOFF"; break;
            case TWAI_STATE_RECOVERING: name = "RECOV";  break;
            default:                    name = "?";      break;
        }
    }
    return name;
}
