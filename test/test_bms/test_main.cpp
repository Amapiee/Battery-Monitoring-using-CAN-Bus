// Unit test tren may tinh (pio test -e native). Moi module phan cung duoc thay bang mock.
#include <unity.h>
#include "../mocks/mock_modules.h"
#include "test_protocol.h"
#include "test_diagnostics.h"
#include "test_monitoring.h"

// Chay truoc moi test: dua moi thu ve trang thai "vua cap nguon"
void setUp(void) {
  g_mockMillis = 1000U;
  g_dataCounter = 0U;
  g_hbCounter = 0U;
  g_rxQueue.clear();
  g_txLog.clear();
  g_canBeginOk = true;
  g_recoveryPolls = 0U;
  g_watchdogBegins = 0U;
  g_watchdogFeeds = 0U;
  g_displayUpdates = 0U;
  g_lastDisplayTimeout = false;
  g_lastDisplayTempValid = false;
  g_lastDisplayVoltValid = false;
  g_lastDisplayRelayClosed = false;
  memset(g_pinLevel, HIGH, sizeof(g_pinLevel)); // chung minh begin() tu dua ro-le/LED/coi ve muc an toan
  Monitoring::begin();
}

void tearDown(void) {}

int main(int, char **) {
  UNITY_BEGIN();
  // Protocol (EMUS G1: 0x101 / 0x102 / 0x103)
  RUN_TEST(test_protocol_u16_little_endian_layout);
  RUN_TEST(test_protocol_u16_round_trip);
  RUN_TEST(test_protocol_i16_round_trip_including_negative);
  RUN_TEST(test_protocol_spec_constants);
  // Diagnostics
  RUN_TEST(test_diag_initially_normal);
  RUN_TEST(test_diag_set_and_is_active);
  RUN_TEST(test_diag_summary_lists_faults_without_trailing_space);
  RUN_TEST(test_diag_invalid_fault_ids_are_ignored);
  // Monitor node: kich ban CAN & bao ve
  RUN_TEST(test_mon_boot_forces_relay_open_even_if_pins_were_high);
  RUN_TEST(test_mon_startup_grace_and_timeout_keep_relay_open);
  RUN_TEST(test_mon_normal_data_closes_relay);
  RUN_TEST(test_mon_watchdog_started_once_and_fed_every_loop);
  RUN_TEST(test_mon_response_time_matches_readme);
  RUN_TEST(test_mon_overvoltage_needs_two_frames_then_opens_relay);
  RUN_TEST(test_mon_overvoltage_threshold_boundary);
  RUN_TEST(test_mon_overvoltage_hysteresis_and_50_frame_recovery);
  RUN_TEST(test_mon_voltage_noise_does_not_trip);
  RUN_TEST(test_mon_undervoltage_trip_hysteresis_and_recovery);
  RUN_TEST(test_mon_undervoltage_threshold_boundary);
  RUN_TEST(test_mon_overtemp_trip_hysteresis_and_recovery);
  RUN_TEST(test_mon_temp_at_60c_is_not_a_fault);
  RUN_TEST(test_mon_warning_temp_hysteresis_blinks_led_without_trip);
  RUN_TEST(test_mon_sensor_error_code_raises_fault_and_recovers);
  RUN_TEST(test_mon_rapid_temp_rise_detected_and_clears_with_hysteresis);
  RUN_TEST(test_mon_slow_temp_drift_is_not_rapid_rise);
  RUN_TEST(test_mon_can_timeout_after_100ms_opens_relay_and_hides_stale_display);
  RUN_TEST(test_mon_heartbeat_timeout_after_150ms_opens_relay);
  RUN_TEST(test_mon_frozen_data_counter_detected_as_timeout);
  RUN_TEST(test_mon_extended_id_and_rtr_frames_are_ignored);
  RUN_TEST(test_mon_only_invalid_frames_never_close_relay);
  RUN_TEST(test_mon_status_frame_0x102_sent_periodically_and_on_fault_change);
  RUN_TEST(test_mon_display_refreshes_every_250ms_and_can_recovery_is_polled);
  // Relay
  RUN_TEST(test_relay_follows_allow_flag_and_is_open_after_begin);
  return UNITY_END();
}
