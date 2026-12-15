#include "monitoring.h"
#include "config.h"
#include "can_bus.h"
#include "protocol.h"
#include "diagnostics.h"
#include "display.h"
#include "alert.h"
#include "relay.h"
#include "watchdog.h"

namespace {
constexpr uint32_t DISPLAY_PERIOD_MS = 250U;
// Cua so tinh toc do tang nhiet (2 s), tranh nhieu do phan giai DS18B20 (0,0625 C)
constexpr uint32_t RISE_RATE_WINDOW_MS = 2000U;
constexpr float MS_PER_SECOND = 1000.0f;
constexpr float MV_PER_VOLT = 1000.0f;
constexpr float CENTI_PER_DEGREE = 100.0f;

// ---- Du lieu nhan tu node do ----
float voltage = 0.0f;
float temperature = 0.0f;
bool dataSeen = false;        // da tung nhan khung du lieu 0x101
bool tempValid = false;       // khung cuoi co nhiet do hop le (khac 0x7FFF)
bool heartbeatSeen = false;
uint8_t lastDataCounter = 0U;
uint32_t lastDataMs = 0U;
uint32_t lastHeartbeatMs = 0U;
uint32_t startMs = 0U;
uint32_t lastDisplayMs = 0U;
uint32_t lastStatusMs = 0U;
uint8_t statusCounter = 0U;
uint32_t lastSentMask = 0U;

// ---- Toc do tang nhiet ----
bool riseWindowActive = false;
float windowStartTemp = 0.0f;
uint32_t windowStartMs = 0U;
float riseRate = 0.0f;

// ---- Bao ve theo dac ta: xac nhan 2 khung, phuc hoi 50 khung ----
uint8_t overVoltCount = 0U;
uint8_t underVoltCount = 0U;
uint8_t overTempCount = 0U;
uint8_t safeCount = 0U;
bool overVoltActive = false;
bool underVoltActive = false;
bool overTempActive = false;

// ---- Canh bao som (hysteresis) ----
bool warningActive = false;
bool rapidRiseActive = false;

void resetRiseRate() {
  riseRate = 0.0f;
  riseWindowActive = false;
}

void resetProtectionCounters() {
  overVoltCount = 0U;
  underVoltCount = 0U;
  overTempCount = 0U;
  safeCount = 0U;
}

void resetState() {
  voltage = 0.0f;
  temperature = 0.0f;
  dataSeen = false;
  tempValid = false;
  heartbeatSeen = false;
  lastDataCounter = 0U;
  lastDataMs = 0U;
  lastHeartbeatMs = 0U;
  startMs = 0U;
  lastDisplayMs = 0U;
  lastStatusMs = 0U;
  statusCounter = 0U;
  lastSentMask = 0U;
  windowStartTemp = 0.0f;
  windowStartMs = 0U;
  resetRiseRate();
  resetProtectionCounters();
  overVoltActive = false;
  underVoltActive = false;
  overTempActive = false;
  warningActive = false;
  rapidRiseActive = false;
  Diagnostics::reset();
}

uint8_t incrementSaturated(uint8_t value) {
  return (value < UINT8_MAX) ? static_cast<uint8_t>(value + 1U) : value;
}

bool applyHysteresis(bool active, float value, float setTh, float clearTh) {
  bool next = active;
  if ((!active) && (value >= setTh)) {
    next = true;
  } else if (active && (value <= clearTh)) {
    next = false;
  } else {
    // giu nguyen
  }
  return next;
}

void updateRiseRate(float newTemp, uint32_t now) {
  if (!riseWindowActive) {
    windowStartTemp = newTemp;
    windowStartMs = now;
    riseWindowActive = true;
  } else {
    const uint32_t elapsedMs = now - windowStartMs;
    if (elapsedMs >= RISE_RATE_WINDOW_MS) {
      const float elapsedS = static_cast<float>(elapsedMs) / MS_PER_SECOND;
      riseRate = (newTemp - windowStartTemp) / elapsedS;
      windowStartTemp = newTemp;
      windowStartMs = now;
    }
  }
}

/**
 * Danh gia nguong cho MOT khung du lieu moi (dac ta nhom):
 *  - loi bat khi vuot nguong TRIP_CONFIRM_FRAMES (2) khung lien tiep
 *  - cac loi nguong chi xoa khi RECOVER_FRAMES (50) khung lien tiep nam trong vung an toan
 */
void evaluateFrame() {
  if (!tempValid) {
    resetProtectionCounters();
  } else {
    overVoltCount = (voltage > OVER_VOLTAGE_TRIP_V) ? incrementSaturated(overVoltCount) : 0U;
    underVoltCount = (voltage < UNDER_VOLTAGE_TRIP_V) ? incrementSaturated(underVoltCount) : 0U;
    overTempCount = (temperature > OVER_TEMP_TRIP_C) ? incrementSaturated(overTempCount) : 0U;

    if (overVoltCount >= TRIP_CONFIRM_FRAMES) {
      overVoltActive = true;
    }
    if (underVoltCount >= TRIP_CONFIRM_FRAMES) {
      underVoltActive = true;
    }
    if (overTempCount >= TRIP_CONFIRM_FRAMES) {
      overTempActive = true;
    }

    const bool inSafeZone = (voltage > SAFE_VOLTAGE_MIN_V) && (voltage < SAFE_VOLTAGE_MAX_V) &&
                            (temperature < SAFE_TEMP_MAX_C);
    safeCount = inSafeZone ? incrementSaturated(safeCount) : 0U;
    if (safeCount >= RECOVER_FRAMES) {
      overVoltActive = false;
      underVoltActive = false;
      overTempActive = false;
    }
  }
}

void processFrame(const twai_message_t &m, uint32_t now) {
  if ((m.extd == 0U) && (m.rtr == 0U)) {
    if ((m.identifier == Protocol::ID_DATA) && (m.data_length_code >= Protocol::DLC_DATA)) {
      const uint8_t counter = m.data[4];
      // Bo dem khong doi = khung lap lai (node do bi treo) -> khong tinh la du lieu moi
      if ((!dataSeen) || (counter != lastDataCounter)) {
        lastDataCounter = counter;
        dataSeen = true;
        lastDataMs = now;
        voltage = static_cast<float>(Protocol::decodeU16(&m.data[0])) / MV_PER_VOLT;
        const int16_t centi = Protocol::decodeI16(&m.data[2]);
        tempValid = (centi != Protocol::TEMP_INVALID);
        if (tempValid) {
          temperature = static_cast<float>(centi) / CENTI_PER_DEGREE;
          updateRiseRate(temperature, now);
        } else {
          resetRiseRate();
        }
        evaluateFrame();
      }
    } else if ((m.identifier == Protocol::ID_HEARTBEAT) && (m.data_length_code >= Protocol::DLC_HEARTBEAT)) {
      heartbeatSeen = true;
      lastHeartbeatMs = now;
    } else {
      // ID khac (vd. 0x102 cua chinh node nay): bo qua
    }
  }
}

void sendStatus(AlertLevel level, uint32_t mask, bool relayClosed) {
  uint8_t payload[Protocol::DLC_STATUS] = {0U};
  payload[0] = static_cast<uint8_t>(level);
  payload[1] = static_cast<uint8_t>(mask & 0xFFU);
  payload[2] = relayClosed ? 1U : 0U;
  payload[3] = statusCounter;
  statusCounter = static_cast<uint8_t>(statusCounter + 1U);
  (void)CanBus::send(Protocol::ID_STATUS, payload, Protocol::DLC_STATUS);
}
} // namespace

