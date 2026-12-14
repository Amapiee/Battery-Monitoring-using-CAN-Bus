#include "protocol.h"

namespace Protocol {
void encodeU16(uint16_t v, uint8_t o[2]) {
  o[0] = static_cast<uint8_t>(v & 0x00FFU);          // byte thap LSB dat truoc
  o[1] = static_cast<uint8_t>((v >> 8U) & 0x00FFU);  // byte cao MSB dat sau
}

uint16_t decodeU16(const uint8_t in[2]) {
  // MISRA 10.3/10.8: ghep trong uint32_t roi moi ep ve uint16_t
  const uint32_t lo = static_cast<uint32_t>(in[0]);
  const uint32_t hi = static_cast<uint32_t>(in[1]) << 8U;
  return static_cast<uint16_t>(lo | hi);
}

void encodeI16(int16_t v, uint8_t o[2]) {
  encodeU16(static_cast<uint16_t>(v), o); // Tai su dung encodeU16 (bu 2 giu nguyen bit)
}

int16_t decodeI16(const uint8_t in[2]) {
  return static_cast<int16_t>(decodeU16(in));
}
} // namespace Protocol
