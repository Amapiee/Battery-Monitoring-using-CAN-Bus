/**
 * @file    sensor_conv.h
 * @brief   Quy đổi số đo (C thuần, test được trên PC):
 *          - mV tại chân ADC -> mV điện áp pin (cầu chia + hiệu chuẩn)
 *          - giá trị thô DS18B20 (1/128 °C) -> 0,01 °C
 *          - bộ lọc lỗi nhiệt độ: loại 85 °C lúc cấp nguồn, xác nhận lỗi N lần
 */
#ifndef MINIBMS_SENSOR_CONV_H
#define MINIBMS_SENSOR_CONV_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Giá trị DallasTemperature trả về khi mất cảm biến / lỗi CRC (DEVICE_DISCONNECTED_RAW) */
#define SCONV_DS18B20_RAW_DISCONNECTED  (-7040)
/* Giá trị thanh ghi nhiệt của DS18B20 ngay sau khi cấp nguồn: +85,00 °C */
#define SCONV_DS18B20_POWER_ON_C01      8500

typedef struct
{
    int16_t last_valid_c01;
    bool    have_valid;
    uint8_t fail_cnt;
    int16_t output_c01;     /* giá trị gửi đi; PROTO_TEMP_INVALID nếu lỗi */
} sconv_temp_filter_t;

/** mV ở chân ADC -> mV pin. Kết quả kẹp trong [0, 65535]. */
uint16_t sconv_vbat_mv(uint32_t adc_pin_mv);

/** raw 1/128 °C -> 0,01 °C (làm tròn), cộng CFG_TEMP_OFFSET_C01.
 *  Trả về PROTO_TEMP_INVALID nếu mất kết nối hoặc ngoài dải -55..+125 °C. */
int16_t sconv_temp_raw128_to_c01(int32_t raw128);

void    sconv_temp_filter_init(sconv_temp_filter_t *f);

/** Cập nhật với một lần đọc (có thể là PROTO_TEMP_INVALID). Trả về output_c01. */
int16_t sconv_temp_filter_update(sconv_temp_filter_t *f, int16_t sample_c01);

/** true nếu đã đủ CFG_TEMP_FAIL_CONFIRM lần lỗi liên tiếp. */
bool    sconv_temp_filter_failed(const sconv_temp_filter_t *f);

#ifdef __cplusplus
}
#endif

#endif /* MINIBMS_SENSOR_CONV_H */
