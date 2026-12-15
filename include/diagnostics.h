#pragma once
#include <Arduino.h>

enum Fault : uint8_t {
  FAULT_NONE = 0,
  FAULT_TEMP_SENSOR = 1,
  FAULT_CAN_TIMEOUT = 2,
  FAULT_OVERTEMP = 3,
  FAULT_OVERVOLT = 4,
  FAULT_RAPID_TEMP_RISE = 5,
  FAULT_UNDERVOLT = 6
};

namespace Diagnostics {
/** Clear all faults and debounce counters. */
void reset();

/** Set or clear a fault immediately (no debounce). Use for conditions already filtered by time (e.g. CAN timeout). */
void set(Fault fault, bool active);

/**
 * Debounced update, call once per received frame of the monitored signal.
 * A fault is raised after FAULT_SET_FRAMES consecutive frames with condition == true,
 * and cleared after FAULT_CLEAR_FRAMES consecutive frames with condition == false.
 */
void report(Fault fault, bool condition);

uint32_t activeMask();

/** Return a static null-terminated summary of active faults (zero heap allocation). */
const char *summary();
} // namespace Diagnostics
