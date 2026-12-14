#pragma once
#include "OneWire.h"
#define DEVICE_DISCONNECTED_C -127
struct DallasTemperature{ explicit DallasTemperature(OneWire*){} void begin(){} uint8_t getDeviceCount(){return 1;} bool setResolution(uint8_t){return true;} void setWaitForConversion(bool){} int requestTemperatures(){return 0;} float getTempCByIndex(uint8_t){return 25.0f;} };
