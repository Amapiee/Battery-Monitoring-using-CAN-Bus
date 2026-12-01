#pragma once
#include <Arduino.h>

enum class AlertLevel : uint8_t {
  NONE = 0,
  WARNING = 1,
  CRITICAL = 2
};

namespace Alert {
void begin();
void update(AlertLevel level);
} // namespace Alert
