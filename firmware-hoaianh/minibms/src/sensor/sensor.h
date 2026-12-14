/**
 * @file    sensor.h
 * @brief   Đọc cảm biến trên node đo: điện áp qua ADC (GPIO34) và DS18B20 (GPIO15).
 *          DS18B20 đọc KHÔNG CHẶN: ra lệnh đo, quay lại lấy kết quả sau CFG_DS18B20_CONV_MS.
 */
#ifndef MINIBMS_SENSOR_H
#define MINIBMS_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

void     sensor_init(void);

/** Gọi mỗi vòng loop(): chạy máy trạng thái DS18B20 (không bao giờ chờ 750 ms). */
void     sensor_service(uint32_t now_ms);

/** Đọc điện áp pin (mV), trung bình CFG_ADC_SAMPLES mẫu, đã qua cầu chia + hiệu chuẩn. */
uint16_t sensor_read_vbat_mv(void);

/** Nhiệt độ đã lọc (0,01 °C), PROTO_TEMP_INVALID nếu lỗi. */
int16_t  sensor_get_temp_c01(void);

/** true nếu đang tìm thấy DS18B20 trên bus OneWire. */
bool     sensor_temp_present(void);

#endif /* MINIBMS_SENSOR_H */
