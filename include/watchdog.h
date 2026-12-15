#pragma once
#include <Arduino.h>

namespace Watchdog {
/** Bat task watchdog cho loop() voi thoi gian WATCHDOG_TIMEOUT_S; loop treo thi ESP32 khoi dong lai. */
void begin();

/** Goi moi vong loop() de bao "con song". */
void feed();
} // namespace Watchdog
