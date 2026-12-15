#include <Arduino.h>
#include "config.h"
#include "can_bus.h"
#include "protocol.h"
#include "sensor.h"
#include "monitoring.h"
#include "watchdog.h"

#ifdef NODE_SENSOR
// Firmware cho board cam bien (sensor node): doc nhiet do/dien ap va gui len bus CAN.

void setup() {
  Serial.begin(115200);
  Watchdog::begin();
  const bool sensorFound = Sensor::begin();
  Serial.println(sensorFound ? "Temperature sensor detected" : "WARNING: no DS18B20 detected");
  if (!CanBus::begin()) {
    Serial.println("CAN init failed");
    while (true) {
      delay(1000);
    }
  }
  Serial.println("Sensor node started");
}

void loop() {
  static uint32_t lastSampleMs = 0;
  static uint32_t lastLogMs = 0;
  Watchdog::feed();
  const uint32_t now = millis();
  if (now - lastSampleMs >= SAMPLE_PERIOD_MS) {
    lastSampleMs = now;

    const float temp = Sensor::readTemperatureC();
    const float volt = Sensor::readVoltageV();
    uint8_t payload[Protocol::DLC] = {0};

    // Voltage: millivolts, uint16. Clip to representable range with rounding.
    const int mvInt = static_cast<int>(volt * 1000.0f + ((volt >= 0.0f) ? 0.5f : -0.5f));
    const uint16_t mv = static_cast<uint16_t>(constrain(mvInt, 0, 65535));
    Protocol::encodeU16(mv, payload);
    const bool voltOk = CanBus::send(Protocol::ID_VOLTAGE, payload, Protocol::DLC);

    // Temperature: centi-degrees C. 0x7FFF signals invalid sensor.
    // Bo qua gui khung nhiet do trong 750ms dau khi cam bien dang chuyen doi lan dau de tranh bao loi gia TEMP_ERR.
    const bool tempReady = Sensor::isTemperatureReady();
    bool tempOk = false;
    if (tempReady) {
      int16_t centi = 0x7FFF;
      if (temp >= -55.0f && temp <= 125.0f && temp != 85.0f) {
        centi = static_cast<int16_t>(temp * 100.0f + ((temp >= 0.0f) ? 0.5f : -0.5f));
      }
      Protocol::encodeI16(centi, payload);
      tempOk = CanBus::send(Protocol::ID_TEMPERATURE, payload, Protocol::DLC);
    }

    // Log cham hon chu ky gui (20ms) de khong lam nghen UART
    if (now - lastLogMs >= LOG_PERIOD_MS) {
      lastLogMs = now;
      const char *tempState = !tempReady ? "WAIT" : (tempOk ? "OK" : "ERR");
      Serial.printf("TX | V=%.3f V (%s) | T=%.2f C (%s)\n",
                    volt, voltOk ? "OK" : "ERR", temp, tempState);
    }
  }
}

#elif defined(NODE_MONITOR)
// Firmware cho board monitor (monitor node): nhan du lieu CAN, danh gia loi va canh bao.

void setup() {
  Serial.begin(115200);
  Monitoring::begin();
}

void loop() {
  Monitoring::update();
}

#else
#error "Select NODE_SENSOR or NODE_MONITOR in platformio.ini"
#endif
