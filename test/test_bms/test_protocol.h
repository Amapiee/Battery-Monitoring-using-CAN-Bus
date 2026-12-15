// Nhom test: dong goi / giai ma khung CAN (Protocol)
#pragma once
#include <unity.h>
#include "protocol.h"

static void test_protocol_u16_little_endian_layout() {
  uint8_t b[2] = {0, 0};
  Protocol::encodeU16(0x1234, b);
  TEST_ASSERT_EQUAL_UINT8(0x34, b[0]); // byte thap truoc
  TEST_ASSERT_EQUAL_UINT8(0x12, b[1]);
}

static void test_protocol_u16_round_trip() {
  const uint16_t values[] = {0, 1, 255, 256, 4000, 0x7FFF, 0xFFFF};
  for (const uint16_t v : values) {
    uint8_t b[2];
    Protocol::encodeU16(v, b);
    TEST_ASSERT_EQUAL_UINT16(v, Protocol::decodeU16(b));
  }
}

static void test_protocol_i16_round_trip_including_negative() {
  const int16_t values[] = {0, 1, -1, 2500, -5500, 12500, 0x7FFF, -32768};
  for (const int16_t v : values) {
    uint8_t b[2];
    Protocol::encodeI16(v, b);
    TEST_ASSERT_EQUAL_INT16(v, Protocol::decodeI16(b));
  }
}

static void test_protocol_spec_constants() {
  // Hop dong giao thuc giua 2 node: doi gia tri o day la doi giao thuc
  TEST_ASSERT_EQUAL_HEX32(0x100, Protocol::ID_VOLTAGE);
  TEST_ASSERT_EQUAL_HEX32(0x101, Protocol::ID_TEMPERATURE);
  TEST_ASSERT_EQUAL_UINT8(4, Protocol::DLC);
}
