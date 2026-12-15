/**
 * @file    display.cpp
 *
 * Bố cục 128x64:
 *   y=0   "MINI BMS        TRIP"         (cỡ 1)
 *   y=10  "3.712 V"                       (cỡ 2)
 *   y=28  "25.31 C"                       (cỡ 2)
 *   y=46  "Tai:ON  CAN:RUN"               (cỡ 1)
 *   y=56  "Loi:OV,CAN_HB"                 (cỡ 1)
 */
#include "display/display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>

#include "config.h"
#include "diagnostics/diag.h"
#include "protocol/protocol.h"

namespace
{
Adafruit_SSD1306 s_oled(CFG_OLED_WIDTH, CFG_OLED_HEIGHT, &Wire, -1);
bool s_ok = false;

void format_voltage(char *buf, size_t len, const display_data_t *d)
{
    if (!d->have_meas)
    {
        (void)snprintf(buf, len, "-.--- V");
    }
    else
    {
        const unsigned int v  = d->voltage_mv;
        (void)snprintf(buf, len, "%u.%03u V", v / 1000u, v % 1000u);
    }
}

void format_temp(char *buf, size_t len, const display_data_t *d)
{
    if ((!d->have_meas) || (d->temp_c01 == PROTO_TEMP_INVALID))
    {
        (void)snprintf(buf, len, "--.-- C");
    }
    else
    {
        const int32_t t   = d->temp_c01;
        const int32_t mag = (t < 0) ? -t : t;
        (void)snprintf(buf, len, "%s%ld.%02ld C", (t < 0) ? "-" : "",
                       static_cast<long>(mag / 100), static_cast<long>(mag % 100));
    }
}
} // namespace

bool display_init(void)
{
    Wire.begin(CFG_PIN_I2C_SDA, CFG_PIN_I2C_SCL);
    Wire.setClock(CFG_I2C_CLOCK_HZ);

    s_ok = s_oled.begin(SSD1306_SWITCHCAPVCC, CFG_OLED_I2C_ADDR);
    if (s_ok)
    {
        s_oled.clearDisplay();
        s_oled.setTextColor(SSD1306_WHITE);
        s_oled.setTextSize(1);
        s_oled.setCursor(0, 0);
        s_oled.println(F("MINI BMS - Nhom 6"));
        s_oled.println(F("Dang khoi dong..."));
        s_oled.display();
    }
    return s_ok;
}

bool display_ok(void)
{
    return s_ok;
}

void display_show(const display_data_t *d)
{
    if ((!s_ok) || (d == nullptr))
    {
        return;
    }

    char line[32];
    char faults[48];

    s_oled.clearDisplay();

    /* Dòng tiêu đề + mức */
    s_oled.setTextSize(1);
    s_oled.setCursor(0, 0);
    s_oled.print(F("MINI BMS"));
    s_oled.setCursor(96, 0);
    s_oled.print(diag_level_str(d->level));

    /* Điện áp, nhiệt độ cỡ lớn */
    s_oled.setTextSize(2);
    format_voltage(line, sizeof(line), d);
    s_oled.setCursor(0, 10);
    s_oled.print(line);

    format_temp(line, sizeof(line), d);
    s_oled.setCursor(0, 28);
    s_oled.print(line);

    /* Trạng thái tải, CAN */
    s_oled.setTextSize(1);
    s_oled.setCursor(0, 46);
    const char *relay_txt = d->relay_closed ? "ON" : (d->waiting_recovery ? "CHO" : "OFF");
    (void)snprintf(line, sizeof(line), "Tai:%s CAN:%s", relay_txt,
                   (d->can_state != nullptr) ? d->can_state : "?");
    s_oled.print(line);

    /* Lỗi, hoặc tốc độ tăng nhiệt khi không có lỗi */
    s_oled.setCursor(0, 56);
    if (d->faults != 0u)
    {
        (void)diag_faults_to_str(d->faults, faults, sizeof(faults));
        (void)snprintf(line, sizeof(line), "Loi:%s", faults);
    }
    else if (d->ror_valid)
    {
        const int32_t r   = d->ror_c01ps;
        const int32_t mag = (r < 0) ? -r : r;
        (void)snprintf(line, sizeof(line), "dT/dt:%s%ld.%02ld C/s", (r < 0) ? "-" : "",
                       static_cast<long>(mag / 100), static_cast<long>(mag % 100));
    }
    else
    {
        (void)snprintf(line, sizeof(line), "Loi:-");
    }
    s_oled.print(line);

    s_oled.display();
}
