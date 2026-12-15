// Nhom test: dong goi / giai ma khung CAN (Protocol EMUS G1)
#pragma once
#include <unity.h>
#include "protocol.h"

static void test_protocol_u16_little_endian_layout() {
  uint8_t b[2] = {0, 0};
  Protocol::encodeU16(0xABCDU, b);
  TEST_ASSERT_EQUAL_UINT8(0xCDU, b[0]); // byte thap truoc
  TEST_ASSERT_EQUAL_UINT8(0xABU, b[1]);
}

static void test_protocol_u16_round_trip() {
  const uint16_t values[] = {0U, 1U, 255U, 256U, 4000U, 0x7FFFU, 0xFFFFU};
  for (const uint16_t v : values) {
    uint8_t b[2];
    Protocol::encodeU16(v, b);
    TEST_ASSERT_EQUAL_UINT16(v, Protocol::decodeU16(b));
  }
}

static void test_protocol_i16_round_trip_including_negative() {
  const int16_t values[] = {0, 1, -1, -1234, 2500, -5500, 12500, 0x7FFF, -32768};
  for (const int16_t v : values) {
    uint8_t b[2];
    Protocol::encodeI16(v, b);
    TEST_ASSERT_EQUAL_INT16(v, Protocol::decodeI16(b));
  }
}

static void test_protocol_spec_constants() {
  // Hop dong giao thuc giua 2 node theo dac ta nhom EMUS G1
  TEST_ASSERT_EQUAL_HEX32(0x101U, Protocol::ID_DATA);
  TEST_ASSERT_EQUAL_HEX32(0x102U, Protocol::ID_STATUS);
  TEST_ASSERT_EQUAL_HEX32(0x103U, Protocol::ID_HEARTBEAT);
  TEST_ASSERT_EQUAL_UINT8(5U, Protocol::DLC_DATA);
  TEST_ASSERT_EQUAL_UINT8(4U, Protocol::DLC_STATUS);
  TEST_ASSERT_EQUAL_UINT8(2U, Protocol::DLC_HEARTBEAT);
  TEST_ASSERT_EQUAL_INT16(0x7FFF, Protocol::TEMP_INVALID);
}
