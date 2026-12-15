#pragma once
#include <Arduino.h>
#include "driver/twai.h"

namespace CanBus {
/** Install and start the ESP32 TWAI driver at CAN_BITRATE. */
bool begin();

/** Transmit a standard 11-bit CAN frame (0..8 bytes). */
bool send(uint32_t id, const uint8_t *data, uint8_t length);

/** Receive a CAN frame with timeout_ms wait. */
bool receive(twai_message_t &message, uint32_t timeout_ms = 10);

/** Recover TWAI controller automatically if it enters BUS_OFF or STOPPED state. */
void pollRecovery();
} // namespace CanBus
