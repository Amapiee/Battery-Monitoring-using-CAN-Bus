#include "display.h"
#include "config.h"
#include <Wire.h> // Thu vien I2C cho ESP32
#include <cstring>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace {
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool displayReady = false;
} // namespace

namespace Display {
  // Ham khoi tao
bool begin() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  Wire.setClock(400000); // I2C 400kHz: refresh OLED nhanh hon (~25ms thay vi ~90ms) de khong chan vong lap
  displayReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayReady) return false;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextWrap(true);
  oled.display();
  return true;
}

void update(float t, float v, bool valid, bool timeout, bool warning, const char *faults) {
  if (!displayReady) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println("MINI BMS / MONITOR");

  oled.setCursor(0, 10);
  oled.print("Temp: ");
  if (timeout) {
    oled.println("--");
  } else if (valid) {
    oled.print(t, 1);
    oled.println(" C");
  } else {
    oled.println("SENSOR ERROR");
  }

  oled.setCursor(0, 20);
  oled.print("Volt: ");
  if (!timeout) {
    oled.print(v, 2);
    oled.println(" V");
  } else {
    oled.println("--");
  }

  oled.setCursor(0, 30);
  oled.println(timeout ? "CAN: TIMEOUT" : "CAN: ONLINE");

  oled.setCursor(0, 40);
  if (faults && strcmp(faults, "NORMAL") != 0) {
    oled.print(faults);
  } else if (warning) {
    oled.print("WARN: HIGH TEMP");
  } else {
    oled.print("STATUS: NORMAL");
  }
  oled.display();
}
} // namespace Display
