#include "monitoring.h"
#include <Arduino.h>
#include "config.h"
#include "can_bus.h"
#include "protocol.h"
#include "diagnostics.h"
#include "display.h"
#include "alert.h"

namespace {
// Chu ky cap nhat man hinh OLED (250ms)
constexpr uint32_t DISPLAY_PERIOD_MS = 250;
// Cua so thoi gian tinh toc do tang nhiet (2 giay)
// Dung de tranh nhieu do cam bien DS18B20 (do phan giai 0.0625C)
constexpr uint32_t RISE_RATE_WINDOW_MS = 2000; 

// Cac bien toan cuc luu tru trang thai he thong
float voltage = 0.0f;
float temperature = 0.0f;
float windowStartTemp = 0.0f; // Nhiet do bat dau cua so tinh rise rate
bool voltageSeen = false;     // Da nhan duoc du lieu dien ap chua
bool tempSeen = false;        // Da nhan duoc du lieu nhiet do chua
bool tempValid = false;       // Nhiet do doc duoc co hop le khong
uint32_t lastVoltageMs = 0;   // Thoi diem nhan dien ap cuoi cung
uint32_t lastTempMs = 0;      // Thoi diem nhan nhiet do cuoi cung
uint32_t windowStartMs = 0;   // Thoi diem bat dau cua so rise rate
uint32_t lastDisplayMs = 0;   // Thoi diem cap nhat man hinh cuoi cung
float riseRate = 0.0f;        // Toc do tang nhiet (do C tren giay)

// Ham xu ly tung goi tin CAN nhan duoc
void processFrame(const twai_message_t &m) {
  if (m.data_length_code < 2) return; // Goi tin qua ngan, bo qua

  const uint32_t now = millis();
  if (m.identifier == Protocol::ID_VOLTAGE) {
    // Giai ma dien ap (don vi mV -> V)
    voltage = Protocol::decodeU16(m.data) / 1000.0f;
    voltageSeen = true;
    lastVoltageMs = now;
  } else if (m.identifier == Protocol::ID_TEMPERATURE) {
    // Giai ma nhiet do (don vi phan tram do C)
    const int16_t centi = Protocol::decodeI16(m.data);
    lastTempMs = now;
    tempSeen = true;
    // Gia tri 0x7FFF la ma loi cam bien (disconnected)
    tempValid = (centi != 0x7FFF);
    if (tempValid) {
      const float newTemp = centi / 100.0f;
      
      // Logic tinh toc do tang nhiet (Rise Rate)
      if (windowStartMs == 0) {
        windowStartTemp = newTemp;
        windowStartMs = now;
      } else if (now - windowStartMs >= RISE_RATE_WINDOW_MS) {
        // Tinh dao ham nhiet do theo thoi gian
        riseRate = (newTemp - windowStartTemp) / ((now - windowStartMs) / 1000.0f);
        windowStartTemp = newTemp;
        windowStartMs = now;
      }
      temperature = newTemp;
    } else {
      // Cam bien loi, reset toc do tang nhiet
      riseRate = 0.0f;
      windowStartMs = 0;
    }
  }
}
} // namespace

namespace Monitoring {
// Khoi tao cac module: Canh bao, Man hinh, CAN Bus
void begin() {
  Alert::begin();
  if (!Display::begin()) {
    Serial.println("WARNING: OLED display init failed");
  }
  if (!CanBus::begin()) {
    Serial.println("CAN init failed");
    while (true) {
      delay(1000); // Treo he thong neu CAN Bus khong khoi tao duoc
    }
  }
  Serial.println("Monitor node started");
}

// Ham chay lap di lap lai trong loop() chinh
void update() {
  twai_message_t frame{};
  // Doc tat ca cac goi tin CAN dang co trong bo dem
  while (CanBus::receive(frame, 0)) {
    processFrame(frame);
  }
  CanBus::pollRecovery(); // Kiem tra va phuc hoi CAN Bus neu bi loi

  const uint32_t now = millis();
  // Kiem tra timeout: Neu qua lau khong nhan duoc du lieu tu Sensor Node
  const bool canTimeout = (!voltageSeen || (now - lastVoltageMs > CAN_TIMEOUT_MS)) ||
                          (!tempSeen || (now - lastTempMs > CAN_TIMEOUT_MS));

  // Cap nhat cac co loi (Fault Flags) vao he thong chan doan
  Diagnostics::set(FAULT_CAN_TIMEOUT, canTimeout);
  Diagnostics::set(FAULT_TEMP_SENSOR, tempSeen && !tempValid);
  Diagnostics::set(FAULT_OVERTEMP, tempValid && temperature >= OVER_TEMP_C);
  Diagnostics::set(FAULT_OVERVOLT, voltageSeen && voltage >= OVER_VOLTAGE_V);
  Diagnostics::set(FAULT_RAPID_TEMP_RISE, tempValid && riseRate >= RAPID_RISE_C_PER_SEC);

  // Xac dinh muc do canh bao
  const bool hasFault = (Diagnostics::activeMask() != 0);
  // Canh bao nhiet do cao (nhung chua den muc loi nghiem trong)
  const bool hasWarning = !hasFault && tempValid && (temperature >= WARNING_TEMP_C);

  AlertLevel level = AlertLevel::NONE;
  if (hasFault) {
    level = AlertLevel::CRITICAL; // Co loi -> Coi/LED bao dong
  } else if (hasWarning) {
    level = AlertLevel::WARNING;  // Canh bao -> Coi/LED muc thap hon
  }
  Alert::update(level);

  // Cap nhat man hinh dinh ky (250ms/lan)
  if (now - lastDisplayMs >= DISPLAY_PERIOD_MS) {
    lastDisplayMs = now;
    const char *faultSummary = Diagnostics::summary(); // Lay chuoi mo ta loi
    Display::update(temperature, voltage, tempValid, canTimeout, hasWarning, faultSummary);
    // In log ra Serial de debug
    Serial.printf("RX | V=%.2f V | T=%.2f C | dT/dt=%.2f C/s | %s\n",
                  voltage, temperature, riseRate, faultSummary);
  }
}
} // namespace Monitoring