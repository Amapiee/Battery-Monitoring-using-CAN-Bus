// Nhom test: kich ban gia lap CAN cho Monitor Node (EMUS G1: 0x101 / 0x102 / 0x103)
#pragma once
#include <unity.h>
#include "config.h"
#include "protocol.h"
#include "diagnostics.h"
#include "monitoring.h"
#include "alert.h"
#include "relay.h"

// ---------------- Cong cu gia lap ----------------
static uint8_t g_dataCounter = 0U;
static uint8_t g_hbCounter = 0U;

static void pushData(float volts, float tempC, bool tempOk = true, bool freezeCounter = false,
                     uint8_t dlc = Protocol::DLC_DATA, bool extd = false, bool rtr = false) {
  twai_message_t m{};
  m.identifier = Protocol::ID_DATA;
  m.extd = extd ? 1U : 0U;
  m.rtr = rtr ? 1U : 0U;
  m.data_length_code = dlc;
  const uint16_t mv = static_cast<uint16_t>(volts * 1000.0f + 0.5f);
  Protocol::encodeU16(mv, &m.data[0]);
  const int16_t centi = tempOk ? static_cast<int16_t>(tempC * 100.0f + ((tempC >= 0.0f) ? 0.5f : -0.5f))
                               : Protocol::TEMP_INVALID;
  Protocol::encodeI16(centi, &m.data[2]);
  m.data[4] = g_dataCounter;
  if (!freezeCounter) {
    g_dataCounter = static_cast<uint8_t>(g_dataCounter + 1U);
  }
  g_rxQueue.push_back(m);
}

static void pushHeartbeat(bool extd = false, bool rtr = false) {
  twai_message_t m{};
  m.identifier = Protocol::ID_HEARTBEAT;
  m.extd = extd ? 1U : 0U;
  m.rtr = rtr ? 1U : 0U;
  m.data_length_code = Protocol::DLC_HEARTBEAT;
  m.data[0] = g_hbCounter;
  m.data[1] = 1U;
  g_hbCounter = static_cast<uint8_t>(g_hbCounter + 1U);
  g_rxQueue.push_back(m);
}

// Chay n khung du lieu 0x101 (moi 20 ms) kem heartbeat 0x103 (moi 50 ms)
static void frames(uint16_t n, float volts, float tempC, bool tempOk = true) {
  for (uint16_t i = 0U; i < n; ++i) {
    g_mockMillis += DATA_PERIOD_MS;
    pushData(volts, tempC, tempOk);
    if ((g_mockMillis % HEARTBEAT_PERIOD_MS) < DATA_PERIOD_MS) {
      pushHeartbeat();
    }
    Monitoring::update();
  }
}

static void idle(uint32_t ms) {
  for (uint32_t t = 0U; t < ms; t += 10U) {
    g_mockMillis += 10U;
    Monitoring::update();
  }
}

static bool relayClosed() {
  return (g_pinLevel[RELAY_PIN_1] == RELAY_ON_LEVEL) && (g_pinLevel[RELAY_PIN_2] == RELAY_ON_LEVEL);
}
static bool relayOpen() {
  return (g_pinLevel[RELAY_PIN_1] != RELAY_ON_LEVEL) && (g_pinLevel[RELAY_PIN_2] != RELAY_ON_LEVEL);
}
static bool hasFault(Fault f) { return Diagnostics::isActive(f); }

static void bringOnline(float volts = 3.70f, float tempC = 25.0f) {
  frames(10U, volts, tempC);
  TEST_ASSERT_EQUAL_UINT32(0U, Diagnostics::activeMask());
  TEST_ASSERT_TRUE(relayClosed());
}

// ---------------- Khoi dong / fail-safe ----------------
static void test_mon_boot_forces_relay_open_even_if_pins_were_high() {
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(OUTPUT, g_pinMode[RELAY_PIN_1]);
  TEST_ASSERT_EQUAL_UINT8(OUTPUT, g_pinMode[RELAY_PIN_2]);
  TEST_ASSERT_FALSE(Relay::isClosed());
}

