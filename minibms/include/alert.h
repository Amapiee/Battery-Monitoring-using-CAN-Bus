#pragma once
#include <Arduino.h>

enum class AlertLevel : uint8_t {
  NONE = 0U,
  WARNING = 1U,
  CRITICAL = 2U
};

namespace Alert {
/** Cau hinh LED, coi, ro-le. Ro-le NHA (ngat tai) ngay khi khoi dong: fail-safe. */
void begin();
void update(AlertLevel level);
/** true = dong ro-le (cap tai thu), false = nha ro-le (ngat tai). */
void setRelay(bool closed);
} // namespace Alert
