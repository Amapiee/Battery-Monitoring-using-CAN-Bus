/**
 * @file    main.cpp
 * @brief   Mini BMS – chọn vai trò node lúc biên dịch:
 *            -DNODE_SENSOR=1  : node đo (vai CCGM)  – env sensor_node
 *            -DNODE_MONITOR=1 : node giám sát (vai G1) – env monitor_node
 *
 * Cả 2 node đều chạy kiểu "super-loop" không chặn: mỗi việc có chu kỳ riêng,
 * kiểm tra bằng millis() và phép trừ không dấu; không dùng delay().
 */
#include <Arduino.h>
#include <esp_system.h>
#include <stdio.h>

#include "config.h"
#include "can_bus/can_bus.h"
#include "diagnostics/diag.h"
#include "protocol/protocol.h"
#include "watchdog/watchdog.h"

#if defined(NODE_SENSOR) && defined(NODE_MONITOR)
#error "Chỉ được định nghĩa một trong NODE_SENSOR hoặc NODE_MONITOR"
#endif
#if !defined(NODE_SENSOR) && !defined(NODE_MONITOR)
#error "Hãy build bằng env sensor_node hoặc monitor_node (thiếu NODE_SENSOR/NODE_MONITOR)"
#endif

namespace
{
/* Trả về true mỗi khi đủ một chu kỳ. Nếu bị trễ quá 1 chu kỳ thì đồng bộ lại
 * với hiện tại thay vì "đuổi" nhiều lần liên tiếp. */
bool period_due(uint32_t now_ms, uint32_t *last_ms, uint32_t period_ms)
{
    bool due = false;
    if ((uint32_t)(now_ms - *last_ms) >= period_ms)
    {
        *last_ms += period_ms;
        if ((uint32_t)(now_ms - *last_ms) >= period_ms)
        {
            *last_ms = now_ms;
        }
        due = true;
    }
    return due;
}

const char *reset_reason_str(esp_reset_reason_t r)
{
    const char *s;
    switch (r)
    {
        case ESP_RST_POWERON:   s = "POWERON";   break;
        case ESP_RST_SW:        s = "SW";        break;
        case ESP_RST_PANIC:     s = "PANIC";     break;
        case ESP_RST_INT_WDT:   s = "INT_WDT";   break;
        case ESP_RST_TASK_WDT:  s = "TASK_WDT";  break;
        case ESP_RST_WDT:       s = "WDT";       break;
        case ESP_RST_BROWNOUT:  s = "BROWNOUT";  break;
        case ESP_RST_DEEPSLEEP: s = "DEEPSLEEP"; break;
        case ESP_RST_EXT:       s = "EXT";       break;
        default:                s = "OTHER";     break;
    }
    return s;
}

void format_temp(char *buf, size_t len, int16_t t_c01)
{
    if (t_c01 == PROTO_TEMP_INVALID)
    {
        (void)snprintf(buf, len, "ERR");
    }
    else
    {
        const int32_t t   = t_c01;
        const int32_t mag = (t < 0) ? -t : t;
        (void)snprintf(buf, len, "%s%ld.%02ld", (t < 0) ? "-" : "",
                       static_cast<long>(mag / 100), static_cast<long>(mag % 100));
    }
}

void serial_begin(const char *role)
{
    Serial.setTxBufferSize(1024);   /* log không chặn loop() khi buffer chưa đầy */
    Serial.begin(CFG_SERIAL_BAUD);
    Serial.println();
    Serial.printf("=== MINI BMS | %s | reset=%s ===\n", role,
                  reset_reason_str(esp_reset_reason()));
}
} // namespace

/* =========================================================================
 *                         NODE ĐO (CCGM)
 * ========================================================================= */
#if defined(NODE_SENSOR)

#include "sensor/sensor.h"

