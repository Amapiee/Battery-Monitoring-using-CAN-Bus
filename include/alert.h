#pragma once
#include <Arduino.h>

enum class AlertLevel : uint8_t {
  NONE = 0U,
  WARNING = 1U,
  CRITICAL = 2U
};

namespace Alert {
/** Cau hinh LED va coi o trang thai tat ban dau. */
void begin();
void update(AlertLevel level);
} // namespace Alert
