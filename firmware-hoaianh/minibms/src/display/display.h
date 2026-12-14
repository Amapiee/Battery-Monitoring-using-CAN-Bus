/**
 * @file    display.h
 * @brief   OLED SSD1306 128x64 I2C (SDA GPIO21, SCL GPIO22) trên node giám sát.
 */
#ifndef MINIBMS_DISPLAY_H
#define MINIBMS_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    bool        have_meas;
    uint16_t    voltage_mv;
    int16_t     temp_c01;
    uint8_t     level;
    uint8_t     faults;
    bool        relay_closed;
    bool        waiting_recovery;
    int32_t     ror_c01ps;
    bool        ror_valid;
    const char *can_state;
} display_data_t;

/** false nếu không tìm thấy OLED (hệ thống vẫn chạy, chỉ không hiển thị). */
bool display_init(void);
bool display_ok(void);

/** Vẽ lại toàn màn hình. Gọi khoảng 4 lần/giây, KHÔNG gọi mỗi vòng loop(). */
void display_show(const display_data_t *d);

#endif /* MINIBMS_DISPLAY_H */