namespace
{
uint32_t s_last_meas_ms = 0u;
uint32_t s_last_hb_ms   = 0u;
uint32_t s_last_log_ms  = 0u;
uint8_t  s_meas_counter = 0u;
uint8_t  s_hb_counter   = 0u;
bool     s_can_ok       = false;

proto_meas_t   s_last_meas   = {};
proto_status_t s_last_status = {};
bool           s_have_status = false;

void send_measurement()
{
    uint8_t data[PROTO_MAX_DLC];
    s_last_meas.voltage_mv = sensor_read_vbat_mv();
    s_last_meas.temp_c01   = sensor_get_temp_c01();
    s_last_meas.counter    = s_meas_counter;
    const uint8_t dlc = proto_encode_meas(&s_last_meas, data);
    (void)can_send(CFG_CAN_ID_MEAS, data, dlc);
    s_meas_counter = static_cast<uint8_t>(s_meas_counter + 1u);   /* 255 -> 0 */
}

void send_heartbeat()
{
    uint8_t data[PROTO_MAX_DLC];
    proto_heartbeat_t hb;
    hb.counter      = s_hb_counter;
    hb.temp_present = sensor_temp_present();
    const uint8_t dlc = proto_encode_heartbeat(&hb, data);
    (void)can_send(CFG_CAN_ID_HEARTBEAT, data, dlc);
    s_hb_counter = static_cast<uint8_t>(s_hb_counter + 1u);
}

void receive_frames()
{
    uint32_t id;
    uint8_t  data[PROTO_MAX_DLC];
    uint8_t  dlc;
    for (uint32_t n = 0u; n < CFG_CAN_MAX_RX_PER_LOOP; n++)
    {
        if (!can_receive(&id, data, &dlc))
        {
            break;
        }
        if (id == CFG_CAN_ID_STATUS)
        {
            proto_status_t st;
            if (proto_decode_status(data, dlc, &st))
            {
                s_last_status = st;
                s_have_status = true;
            }
        }
    }
}

void log_line()
{
    char t_txt[16];
    char f_txt[48];
    can_stats_t cs;
    can_get_stats(&cs);
    format_temp(t_txt, sizeof(t_txt), s_last_meas.temp_c01);

    Serial.printf("TX | U=%u mV T=%s C cnt=%u sens=%u | tx_ok=%lu tx_fail=%lu | can=%s tec=%lu rec=%lu",
                  static_cast<unsigned>(s_last_meas.voltage_mv), t_txt,
                  static_cast<unsigned>(s_last_meas.counter),
                  sensor_temp_present() ? 1u : 0u,
                  static_cast<unsigned long>(cs.tx_ok), static_cast<unsigned long>(cs.tx_fail),
                  can_state_str(),
                  static_cast<unsigned long>(cs.tx_err_counter),
                  static_cast<unsigned long>(cs.rx_err_counter));
    if (s_have_status)
    {
        (void)diag_faults_to_str(s_last_status.fault_mask, f_txt, sizeof(f_txt));
        Serial.printf(" | mon=%s relay=%s faults=%s",
                      diag_level_str(s_last_status.level),
                      s_last_status.relay_closed ? "ON" : "OFF", f_txt);
    }
    Serial.println();
}
} // namespace

void setup()
{
    serial_begin("SENSOR NODE (CCGM)");
    sensor_init();
    s_can_ok = can_init();
    if (!s_can_ok)
    {
        Serial.println("ERR | can_init that bai - kiem tra GPIO5/4 va SN65HVD230");
    }
    if (!wdt_init(CFG_WDT_TIMEOUT_MS))
    {
        Serial.println("ERR | wdt_init that bai");
    }
    const uint32_t now = millis();
    s_last_meas_ms = now;
    s_last_hb_ms   = now;
    s_last_log_ms  = now;
}

void loop()
{
    const uint32_t now = millis();
    wdt_feed();

    sensor_service(now);
    can_service();
    receive_frames();

    if (period_due(now, &s_last_meas_ms, CFG_MEAS_PERIOD_MS))
    {
        send_measurement();
    }
    if (period_due(now, &s_last_hb_ms, CFG_HB_PERIOD_MS))
    {
        send_heartbeat();
    }
    if (period_due(now, &s_last_log_ms, CFG_LOG_PERIOD_MS))
    {
        log_line();
    }
}

/* =========================================================================
 *                         NODE GIÁM SÁT (G1)
 * ========================================================================= */
#elif defined(NODE_MONITOR)

#include "alert/alert.h"
#include "display/display.h"
#include "monitoring/monitor_logic.h"

