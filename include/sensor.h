#pragma once
#include <Arduino.h>

namespace Sensor {
/** Khoi tao DS18B20 (12-bit, luu cache lan doc dau) va ngo vao ADC da hieu chuan. */
bool begin();

/** Tra ve nhiet do DS18B20 gan nhat trong cache (do C) ma khong chan CPU. */
float readTemperatureC();

/** Lay mau va tinh trung binh dien ap ADC (mV) da hieu chuan, nhan voi he so cau chia ap. */
float readVoltageV();
} // namespace Sensor
