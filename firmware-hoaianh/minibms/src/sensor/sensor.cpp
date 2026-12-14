/**
 * @file    sensor.cpp
 * @brief   Phần cứng cảm biến của node đo (Arduino).
 */
#include "sensor/sensor.h"

#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>

#include "config.h"
#include "protocol/protocol.h"
#include "sensor/sensor_conv.h"

namespace
{
OneWire             s_one_wire(CFG_PIN_DS18B20);
DallasTemperature   s_ds(&s_one_wire);
DeviceAddress       s_addr;
sconv_temp_filter_t s_filter;

bool     s_present      = false;
bool     s_conv_pending = false;
uint32_t s_conv_start_ms   = 0u;
uint32_t s_last_detect_ms  = 0u;

bool detect_sensor()
{
    bool found = false;
    s_ds.begin();
    if (s_ds.getDeviceCount() > 0u)
    {
        if (s_ds.getAddress(s_addr, 0u))
        {
            (void)s_ds.setResolution(s_addr, static_cast<uint8_t>(CFG_DS18B20_RES_BITS));
            s_ds.setWaitForConversion(false);   /* chế độ không chặn */
            found = true;
        }
    }
    return found;
}
} // namespace

void sensor_init(void)
{
    analogReadResolution(12);
    analogSetPinAttenuation(CFG_PIN_VBAT_ADC, ADC_11db);   /* dải đo ~0..3,1 V */

    sconv_temp_filter_init(&s_filter);
    s_present        = detect_sensor();
    s_conv_pending   = false;
    s_last_detect_ms = millis();
}

void sensor_service(uint32_t now_ms)
{
    if (!s_present)
    {
        /* Mất cảm biến: thử dò lại định kỳ (cắm lại nóng vẫn chạy). */
        if ((uint32_t)(now_ms - s_last_detect_ms) >= CFG_TEMP_REDETECT_MS)
        {
            s_last_detect_ms = now_ms;
            s_present = detect_sensor();
            s_conv_pending = false;
            if (!s_present)
            {
                (void)sconv_temp_filter_update(&s_filter, PROTO_TEMP_INVALID);
            }
        }
        return;
    }

    if (!s_conv_pending)
    {
        (void)s_ds.requestTemperaturesByAddress(s_addr);   /* trả về ngay */
        s_conv_start_ms = now_ms;
        s_conv_pending  = true;
    }
    else if ((uint32_t)(now_ms - s_conv_start_ms) >= CFG_DS18B20_CONV_MS)
    {
        const int32_t raw = static_cast<int32_t>(s_ds.getTemp(s_addr));   /* đơn vị 1/128 °C */
        (void)sconv_temp_filter_update(&s_filter, sconv_temp_raw128_to_c01(raw));
        s_conv_pending = false;

        if (sconv_temp_filter_failed(&s_filter))
        {
            /* lỗi liên tiếp: coi như mất cảm biến, chuyển sang dò lại */
            s_present        = false;
            s_last_detect_ms = now_ms;
        }
    }
    else
    {
        /* đang chờ chuyển đổi: không làm gì, không chặn */
    }
}

uint16_t sensor_read_vbat_mv(void)
{
    uint32_t sum = 0u;
    for (uint32_t i = 0u; i < CFG_ADC_SAMPLES; i++)
    {
        /* analogReadMilliVolts dùng hệ số hiệu chuẩn eFuse của từng chip */
        sum += static_cast<uint32_t>(analogReadMilliVolts(CFG_PIN_VBAT_ADC));
    }
    return sconv_vbat_mv(sum / CFG_ADC_SAMPLES);
}

int16_t sensor_get_temp_c01(void)
{
    return s_filter.output_c01;
}

bool sensor_temp_present(void)
{
    return s_present;
}
