// Thay the cac module phu thuoc phan cung (CanBus, Display, Watchdog) bang ban gia lap.
// CHI include file nay tu MOT file test duy nhat (chua cac dinh nghia khong inline).
#pragma once
#include <Arduino.h>
#include <deque>
#include <vector>
#include "can_bus.h"
#include "display.h"
#include "watchdog.h"

// ---- Trang thai gia lap de test doc/ghi ----
inline std::deque<twai_message_t> g_rxQueue;     // Khung CAN "dang cho" trong bo dem nhan
inline std::vector<twai_message_t> g_txLog;      // Cac khung CAN da duoc node giam sat gui ra
inline bool g_canBeginOk = true;
inline uint32_t g_recoveryPolls = 0;
inline uint32_t g_watchdogBegins = 0;
inline uint32_t g_watchdogFeeds = 0;
inline uint32_t g_displayUpdates = 0;
inline bool g_lastDisplayTimeout = false;
inline bool g_lastDisplayTempValid = false;
inline bool g_lastDisplayVoltValid = false;
inline bool g_lastDisplayRelayClosed = false;

namespace CanBus {
bool begin() { return g_canBeginOk; }
bool send(uint32_t id, const uint8_t *data, uint8_t length) {
  if ((data == nullptr) || (length > 8U)) {
    return false;
  }
  twai_message_t m{};
  m.identifier = id;
  m.extd = 0U;
  m.rtr = 0U;
  m.data_length_code = length;
  for (uint8_t i = 0U; i < length; ++i) {
    m.data[i] = data[i];
  }
  g_txLog.push_back(m);
  return true;
}
bool receive(twai_message_t &m, uint32_t) {
  if (g_rxQueue.empty()) {
    return false;
  }
  m = g_rxQueue.front();
  g_rxQueue.pop_front();
  return true;
}
void pollRecovery() { ++g_recoveryPolls; }
} // namespace CanBus

namespace Display {
bool begin() { return true; }
void update(float, float, bool tempValid, bool voltValid, bool canTimeout, bool relayClosed, bool, const char *) {
  ++g_displayUpdates;
  g_lastDisplayTimeout = canTimeout;
  g_lastDisplayTempValid = tempValid;
  g_lastDisplayVoltValid = voltValid;
  g_lastDisplayRelayClosed = relayClosed;
}
} // namespace Display

namespace Watchdog {
void begin() { ++g_watchdogBegins; }
void feed() { ++g_watchdogFeeds; }
} // namespace Watchdog