static void test_mon_startup_grace_and_timeout_keep_relay_open() {
  idle(1500U); // trong 2 s cho khoi dong: chua bao loi timeout nhung ro-le van NHA
  TEST_ASSERT_FALSE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());

  idle(600U); // vuot STARTUP_GRACE_MS (2000 ms): bat loi timeout, bat LED/coi
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[LED_PIN]);
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[BUZZER_PIN]);
}

static void test_mon_normal_data_closes_relay() {
  bringOnline(3.70f, 25.0f);
  TEST_ASSERT_TRUE(Relay::isClosed());
  TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[LED_PIN]);
  TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[BUZZER_PIN]);
}

static void test_mon_watchdog_started_once_and_fed_every_loop() {
  TEST_ASSERT_EQUAL_UINT32(1U, g_watchdogBegins);
  const uint32_t before = g_watchdogFeeds;
  frames(10U, 3.70f, 25.0f);
  TEST_ASSERT_EQUAL_UINT32(before + 10U, g_watchdogFeeds);
}

static void test_mon_response_time_matches_readme() {
  TEST_ASSERT_EQUAL_UINT32(40U, DATA_PERIOD_MS * TRIP_CONFIRM_FRAMES); // 2 khung x 20ms = 40ms <= 100ms
}

// ---------------- Qua ap / thap ap ----------------
static void test_mon_overvoltage_needs_two_frames_then_opens_relay() {
  bringOnline();
  frames(1U, 4.30f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
  frames(1U, 4.30f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayOpen());
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[LED_PIN]);
  TEST_ASSERT_EQUAL_UINT8(HIGH, g_pinLevel[BUZZER_PIN]);
}

