#include <Arduino.h>
#include <cmath>
#include "config.h"
#include "can_bus.h"
#include "protocol.h"
#include "sensor.h"
#include "monitoring.h"
#include "watchdog.h"

#ifdef NODE_SENSOR
// Firmware cho board cam bien (sensor node): doc nhiet do/dien ap va gui len bus CAN.

namespace {
constexpr float MV_PER_VOLT = 1000.0f;
constexpr float CENTI_PER_DEGREE = 100.0f;
constexpr float U16_MAX_F = 65535.0f;
constexpr float DS18B20_MIN_C = -55.0f;  // datasheet DS18B20
constexpr float DS18B20_MAX_C = 125.0f;
constexpr float DS18B20_POWER_ON_C = 85.0f; // gia tri mac dinh sau reset, chua do xong
constexpr float FLOAT_EPS = 0.01f;
constexpr uint32_t LOG_PERIOD_MS = 250U;
bool sensorFound = false;

/** Doi V -> mV (uint16), co gioi han va lam tron. MISRA 10.8: khong ep truc tiep bieu thuc phuc hop. */
uint16_t voltageToMilliVolts(float volt) {
  const float mv = volt * MV_PER_VOLT;
  uint16_t out = 0U;
  if (mv >= U16_MAX_F) {
    out = UINT16_MAX;
  } else if (mv > 0.0f) {
    const float rounded = mv + 0.5f;
    out = static_cast<uint16_t>(rounded);
  } else {
    out = 0U;
  }
  return out;
}

/** Doi do C -> centi-do C (int16). Tra TEMP_INVALID neu ngoai dai hoac dung gia tri power-on 85 C. */
int16_t temperatureToCenti(float tempC) {
  int16_t out = Protocol::TEMP_INVALID;
  const bool inRange = (tempC >= DS18B20_MIN_C) && (tempC <= DS18B20_MAX_C);
  // Khong so sanh == voi so thuc: dung sai so nho
  const bool powerOnValue = (std::fabs(tempC - DS18B20_POWER_ON_C) < FLOAT_EPS);
  if (inRange && (!powerOnValue)) {
    const float scaled = tempC * CENTI_PER_DEGREE;
    const float rounded = (scaled >= 0.0f) ? (scaled + 0.5f) : (scaled - 0.5f);
    out = static_cast<int16_t>(rounded);
  }
  return out;
}
} // namespace

void setup() {
  Serial.begin(115200U);
  sensorFound = Sensor::begin();
  (void)Serial.println(sensorFound ? "Temperature sensor detected" : "WARNING: no DS18B20 detected");
  if (!CanBus::begin()) {
    (void)Serial.println("CAN init failed");
    Watchdog::begin();
    while (true) {
      delay(100U); // khong feed watchdog -> tu khoi dong lai va thu lai
    }
  }
  Watchdog::begin();
  (void)Serial.println("Sensor node started");
}

void loop() {
  static uint32_t lastDataMs = 0U;
  static uint32_t lastHeartbeatMs = 0U;
  static uint32_t lastLogMs = 0U;
  static uint8_t dataCounter = 0U;
  static uint8_t heartbeatCounter = 0U;
  Watchdog::feed();
  const uint32_t now = millis();

  // Khung du lieu 0x101 moi 20 ms: dien ap + nhiet do + bo dem
  if ((now - lastDataMs) >= DATA_PERIOD_MS) {
    lastDataMs = now;
    const float temp = Sensor::readTemperatureC();
    const float volt = Sensor::readVoltageV();
    uint8_t payload[Protocol::DLC_DATA] = {0U};
    Protocol::encodeU16(voltageToMilliVolts(volt), &payload[0]);
    Protocol::encodeI16(temperatureToCenti(temp), &payload[2]);
    payload[4] = dataCounter;
    dataCounter = static_cast<uint8_t>(dataCounter + 1U);
    const bool ok = CanBus::send(Protocol::ID_DATA, payload, Protocol::DLC_DATA);

    // In log 4 lan/giay de khong lam ngop Serial
    if ((now - lastLogMs) >= LOG_PERIOD_MS) {
      lastLogMs = now;
      (void)Serial.printf("TX | V=%.3f V | T=%.2f C | %s\n", static_cast<double>(volt),
                          static_cast<double>(temp), ok ? "OK" : "ERR");
    }
  }

  // Heartbeat 0x103 moi 50 ms
  if ((now - lastHeartbeatMs) >= HEARTBEAT_PERIOD_MS) {
    lastHeartbeatMs = now;
    const uint8_t flags = sensorFound ? static_cast<uint8_t>(1U) : static_cast<uint8_t>(0U);
    const uint8_t hb[Protocol::DLC_HEARTBEAT] = {heartbeatCounter, flags};
    heartbeatCounter = static_cast<uint8_t>(heartbeatCounter + 1U);
    (void)CanBus::send(Protocol::ID_HEARTBEAT, hb, Protocol::DLC_HEARTBEAT);
  }
}

#elif defined(NODE_MONITOR)
// Firmware cho board monitor (monitor node): nhan du lieu CAN, danh gia loi va canh bao.

void setup() {
  Serial.begin(115200U);
  Monitoring::begin(); // ben trong bat watchdog
}

void loop() {
  Monitoring::update();
}

#else
#error "Select NODE_SENSOR or NODE_MONITOR in platformio.ini"
#endif
