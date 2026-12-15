// Nhom test: kich ban gia lap CAN cho Monitor Node (Monitoring + Diagnostics + Alert + Relay)
#pragma once
#include <unity.h>
#include "config.h"
#include "protocol.h"
#include "diagnostics.h"
#include "monitoring.h"
#include "relay.h"

// ---------------- Cong cu gia lap ----------------
static void pushFrame(uint32_t id, uint16_t raw, uint8_t dlc = Protocol::DLC, bool extd = false, bool rtr = false) {
  twai_message_t m{};
  m.identifier = id;
  m.extd = extd ? 1U : 0U;
  m.rtr = rtr ? 1U : 0U;
  m.data_length_code = dlc;
  Protocol::encodeU16(raw, m.data);
  g_rxQueue.push_back(m);
}

static uint16_t toMv(float volts) { return static_cast<uint16_t>(volts * 1000.0f + 0.5f); }
static uint16_t toCenti(float tempC, bool valid) {
  if (!valid) return 0x7FFF;
  return static_cast<uint16_t>(static_cast<int16_t>(tempC * 100.0f));
}

// Mot chu ky cua Sensor Node: 20ms troi qua, 1 khung dien ap + 1 khung nhiet do, roi Monitor chay 1 vong
static void tick(float volts, float tempC, bool tempValid = true) {
  g_mockMillis += SAMPLE_PERIOD_MS;
  pushFrame(Protocol::ID_VOLTAGE, toMv(volts));
  pushFrame(Protocol::ID_TEMPERATURE, toCenti(tempC, tempValid));
  Monitoring::update();
}

static void ticks(uint16_t n, float volts, float tempC, bool tempValid = true) {
  for (uint16_t i = 0; i < n; ++i) tick(volts, tempC, tempValid);
}

static bool relayClosed() {
  return g_pinLevel[RELAY_PIN_1] == RELAY_ON_LEVEL && g_pinLevel[RELAY_PIN_2] == RELAY_ON_LEVEL;
}
static bool relayOpen() {
  return g_pinLevel[RELAY_PIN_1] != RELAY_ON_LEVEL && g_pinLevel[RELAY_PIN_2] != RELAY_ON_LEVEL;
}
static bool hasFault(Fault f) { return (Diagnostics::activeMask() & (1UL << f)) != 0U; }

// Dua he thong ve trang thai binh thuong (khoi dong + du khung an toan de ro-le dong)
static void bringOnline(float volts = 4.0f, float tempC = 25.0f) {
  ticks(60, volts, tempC);
  TEST_ASSERT_EQUAL_UINT32(0, Diagnostics::activeMask());
  TEST_ASSERT_TRUE(relayClosed());
}

// ---------------- Khoi dong / fail-safe ----------------
static void test_mon_boot_forces_relay_open_even_if_pins_were_high() {
  // setUp() da dat moi chan HIGH truoc Monitoring::begin()
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(OUTPUT, g_pinMode[RELAY_PIN_1]);
  TEST_ASSERT_EQUAL_UINT8(OUTPUT, g_pinMode[RELAY_PIN_2]);
  TEST_ASSERT_FALSE(Relay::isClosed());
}

static void test_mon_no_data_at_boot_keeps_relay_open() {
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  g_mockMillis += 5000;
  Monitoring::update(); // khong co khung nao
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[LED_PIN]);
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[BUZZER_PIN]);
}

static void test_mon_boot_closes_relay_only_after_100_safe_frames() {
  ticks(45, 4.0f, 25.0f); // 90 khung
  TEST_ASSERT_TRUE(relayOpen());
  ticks(10, 4.0f, 25.0f); // tong 110 khung
  TEST_ASSERT_TRUE(relayClosed());
  TEST_ASSERT_EQUAL_UINT32(0, Diagnostics::activeMask());
  TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[BUZZER_PIN]);
  TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[LED_PIN]);
}

static void test_mon_watchdog_started_once_and_fed_every_loop() {
  TEST_ASSERT_EQUAL_UINT32(1, g_watchdogBegins);
  const uint32_t before = g_watchdogFeeds;
  ticks(10, 4.0f, 25.0f);
  TEST_ASSERT_EQUAL_UINT32(before + 10, g_watchdogFeeds);
}

