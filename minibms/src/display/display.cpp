#include "display.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace {
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool displayReady = false;
} // namespace

namespace Display {
bool begin() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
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

  oled.setCursor(0, 13);
  oled.print("Temp: ");
  if (valid) {
    oled.print(t, 1);
    oled.println(" C");
  } else {
    oled.println("SENSOR ERR");
  }

  oled.setCursor(0, 24);
  oled.print("Volt: ");
  if (!timeout) {
    oled.print(v, 2);
    oled.println(" V");
  } else {
    oled.println("--");
  }

  oled.setCursor(0, 35);
  oled.println(timeout ? "CAN: TIMEOUT" : "CAN: ONLINE");

  oled.setCursor(0, 47);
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
