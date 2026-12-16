#pragma once
#include <Arduino.h>
#include "driver/twai.h"

namespace CanBus {
/** Cai dat va khoi dong driver TWAI ESP32 o toc do CAN_BITRATE. */
bool begin();

/** Truyen khung CAN chuan 11-bit (0..8 byte). */
bool send(uint32_t id, const uint8_t *data, uint8_t length);

/** Nhan khung CAN voi thoi gian cho timeout_ms. */
bool receive(twai_message_t &message, uint32_t timeout_ms = 10);

/** Tu dong khoi phuc bo dieu khien TWAI neu roi vao trang thai BUS_OFF hoac STOPPED. */
void pollRecovery();
} // namespace CanBus
