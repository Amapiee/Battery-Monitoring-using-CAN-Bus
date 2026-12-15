#include "display.h"
#include "config.h"
#include <Wire.h>
#include <cstring>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace {
constexpr int16_t OLED_WIDTH = 128;
constexpr int16_t OLED_HEIGHT = 64;
constexpr int8_t OLED_RESET_PIN = -1; // khong dung chan reset
constexpr uint32_t OLED_I2C_CLOCK_HZ = 400000U;
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);
bool displayReady = false;
} // namespace

namespace Display {
bool begin() {
  (void)Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  Wire.setClock(OLED_I2C_CLOCK_HZ); // I2C 400kHz: refresh OLED nhanh (~25ms thay vi ~90ms)
  displayReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (displayReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextWrap(true);
    oled.display();
  }
  return displayReady;
}

void update(float t, float v, bool tempValid, bool voltValid, bool canTimeout, bool relayClosed, bool warning,
            const char *faults) {
  if (displayReady) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    (void)oled.println("MINI BMS / MONITOR");

    oled.setCursor(0, 13);
    (void)oled.print("Temp: ");
    if (tempValid) {
      (void)oled.print(t, 1);
      (void)oled.println(" C");
    } else {
      (void)oled.println("--"); // mat du lieu hoac cam bien loi: khong hien so cu
    }

    oled.setCursor(0, 24);
    (void)oled.print("Volt: ");
    if (voltValid) {
      (void)oled.print(v, 2);
      (void)oled.println(" V");
    } else {
      (void)oled.println("--");
    }

    oled.setCursor(0, 35);
    (void)oled.print(canTimeout ? "CAN:TIMEOUT" : "CAN:OK");
    (void)oled.println(relayClosed ? "  TAI:ON" : "  TAI:OFF");

    oled.setCursor(0, 47);
    // MISRA 14.4: so sanh con tro voi nullptr ro rang, khong dung con tro lam bool
    if ((faults != nullptr) && (strcmp(faults, "NORMAL") != 0)) {
      (void)oled.print(faults);
    } else if (warning) {
      (void)oled.print("WARN: NHIET CAO");
    } else {
      (void)oled.print("STATUS: NORMAL");
    }
    oled.display();
  }
}
} // namespace Display
