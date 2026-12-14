/**
 * @file    config.h
 * @brief   Toàn bộ cấu hình của Mini BMS: chân, ngưỡng, chu kỳ, CAN ID.
 *
 * File này được dùng chung bởi code C (logic thuần, test được trên PC)
 * và code C++ (Arduino). Chỉ dùng #define và kiểu chuẩn để tương thích cả hai.
 *
 * Quy ước đơn vị:
 *   - Điện áp:  mV   (uint16_t)
 *   - Nhiệt độ: 0,01 °C (int16_t), ví dụ 25,31 °C -> 2531
 *   - Thời gian: ms  (uint32_t, so sánh bằng phép trừ không dấu)
 */
#ifndef MINIBMS_CONFIG_H
#define MINIBMS_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

/* ======================================================================
 * 1. Chân GPIO (ESP32 DevKit V1)
 * ====================================================================== */
#define CFG_PIN_CAN_TX          5    /* -> SN65HVD230 TXD (cả 2 node)          */
#define CFG_PIN_CAN_RX          4    /* <- SN65HVD230 RXD (cả 2 node)          */

/* Node đo */
#define CFG_PIN_DS18B20         15   /* OneWire, trở kéo lên 4,7 kΩ lên 3V3    */
#define CFG_PIN_VBAT_ADC        34   /* ADC1_CH6, chỉ vào, tối đa 2,5 V ở đây  */

/* Node giám sát */
#define CFG_PIN_I2C_SDA         21
#define CFG_PIN_I2C_SCL         22
#define CFG_PIN_LED             2    /* chân strapping: không kéo lên lúc boot */
#define CFG_PIN_BUZZER          25   /* qua 1 kΩ vào cực B của S8050           */
#define CFG_PIN_RELAY           26   /* IN của module rơ-le                    */

/* true  = module rơ-le kích mức cao (IN = HIGH -> hút)
 * false = module rơ-le kích mức thấp (IN = LOW  -> hút)                      */
#define RELAY_ACTIVE_HIGH       true

#define CFG_OLED_I2C_ADDR       0x3C
#define CFG_OLED_WIDTH          128
#define CFG_OLED_HEIGHT         64
#define CFG_I2C_CLOCK_HZ        400000u

/* ======================================================================
 * 2. CAN (TWAI) – CAN 2.0A, 500 kbit/s, little-endian
 * ====================================================================== */
#define CFG_CAN_ID_MEAS         0x101u  /* Node đo -> giám sát, 20 ms, DLC 5  */
#define CFG_CAN_ID_STATUS       0x102u  /* Giám sát -> bus, 50 ms + khi đổi   */
#define CFG_CAN_ID_HEARTBEAT    0x103u  /* Node đo -> giám sát, 50 ms, DLC 2  */

#define CFG_CAN_TX_QUEUE_LEN    8u
#define CFG_CAN_RX_QUEUE_LEN    32u
#define CFG_CAN_MAX_RX_PER_LOOP 32u     /* giới hạn số khung xử lý mỗi vòng   */

/* ======================================================================
 * 3. Chu kỳ (ms)
 * ====================================================================== */
#define CFG_MEAS_PERIOD_MS      20u     /* gửi 0x101                          */
#define CFG_HB_PERIOD_MS        50u     /* gửi 0x103                          */
#define CFG_STATUS_PERIOD_MS    50u     /* gửi 0x102                          */
#define CFG_DISPLAY_PERIOD_MS   250u    /* vẽ lại OLED                        */
#define CFG_LOG_PERIOD_MS       200u    /* in log Serial                      */
#define CFG_LED_BLINK_HALF_MS   250u    /* LED nhấp nháy khi cảnh báo sớm     */
#define CFG_WDT_TIMEOUT_MS      1000u   /* watchdog                           */
#define CFG_SERIAL_BAUD         115200u

/* ======================================================================
 * 4. Ngưỡng bảo vệ (node giám sát)
 * ====================================================================== */
/* Ngắt tải (so sánh nghiêm ngặt: > hoặc <) */
#define CFG_OV_TRIP_MV          4250u   /* quá áp:   U > 4,25 V               */
#define CFG_UV_TRIP_MV          2800u   /* thấp áp:  U < 2,80 V               */
#define CFG_OT_TRIP_C01         6000    /* quá nhiệt: T > 60,00 °C            */
#define CFG_TRIP_CONFIRM_FRAMES 2u      /* số khung liên tiếp để xác nhận lỗi */

