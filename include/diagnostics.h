#pragma once
#include <Arduino.h>

enum Fault : uint8_t {
  FAULT_NONE = 0U,
  FAULT_TEMP_SENSOR = 1U,
  FAULT_CAN_TIMEOUT = 2U,
  FAULT_OVERTEMP = 3U,
  FAULT_OVERVOLT = 4U,
  FAULT_RAPID_TEMP_RISE = 5U,
  FAULT_UNDERVOLT = 6U
};

namespace Diagnostics {
/** Xoa toan bo co loi va dat chuoi tom tat ve "NORMAL". */
void reset();

void set(Fault fault, bool active);
uint32_t activeMask();

/** Tra ve true neu loi dang active. */
bool isActive(Fault fault);

/** Tra ve chuoi tinh ket thuc bang null tom tat cac loi dang hoat dong (khong cap phat heap). */
const char *summary();
} // namespace Diagnostics
