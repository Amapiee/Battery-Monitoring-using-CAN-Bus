// Mock toi thieu cua Arduino.h de chay unit test tren may tinh (env:native).
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x01
#define OUTPUT 0x03

// Chi du cac chan duoc dung trong config.h
enum gpio_num_t { GPIO_NUM_4 = 4, GPIO_NUM_5 = 5 };

// ---- Thoi gian gia lap: test tu dieu khien ----
inline uint32_t g_mockMillis = 0;
inline uint32_t millis() { return g_mockMillis; }
inline void delay(uint32_t) {}

// ---- GPIO gia lap: ghi lai muc va che do cua tung chan ----
inline uint8_t g_pinLevel[40] = {};
inline uint8_t g_pinMode[40] = {};
inline void pinMode(uint8_t pin, uint8_t mode) { g_pinMode[pin] = mode; }
inline void digitalWrite(uint8_t pin, uint8_t level) { g_pinLevel[pin] = level; }

// ---- Serial gia lap: bo qua toan bo dau ra ----
struct MockSerial {
  void begin(unsigned long) {}
  void println(const char *) {}
  __attribute__((format(printf, 2, 3))) int printf(const char *, ...) { return 0; }
};
inline MockSerial Serial;
