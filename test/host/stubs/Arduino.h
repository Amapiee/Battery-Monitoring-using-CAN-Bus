// Header gia lap Arduino/ESP32 toi thieu de chay test logic tren may tinh. Khong dung cho firmware.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
typedef int gpio_num_t; enum { GPIO_NUM_4=4, GPIO_NUM_5=5 };
#define OUTPUT 1
#define INPUT 0
#define HIGH 1
#define LOW 0
enum adc_attenuation_t { ADC_11db };
extern uint32_t g_millis;
inline uint32_t millis(){return g_millis;}
inline void delay(uint32_t){}
inline void pinMode(uint8_t,uint8_t){}
extern uint8_t g_pin_level[64];
inline void digitalWrite(uint8_t p,uint8_t v){ g_pin_level[p]=v; }
inline void analogReadResolution(int){}
inline void analogSetPinAttenuation(uint8_t, adc_attenuation_t){}
uint32_t analogReadMilliVolts(uint8_t);
struct SerialT{ void begin(uint32_t){} size_t println(const char*){return 0U;} template<class...A> size_t printf(const char*,A...){return 0U;} };
extern SerialT Serial;
typedef int esp_err_t;
#define ESP_OK 0
#define pdMS_TO_TICKS(x) (x)
