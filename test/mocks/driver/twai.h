// Mock toi thieu cua driver/twai.h: chi kieu khung CAN.
#pragma once
#include <cstdint>

typedef struct {
  uint32_t extd : 1; // 1 = ID mo rong 29-bit
  uint32_t rtr : 1;  // 1 = remote frame
  uint32_t identifier;
  uint8_t data_length_code;
  uint8_t data[8];
} twai_message_t;
