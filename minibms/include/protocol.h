#pragma once
#include <Arduino.h>

// Giao thuc CAN cua nhom: CAN 2.0A, ID 11 bit, 500 kbit/s, du lieu little-endian.
namespace Protocol {
// Node do -> node giam sat, moi 20 ms
constexpr uint32_t ID_DATA = 0x101U;
// Node giam sat -> bus, moi 50 ms va ngay khi trang thai loi thay doi
constexpr uint32_t ID_STATUS = 0x102U;
// Node do -> node giam sat, moi 50 ms
constexpr uint32_t ID_HEARTBEAT = 0x103U;

// 0x101: [0..1] dien ap mV (uint16) | [2..3] nhiet do 0,01 C (int16, 0x7FFF = loi) | [4] bo dem 0..255
constexpr uint8_t DLC_DATA = 5U;
// 0x102: [0] muc (0 OK, 1 WARNING, 2 TRIP) | [1] mat na loi | [2] ro-le (1 = dong) | [3] bo dem
constexpr uint8_t DLC_STATUS = 4U;
// 0x103: [0] bo dem | [1] co: bit0 = co cam bien nhiet
constexpr uint8_t DLC_HEARTBEAT = 2U;

constexpr int16_t TEMP_INVALID = 0x7FFF;

void encodeU16(uint16_t value, uint8_t out[2]);
uint16_t decodeU16(const uint8_t in[2]);
void encodeI16(int16_t value, uint8_t out[2]);
int16_t decodeI16(const uint8_t in[2]);
} // namespace Protocol
