#pragma once
#include <Arduino.h>

namespace Display {
bool begin();
/**
 * tempValid / voltValid = false -> hien "--" thay vi so lieu cu.
 * canTimeout = true -> hien "CAN: TIMEOUT". relayClosed -> trang thai tai thu.
 */
void update(float tempC, float voltageV, bool tempValid, bool voltValid, bool canTimeout, bool relayClosed,
            bool warning, const char *faults);
} // namespace Display
