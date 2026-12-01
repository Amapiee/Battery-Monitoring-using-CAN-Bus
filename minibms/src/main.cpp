#include <Arduino.h>
#include "config.h"
#include "can_bus.h"
#include "protocol.h"
#include "sensor.h"
#include "monitoring.h"

#ifdef NODE_SENSOR
// Firmware cho board cam bien (sensor node): doc nhiet do/dien ap va gui len bus CAN.

void setup() {
  Serial.begin(115200);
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
  const uint32_t now = millis();
  if (now - lastSampleMs >= SAMPLE_PERIOD_MS) {
    lastSampleMs = now;

    const float temp = Sensor::readTemperatureC();
    const float volt = Sensor::readVoltageV();
    uint8_t payload[Protocol::DLC] = {0};

    // Voltage: millivolts, uint16. Clip to representable range.
    const uint16_t mv = static_cast<uint16_t>(constrain(static_cast<int>(volt * 1000.0f), 0, 65535));
    Protocol::encodeU16(mv, payload);
    const bool voltOk = CanBus::send(Protocol::ID_VOLTAGE, payload, Protocol::DLC);

    // Temperature: centi-degrees C. 0x7FFF signals invalid sensor.
    int16_t centi = 0x7FFF;
    if (temp > -55.0f && temp < 125.0f && temp != 85.0f) {
      centi = static_cast<int16_t>(temp * 100.0f);
    }
    Protocol::encodeI16(centi, payload);
    const bool tempOk = CanBus::send(Protocol::ID_TEMPERATURE, payload, Protocol::DLC);

    Serial.printf("TX | V=%.3f V (%s) | T=%.2f C (%s)\n",
                  volt, voltOk ? "OK" : "ERR", temp, tempOk ? "OK" : "ERR");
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
