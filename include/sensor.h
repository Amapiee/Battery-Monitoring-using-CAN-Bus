#pragma once
#include <Arduino.h>

namespace Sensor {
/** Initialize DS18B20 (12-bit, first reading cached) and calibrated ADC input. */
bool begin();

/** Return the latest cached DS18B20 temperature in C without blocking. */
float readTemperatureC();

/** Sample and average calibrated ADC millivolts, scaled by divider ratio. */
float readVoltageV();
} // namespace Sensor