static void test_mon_response_time_matches_readme() {
  TEST_ASSERT_EQUAL_UINT32(40, SAMPLE_PERIOD_MS * FAULT_SET_FRAMES); // 2 khung x 20ms = ~40ms
}

// ---------------- Qua ap / thap ap ----------------
static void test_mon_overvoltage_needs_two_frames_then_opens_relay() {
  bringOnline();
  tick(5.2f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT)); // 1 khung: chua du
  TEST_ASSERT_TRUE(relayClosed());
  tick(5.2f, 25.0f);                           // khung thu 2 (~40ms)
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[LED_PIN]);
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[BUZZER_PIN]);
}

static void test_mon_overvoltage_threshold_boundary() {
  bringOnline();
  ticks(5, 4.999f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  ticks(2, 5.0f, 25.0f); // >= 5.0V la loi
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
}

static void test_mon_overvoltage_recovers_after_100_safe_frames_and_relay_recloses() {
  bringOnline();
  ticks(2, 5.5f, 25.0f);
  TEST_ASSERT_TRUE(relayOpen());
  ticks(99, 4.0f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayOpen());
  tick(4.0f, 25.0f); // khung an toan thu 100
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_voltage_noise_does_not_trip() {
  bringOnline();
  for (int i = 0; i < 100; ++i) {
    tick((i % 2 == 0) ? 5.5f : 4.0f, 25.0f); // xen ke khung xau/tot, khong bao gio 2 khung xau lien tiep
  }
  TEST_ASSERT_EQUAL_UINT32(0, Diagnostics::activeMask());
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_undervoltage_below_3v_opens_relay() {
  bringOnline();
  tick(2.9f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_UNDERVOLT));
  tick(2.9f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_UNDERVOLT));
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_undervoltage_threshold_boundary() {
  bringOnline();
  ticks(10, 3.0f, 25.0f); // dung 3.0V khong phai loi (loi khi < 3.0V)
  TEST_ASSERT_FALSE(hasFault(FAULT_UNDERVOLT));
  ticks(2, 2.999f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_UNDERVOLT));
}

// ---------------- Nhiet do ----------------
static void test_mon_overtemp_at_45c_opens_relay() {
  bringOnline();
  ticks(2, 4.0f, 45.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_temp_below_45c_is_not_a_fault() {
  bringOnline(4.0f, 44.9f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_warning_temp_blinks_led_without_buzzer_or_relay_trip() {
  bringOnline(4.0f, 36.0f); // >= 35C, < 45C
  bool ledSeenHigh = false;
  bool ledSeenLow = false;
  for (int i = 0; i < 60; ++i) { // 1.2 giay > 2 nua chu ky nhap nhay
    tick(4.0f, 36.0f);
    TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[BUZZER_PIN]);
    TEST_ASSERT_TRUE(relayClosed());
    if (g_pinLevel[LED_PIN] == HIGH) ledSeenHigh = true; else ledSeenLow = true;
  }
  TEST_ASSERT_TRUE(ledSeenHigh);
  TEST_ASSERT_TRUE(ledSeenLow);
}

static void test_mon_sensor_error_code_raises_fault_and_recovers() {
  bringOnline();
  ticks(2, 4.0f, 0.0f, false); // 0x7FFF = cam bien mat ket noi
  TEST_ASSERT_TRUE(hasFault(FAULT_TEMP_SENSOR));
  TEST_ASSERT_TRUE(relayOpen());
  ticks(100, 4.0f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_TEMP_SENSOR));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_rapid_temp_rise_detected() {
  bringOnline();
  float t = 25.0f;
  bool detected = false;
  for (int i = 0; i < 300 && !detected; ++i) {
    t += 0.02f; // +1.0 C/s (>= 0.5 C/s)
    tick(4.0f, t);
    detected = hasFault(FAULT_RAPID_TEMP_RISE);
  }
  TEST_ASSERT_TRUE(detected);
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_slow_temp_drift_is_not_rapid_rise() {
  bringOnline();
  float t = 25.0f;
  for (int i = 0; i < 300; ++i) {
    t += 0.005f; // +0.25 C/s (< 0.5 C/s)
    tick(4.0f, t);
  }
  TEST_ASSERT_FALSE(hasFault(FAULT_RAPID_TEMP_RISE));
  TEST_ASSERT_TRUE(relayClosed());
}

// ---------------- Mat tin hieu CAN ----------------
static void test_mon_can_timeout_after_300ms_opens_relay_immediately() {
  bringOnline();
  g_mockMillis += CAN_TIMEOUT_MS; // dung 300ms: chua timeout (dieu kien la > 300ms)
  Monitoring::update();
  TEST_ASSERT_FALSE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayClosed());
  g_mockMillis += 1;
  Monitoring::update();
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT)); // bat loi ngay, khong debounce
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_can_recovery_needs_100_safe_frames_before_relay_recloses() {
  bringOnline();
  g_mockMillis += 1000;
  Monitoring::update();
  TEST_ASSERT_TRUE(relayOpen());
  ticks(45, 4.0f, 25.0f); // 90 khung
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
  ticks(10, 4.0f, 25.0f); // 110 khung
  TEST_ASSERT_FALSE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_losing_only_temperature_frames_counts_as_can_timeout() {
  bringOnline();
  for (int i = 0; i < 20; ++i) { // 400ms chi con khung dien ap
    g_mockMillis += SAMPLE_PERIOD_MS;
    pushFrame(Protocol::ID_VOLTAGE, toMv(4.0f));
    Monitoring::update();
  }
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_can_loss_flapping_keeps_relay_open() {
  bringOnline();
  g_mockMillis += 1000;
  Monitoring::update();
  for (int i = 0; i < 10; ++i) { // link chap chon: vai khung roi mat 400ms, lap lai
    ticks(5, 4.0f, 25.0f);
    g_mockMillis += 400;
    Monitoring::update();
    TEST_ASSERT_TRUE(relayOpen());
  }
}

// ---------------- Khung khong hop le ----------------
static void test_mon_extended_id_and_rtr_frames_are_ignored() {
  bringOnline();
  for (int i = 0; i < 10; ++i) {
    g_mockMillis += SAMPLE_PERIOD_MS;
    pushFrame(Protocol::ID_VOLTAGE, toMv(9.0f), Protocol::DLC, true, false); // 29-bit trung ID
    pushFrame(Protocol::ID_VOLTAGE, toMv(9.0f), Protocol::DLC, false, true); // RTR trung ID
    pushFrame(Protocol::ID_VOLTAGE, toMv(4.0f));
    pushFrame(Protocol::ID_TEMPERATURE, toCenti(25.0f, true));
    Monitoring::update();
  }
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_only_invalid_frames_never_close_relay() {
  for (int i = 0; i < 100; ++i) {
    g_mockMillis += SAMPLE_PERIOD_MS;
    pushFrame(Protocol::ID_VOLTAGE, toMv(4.0f), Protocol::DLC, true, false); // extended
    pushFrame(Protocol::ID_TEMPERATURE, toCenti(25.0f, true), 1);            // DLC qua ngan
    pushFrame(0x7FF, 1234);                                                  // ID la
    Monitoring::update();
  }
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
}

// ---------------- Dau ra phu ----------------
static void test_mon_display_refreshes_every_250ms_and_can_recovery_is_polled() {
  const uint32_t displayBefore = g_displayUpdates;
  const uint32_t pollBefore = g_recoveryPolls;
  ticks(50, 4.0f, 25.0f); // 1 giay
  TEST_ASSERT_UINT32_WITHIN(1, 4, g_displayUpdates - displayBefore);
  TEST_ASSERT_EQUAL_UINT32(pollBefore + 50, g_recoveryPolls);
}

// ---------------- Relay module ----------------
static void test_relay_follows_allow_flag_and_is_open_after_begin() {
  Relay::update(true);
  TEST_ASSERT_TRUE(relayClosed());
  TEST_ASSERT_TRUE(Relay::isClosed());
  Relay::update(false);
  TEST_ASSERT_TRUE(relayOpen());
  Relay::update(true);
  Relay::begin(); // khoi dong lai phai luon nha
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_FALSE(Relay::isClosed());
}