namespace
{
mon_state_t  s_mon;
mon_output_t s_out      = {};
mon_output_t s_sent_out = {};
bool         s_sent_once = false;

uint32_t s_last_status_ms  = 0u;
uint32_t s_last_display_ms = 0u;
uint32_t s_last_log_ms     = 0u;
uint8_t  s_status_counter  = 0u;
bool     s_can_ok          = false;

void receive_frames(uint32_t now)
{
    uint32_t id;
    uint8_t  data[PROTO_MAX_DLC];
    uint8_t  dlc;
    for (uint32_t n = 0u; n < CFG_CAN_MAX_RX_PER_LOOP; n++)
    {
        if (!can_receive(&id, data, &dlc))
        {
            break;
        }
        if (id == CFG_CAN_ID_MEAS)
        {
            proto_meas_t m;
            if (proto_decode_meas(data, dlc, &m))
            {
                mon_on_meas(&s_mon, &m, now);
            }
            else
            {
                mon_on_bad_frame(&s_mon);
            }
        }
        else if (id == CFG_CAN_ID_HEARTBEAT)
        {
            proto_heartbeat_t hb;
            if (proto_decode_heartbeat(data, dlc, &hb))
            {
                mon_on_heartbeat(&s_mon, &hb, now);
            }
            else
            {
                mon_on_bad_frame(&s_mon);
            }
        }
        else
        {
            /* ID khác: bỏ qua */
        }
    }
}

bool output_changed(const mon_output_t *a, const mon_output_t *b)
{
    return (a->level != b->level) || (a->faults != b->faults) ||
           (a->relay_closed != b->relay_closed);
}

void send_status()
{
    uint8_t data[PROTO_MAX_DLC];
    proto_status_t st;
    st.level        = s_out.level;
    st.fault_mask   = s_out.faults;
    st.relay_closed = s_out.relay_closed;
    st.counter      = s_status_counter;
    const uint8_t dlc = proto_encode_status(&st, data);
    (void)can_send(CFG_CAN_ID_STATUS, data, dlc);
    s_status_counter = static_cast<uint8_t>(s_status_counter + 1u);
    s_sent_out  = s_out;
    s_sent_once = true;
}

void update_display()
{
    display_data_t d;
    d.have_meas        = s_mon.have_meas;
    d.voltage_mv       = s_mon.voltage_mv;
    d.temp_c01         = s_mon.temp_c01;
    d.level            = s_out.level;
    d.faults           = s_out.faults;
    d.relay_closed     = alert_relay_closed();
    d.waiting_recovery = s_out.waiting_recovery;
    d.ror_c01ps        = s_mon.ror_rate_c01ps;
    d.ror_valid        = s_mon.ror_rate_valid;
    d.can_state        = can_state_str();
    display_show(&d);
}

void log_line()
{
    char t_txt[16];
    char f_txt[64];
    can_stats_t cs;
    can_get_stats(&cs);
    format_temp(t_txt, sizeof(t_txt), s_mon.temp_c01);
    (void)diag_faults_to_str(s_out.faults, f_txt, sizeof(f_txt));

    Serial.printf("RX | U=%u mV T=%s C cnt=%u | lvl=%s relay=%s faults=%s ok=%u ror=%ld | "
                  "rx=%lu hb=%lu lost=%lu bad=%lu | can=%s tec=%lu rec=%lu boff=%lu\n",
                  static_cast<unsigned>(s_mon.voltage_mv), t_txt,
                  static_cast<unsigned>(s_mon.last_counter),
                  diag_level_str(s_out.level),
                  alert_relay_closed() ? "ON" : (s_out.waiting_recovery ? "WAIT" : "OFF"),
                  f_txt, static_cast<unsigned>(s_mon.ok_cnt),
                  static_cast<long>(s_mon.ror_rate_c01ps),
                  static_cast<unsigned long>(s_mon.rx_meas),
                  static_cast<unsigned long>(s_mon.rx_hb),
                  static_cast<unsigned long>(s_mon.lost_frames),
                  static_cast<unsigned long>(s_mon.bad_frames),
                  can_state_str(),
                  static_cast<unsigned long>(cs.tx_err_counter),
                  static_cast<unsigned long>(cs.rx_err_counter),
                  static_cast<unsigned long>(cs.bus_off_count));
}
} // namespace

void setup()
{
    alert_init();            /* rơ-le NHẢ trước tiên (fail-safe) */
    serial_begin("MONITOR NODE (G1)");

    if (!display_init())
    {
        Serial.println("WARN | khong thay OLED 0x3C - van chay tiep khong hien thi");
    }
    s_can_ok = can_init();
    if (!s_can_ok)
    {
        /* Không cần xử lý riêng: không có khung -> CAN_DATA/CAN_HB timeout -> TRIP */
        Serial.println("ERR | can_init that bai - kiem tra GPIO5/4 va SN65HVD230");
    }

    const uint32_t now = millis();
    mon_init(&s_mon, now);
    mon_get_output(&s_mon, &s_out);
    s_last_status_ms  = now;
    s_last_display_ms = now;
    s_last_log_ms     = now;

    if (!wdt_init(CFG_WDT_TIMEOUT_MS))
    {
        Serial.println("ERR | wdt_init that bai");
    }
}

void loop()
{
    const uint32_t now = millis();
    wdt_feed();

    can_service();
    receive_frames(now);
    mon_tick(&s_mon, now);
    mon_get_output(&s_mon, &s_out);

    /* Tác động an toàn trước, hiển thị sau */
    alert_set_relay(s_out.relay_closed);
    alert_update(s_out.level, now);

    const bool periodic = period_due(now, &s_last_status_ms, CFG_STATUS_PERIOD_MS);
    if (periodic || (!s_sent_once) || output_changed(&s_out, &s_sent_out))
    {
        send_status();
    }

    if (period_due(now, &s_last_display_ms, CFG_DISPLAY_PERIOD_MS))
    {
        update_display();
    }
    if (period_due(now, &s_last_log_ms, CFG_LOG_PERIOD_MS))
    {
        log_line();
    }
}

#endif /* NODE_SENSOR / NODE_MONITOR */