namespace Monitoring {
void begin() {
  Relay::begin(); // Viec dau tien: dam bao ro-le nha (ngat tai) truoc moi thao tac khac
  resetState();
  Alert::begin();
  if (!Display::begin()) {
    (void)Serial.println("WARNING: OLED display init failed");
  }
  if (!CanBus::begin()) {
    (void)Serial.println("CAN init failed -> fail-safe, cho watchdog khoi dong lai");
    Alert::update(AlertLevel::CRITICAL);
    Watchdog::begin();
    while (true) {
      delay(100U); // khong feed watchdog -> ESP32 tu khoi dong lai va thu lai
    }
  }
  Watchdog::begin();
  startMs = millis();
  (void)Serial.println("Monitor node started");
}

void update() {
  twai_message_t frame{};
  while (CanBus::receive(frame, 0U)) {
    processFrame(frame, millis());
  }
  CanBus::pollRecovery();

  const uint32_t now = millis();
  const bool dataFresh = dataSeen && ((now - lastDataMs) <= CAN_TIMEOUT_MS);
  const bool heartbeatFresh = heartbeatSeen && ((now - lastHeartbeatMs) <= HEARTBEAT_TIMEOUT_MS);
  const bool inGrace = ((now - startMs) < STARTUP_GRACE_MS);
  // Chua tung nhan: chi bao timeout sau thoi gian cho khoi dong
  const bool dataTimeout = dataSeen ? (!dataFresh) : (!inGrace);
  const bool heartbeatTimeout = heartbeatSeen ? (!heartbeatFresh) : (!inGrace);
  const bool canTimeout = dataTimeout || heartbeatTimeout;

  const bool tempUsable = dataFresh && tempValid;
  if (!dataFresh) {
    resetRiseRate();
    resetProtectionCounters(); // phuc hoi phai dem lai 50 khung moi
  }

  warningActive = tempUsable ? applyHysteresis(warningActive, temperature, WARNING_TEMP_C, WARNING_TEMP_CLEAR_C)
                             : false;
  rapidRiseActive = tempUsable ? applyHysteresis(rapidRiseActive, riseRate, RAPID_RISE_C_PER_SEC,
                                                 RAPID_RISE_CLEAR_C_PER_SEC)
                               : false;

  Diagnostics::set(FAULT_CAN_TIMEOUT, canTimeout);
  Diagnostics::set(FAULT_TEMP_SENSOR, dataFresh && (!tempValid));
  Diagnostics::set(FAULT_OVERTEMP, overTempActive);
  Diagnostics::set(FAULT_OVERVOLT, overVoltActive);
  Diagnostics::set(FAULT_UNDERVOLT, underVoltActive);
  Diagnostics::set(FAULT_RAPID_TEMP_RISE, rapidRiseActive);

  const uint32_t mask = Diagnostics::activeMask();
  const bool hasFault = (mask != 0U);
  const bool hasWarning = (!hasFault) && warningActive;

  // Fail-safe: chi dong ro-le khi dang co du lieu moi va khong co loi nao
  const bool relayClosed = dataFresh && (!hasFault);
  Relay::update(relayClosed);

  AlertLevel level = AlertLevel::NONE;
  if (hasFault) {
    level = AlertLevel::CRITICAL;
  } else if (hasWarning) {
    level = AlertLevel::WARNING;
  } else {
    // NONE
  }
  Alert::update(level);

  // Khung trang thai 0x102: dinh ky 50 ms va ngay khi mat na loi doi
  if (((now - lastStatusMs) >= STATUS_PERIOD_MS) || (mask != lastSentMask)) {
    lastStatusMs = now;
    lastSentMask = mask;
    sendStatus(level, mask, relayClosed);
  }

  if ((now - lastDisplayMs) >= DISPLAY_PERIOD_MS) {
    lastDisplayMs = now;
    const char *const faultSummary = Diagnostics::summary();
    Display::update(temperature, voltage, tempUsable, dataFresh, canTimeout, relayClosed, hasWarning, faultSummary);
    (void)Serial.printf("RX | V=%.2f V | T=%.2f C | dT/dt=%.2f C/s | tai=%s | %s\n",
                        static_cast<double>(voltage), static_cast<double>(temperature),
                        static_cast<double>(riseRate), relayClosed ? "ON" : "OFF", faultSummary);
  }

  Watchdog::feed();
}
} // namespace Monitoring