static void test_mon_overvoltage_threshold_boundary() {
  bringOnline();
  frames(5U, 4.25f, 25.0f); // dung 4.25V khong loi (ngat khi > 4.25V)
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  frames(2U, 4.26f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
}

static void test_mon_overvoltage_hysteresis_and_50_frame_recovery() {
  bringOnline();
  frames(2U, 4.30f, 25.0f);
  TEST_ASSERT_TRUE(relayOpen());

  // 4.20 V nam trong vung tre (giua 4.15 V va 4.25 V) -> khong duoc dong lai
  frames(100U, 4.20f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayOpen());

  // 49 khung trong vung an toan -> van giu ngat
  frames(49U, 3.70f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayOpen());

  // Khung an toan thu 50 -> dong lai
  frames(1U, 3.70f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_voltage_noise_does_not_trip() {
  bringOnline();
  for (int i = 0; i < 100; ++i) {
    frames(1U, (i % 2 == 0) ? 4.30f : 3.70f, 25.0f);
  }
  TEST_ASSERT_EQUAL_UINT32(0U, Diagnostics::activeMask());
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_undervoltage_trip_hysteresis_and_recovery() {
  bringOnline();
  frames(1U, 2.70f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_UNDERVOLT));
  frames(1U, 2.70f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_UNDERVOLT));
  TEST_ASSERT_TRUE(relayOpen());

  // 2.95 V nam trong vung tre (< 3.00 V) -> chua dong lai
  frames(60U, 2.95f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_UNDERVOLT));
  TEST_ASSERT_TRUE(relayOpen());

  // 50 khung > 3.00 V -> dong lai
  frames(50U, 3.70f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_UNDERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_undervoltage_threshold_boundary() {
  bringOnline();
  frames(10U, 2.80f, 25.0f); // dung 2.80V khong loi (ngat khi < 2.80V)
  TEST_ASSERT_FALSE(hasFault(FAULT_UNDERVOLT));
  frames(2U, 2.79f, 25.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_UNDERVOLT));
}

// ---------------- Nhiet do ----------------
static void test_mon_overtemp_trip_hysteresis_and_recovery() {
  bringOnline();
  frames(2U, 3.70f, 61.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayOpen());

  // 57 C nam trong vung tre (giua 55 C va 60 C) -> giu ngat
  frames(60U, 3.70f, 57.0f);
  TEST_ASSERT_TRUE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayOpen());

  frames(50U, 3.70f, 25.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_temp_at_60c_is_not_a_fault() {
  bringOnline(3.70f, 60.0f);
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERTEMP));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_warning_temp_hysteresis_blinks_led_without_trip() {
  bringOnline(3.70f, 51.0f); // >= 50 C -> bat canh bao som
  bool ledSeenHigh = false;
  bool ledSeenLow = false;
  for (int i = 0; i < 60; ++i) {
    frames(1U, 3.70f, 49.0f); // trong vung tre (48..50 C) -> van giu canh bao
    TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[BUZZER_PIN]);
    TEST_ASSERT_TRUE(relayClosed());
    if (g_pinLevel[LED_PIN] == HIGH) {
      ledSeenHigh = true;
    } else {
      ledSeenLow = true;
    }
  }
  TEST_ASSERT_TRUE(ledSeenHigh);
  TEST_ASSERT_TRUE(ledSeenLow);

  // Ha xuong <= 48 C -> tat canh bao
  frames(2U, 3.70f, 48.0f);
  TEST_ASSERT_EQUAL_UINT8(LOW, g_pinLevel[LED_PIN]);
}

static void test_mon_sensor_error_code_raises_fault_and_recovers() {
  bringOnline();
  frames(1U, 3.70f, 25.0f, false); // 0x7FFF = cam bien loi
  TEST_ASSERT_TRUE(hasFault(FAULT_TEMP_SENSOR));
  TEST_ASSERT_TRUE(relayOpen());

  frames(1U, 3.70f, 25.0f, true);
  TEST_ASSERT_FALSE(hasFault(FAULT_TEMP_SENSOR));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_rapid_temp_rise_detected_and_clears_with_hysteresis() {
  bringOnline();
  float t = 25.0f;
  bool detected = false;
  for (int i = 0; (i < 300) && (!detected); ++i) {
    t += 0.02f; // +1.0 C/s (>= 0.5 C/s)
    frames(1U, 3.70f, t);
    detected = hasFault(FAULT_RAPID_TEMP_RISE);
  }
  TEST_ASSERT_TRUE(detected);
  TEST_ASSERT_TRUE(relayOpen());

  // Giu nhiet on dinh (0.0 C/s <= 0.3 C/s) qua cua so 2 s -> het loi
  frames(120U, 3.70f, t);
  TEST_ASSERT_FALSE(hasFault(FAULT_RAPID_TEMP_RISE));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_slow_temp_drift_is_not_rapid_rise() {
  bringOnline();
  float t = 25.0f;
  for (int i = 0; i < 300; ++i) {
    t += 0.005f; // +0.25 C/s (< 0.5 C/s)
    frames(1U, 3.70f, t);
  }
  TEST_ASSERT_FALSE(hasFault(FAULT_RAPID_TEMP_RISE));
  TEST_ASSERT_TRUE(relayClosed());
}

// ---------------- Mat tin hieu CAN / Heartbeat / Treo counter ----------------
static void test_mon_can_timeout_after_100ms_opens_relay_and_hides_stale_display() {
  bringOnline();
  idle(90U); // < 100 ms: chua timeout
  TEST_ASSERT_FALSE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayClosed());

  idle(30U); // > 100 ms: timeout ngay, nha ro-le
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());

  idle(250U); // cho OLED refresh -> khong hien so cu
  TEST_ASSERT_TRUE(g_lastDisplayTimeout);
  TEST_ASSERT_FALSE(g_lastDisplayTempValid);
  TEST_ASSERT_FALSE(g_lastDisplayVoltValid);
  TEST_ASSERT_FALSE(g_lastDisplayRelayClosed);
}

static void test_mon_heartbeat_timeout_after_150ms_opens_relay() {
  bringOnline();
  // Van gui 0x101 moi 20 ms nhung ngung heartbeat 0x103 trong 200 ms (> 150 ms)
  for (int i = 0; i < 10; ++i) {
    g_mockMillis += DATA_PERIOD_MS;
    pushData(3.70f, 25.0f);
    Monitoring::update();
  }
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
}

static void test_mon_frozen_data_counter_detected_as_timeout() {
  bringOnline();
  // Node do bi treo: gui lap lai cung gia tri counter[4] > 100 ms sau khung hop le cuoi
  for (int i = 0; i < 7; ++i) {
    g_mockMillis += DATA_PERIOD_MS;
    pushData(3.70f, 25.0f, true, true); // freezeCounter = true
    pushHeartbeat();
    Monitoring::update();
  }
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
}

// ---------------- Khung khong hop le ----------------
static void test_mon_extended_id_and_rtr_frames_are_ignored() {
  bringOnline();
  for (int i = 0; i < 10; ++i) {
    g_mockMillis += DATA_PERIOD_MS;
    pushData(9.0f, 25.0f, true, false, Protocol::DLC_DATA, true, false);  // 29-bit
    pushData(9.0f, 25.0f, true, false, Protocol::DLC_DATA, false, true);  // RTR
    pushData(3.70f, 25.0f);
    pushHeartbeat();
    Monitoring::update();
  }
  TEST_ASSERT_FALSE(hasFault(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(relayClosed());
}

static void test_mon_only_invalid_frames_never_close_relay() {
  for (int i = 0; i < 100; ++i) {
    g_mockMillis += DATA_PERIOD_MS;
    pushData(3.70f, 25.0f, true, false, Protocol::DLC_DATA, true, false); // extended
    pushData(3.70f, 25.0f, true, false, 2U, false, false);                // DLC qua ngan
    twai_message_t unknown{};
    unknown.identifier = 0x7FFU;
    unknown.data_length_code = 5U;
    g_rxQueue.push_back(unknown);
    Monitoring::update();
  }
  TEST_ASSERT_TRUE(hasFault(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_TRUE(relayOpen());
}

// ---------------- Khung trang thai 0x102 & dau ra phu ----------------
static void test_mon_status_frame_0x102_sent_periodically_and_on_fault_change() {
  bringOnline();
  g_txLog.clear();
  idle(60U);
  bool statusFound = false;
  for (const twai_message_t &m : g_txLog) {
    if ((m.identifier == Protocol::ID_STATUS) && (m.data_length_code == Protocol::DLC_STATUS)) {
      statusFound = true;
      TEST_ASSERT_EQUAL_UINT8(0U, m.data[0]); // AlertLevel::NONE
      TEST_ASSERT_EQUAL_UINT8(0U, m.data[1]); // mask = 0
      TEST_ASSERT_EQUAL_UINT8(1U, m.data[2]); // relay closed = 1
    }
  }
  TEST_ASSERT_TRUE(statusFound);

  // Khi co loi moi -> gui ngay 0x102 voi muc CRITICAL, relay = 0
  g_txLog.clear();
  frames(2U, 4.30f, 25.0f);
  bool tripStatusFound = false;
  for (const twai_message_t &m : g_txLog) {
    if ((m.identifier == Protocol::ID_STATUS) && (m.data[0] == static_cast<uint8_t>(AlertLevel::CRITICAL))) {
      tripStatusFound = true;
      TEST_ASSERT_EQUAL_UINT8(0U, m.data[2]); // relay open = 0
      TEST_ASSERT_NOT_EQUAL_UINT8(0U, m.data[1]);
    }
  }
  TEST_ASSERT_TRUE(tripStatusFound);
}

static void test_mon_display_refreshes_every_250ms_and_can_recovery_is_polled() {
  const uint32_t displayBefore = g_displayUpdates;
  const uint32_t pollBefore = g_recoveryPolls;
  frames(50U, 3.70f, 25.0f); // 1 giay
  TEST_ASSERT_UINT32_WITHIN(1U, 4U, g_displayUpdates - displayBefore);
  TEST_ASSERT_EQUAL_UINT32(pollBefore + 50U, g_recoveryPolls);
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
