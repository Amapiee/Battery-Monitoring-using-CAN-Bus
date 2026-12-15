// Thay the cac module phu thuoc phan cung (CanBus, Display, Watchdog) bang ban gia lap.
// CHI include file nay tu MOT file test duy nhat (chua cac dinh nghia khong inline).
#pragma once
#include <Arduino.h>
#include <deque>
#include "can_bus.h"
#include "display.h"
#include "watchdog.h"

// ---- Trang thai gia lap de test doc/ghi ----
inline std::deque<twai_message_t> g_rxQueue;     // Khung CAN "dang cho" trong bo dem nhan
inline bool g_canBeginOk = true;
inline uint32_t g_recoveryPolls = 0;
inline uint32_t g_watchdogBegins = 0;
inline uint32_t g_watchdogFeeds = 0;
inline uint32_t g_displayUpdates = 0;
inline bool g_lastDisplayTimeout = false;

namespace CanBus {
bool begin() { return g_canBeginOk; }
bool send(uint32_t, const uint8_t *, uint8_t) { return true; }
bool receive(twai_message_t &m, uint32_t) {
  if (g_rxQueue.empty()) return false;
  m = g_rxQueue.front();
  g_rxQueue.pop_front();
  return true;
}
void pollRecovery() { ++g_recoveryPolls; }
} // namespace CanBus

namespace Display {
bool begin() { return true; }
void update(float, float, bool, bool timeout, bool, const char *) {
  ++g_displayUpdates;
  g_lastDisplayTimeout = timeout;
}
} // namespace Display

namespace Watchdog {
void begin() { ++g_watchdogBegins; }
void feed() { ++g_watchdogFeeds; }
} // namespace Watchdog
