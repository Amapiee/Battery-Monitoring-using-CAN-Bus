#pragma once
#include <cstdint>
#include "Wire.h"
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_WHITE 1
struct Adafruit_SSD1306{ Adafruit_SSD1306(int16_t,int16_t,TwoWire*,int8_t){} bool begin(int,uint8_t){return true;} void clearDisplay(){} void setTextColor(int){} void setTextWrap(bool){} void display(){} void setTextSize(int){} void setCursor(int,int){}
 size_t print(const char*){return 0;} size_t println(const char*){return 0;} size_t print(float,int){return 0;} };