/* Vùng phục hồi (hẹp hơn vùng ngắt -> có trễ, chống đóng/ngắt liên tục) */
#define CFG_RECOVER_V_MIN_MV    3000u   /* 3,00 V < U                         */
#define CFG_RECOVER_V_MAX_MV    4150u   /* U < 4,15 V                         */
#define CFG_RECOVER_T_MAX_C01   5500    /* T < 55,00 °C                       */
#define CFG_RECOVER_FRAMES      50u     /* 50 khung x 20 ms = 1 s             */

/* Cảnh báo sớm (không ngắt) */
#define CFG_WARN_T_ON_C01       5000    /* T >= 50,00 °C -> LED nhấp nháy     */
#define CFG_WARN_T_OFF_C01      4800    /* T <= 48,00 °C -> tắt cảnh báo      */

/* Tốc độ tăng nhiệt (đơn vị 0,01 °C/s) – tính trên cửa sổ trượt */
#define CFG_ROR_TRIP_C01_PER_S  50      /* >= 0,5 °C/s -> lỗi                 */
#define CFG_ROR_CLEAR_C01_PER_S 30      /* <= 0,3 °C/s -> hết lỗi             */
#define CFG_ROR_SAMPLE_MS       500u    /* lấy 1 mẫu nhiệt mỗi 500 ms         */
#define CFG_ROR_WINDOW_SAMPLES  10u     /* cửa sổ = 10 x 500 ms = 5 s         */

/* Truyền thông */
#define CFG_CAN_DATA_TIMEOUT_MS 100u    /* không có 0x101 mới > 100 ms        */
#define CFG_CAN_HB_TIMEOUT_MS   150u    /* không có 0x103 > 150 ms            */
#define CFG_COUNTER_STUCK_FRAMES 3u     /* 3 khung 0x101 lặp bộ đếm -> STALE  */

/* ======================================================================
 * 5. Đo lường (node đo)
 * ====================================================================== */
#define CFG_ADC_SAMPLES         16u     /* số mẫu ADC lấy trung bình          */

/* Cầu chia áp: U_pin = U_bat * R_BOT / (R_TOP + R_BOT) */
#define CFG_VDIV_R_TOP_OHM      10000u
#define CFG_VDIV_R_BOT_OHM      10000u

/* Hiệu chuẩn điện áp 2 điểm: U = U_đo * GAIN / 10000 + OFFSET
 *   1. Để GAIN = 10000, OFFSET = 0, nạp node đo.
 *   2. Chỉnh biến trở để đồng hồ (đo ở chân giữa biến trở) chỉ A1 ≈ 3,000 V,
 *      ghi giá trị log "TX | U=..." là B1. Làm lại ở A2 ≈ 4,200 V -> B2.
 *   3. GAIN   = 10000 * (A2 - A1) / (B2 - B1)
 *      OFFSET = A1 - B1 * GAIN / 10000          (đều tính bằng mV)
 *   Mỗi board ESP32 có số riêng.                                            */
#define CFG_VCAL_GAIN_X10000    10000u  /* 1,0000                             */
#define CFG_VCAL_OFFSET_MV      0       /* mV, có thể âm                      */

/* DS18B20 */
#define CFG_DS18B20_RES_BITS    12u     /* 9..12 bit                          */
/* Thời gian chuyển đổi theo datasheet: 93,75 ms x 2^(bits-9), cộng 10 ms dự phòng */
#define CFG_DS18B20_CONV_MS     ((750u >> (12u - CFG_DS18B20_RES_BITS)) + 10u)
#define CFG_TEMP_FAIL_CONFIRM   2u      /* số lần đọc lỗi liên tiếp -> 0x7FFF */
#define CFG_TEMP_REDETECT_MS    2000u   /* dò lại cảm biến khi mất            */
#define CFG_TEMP_OFFSET_C01     0       /* hiệu chuẩn nhiệt độ, 0,01 °C       */

#endif /* MINIBMS_CONFIG_H */
