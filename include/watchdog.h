#pragma once
#include <Arduino.h>

namespace Watchdog {
/** Start the task watchdog (WATCHDOG_TIMEOUT_S) on the calling (loop) task; a missed feed resets the MCU. */
void begin();

/** Feed the watchdog. Call once per loop iteration. */
void feed();
} // namespace Watchdog
