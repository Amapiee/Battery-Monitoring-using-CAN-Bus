// Unit test tren may tinh (pio test -e native). Moi module phan cung duoc thay bang mock.
#include <unity.h>
#include "../mocks/mock_modules.h"
#include "test_protocol.h"
#include "test_diagnostics.h"
#include "test_monitoring.h"

// Chay truoc moi test: dua moi thu ve trang thai "vua cap nguon"
void setUp(void) {
  g_mockMillis = 1000; // khac 0 de tranh gia tri sentinel
  g_rxQueue.clear();
  g_canBeginOk = true;
  g_recoveryPolls = 0;
  g_watchdogBegins = 0;
  g_watchdogFeeds = 0;
  g_displayUpdates = 0;
  g_lastDisplayTimeout = false;
  memset(g_pinLevel, HIGH, sizeof(g_pinLevel)); // chung minh begin() tu dua ro-le/LED/coi ve muc an toan
  Monitoring::begin();
}

void tearDown(void) {}

int main(int, char **) {
  UNITY_BEGIN();
  // Protocol
  RUN_TEST(test_protocol_u16_little_endian_layout);
  RUN_TEST(test_protocol_u16_round_trip);
  RUN_TEST(test_protocol_i16_round_trip_including_negative);
  RUN_TEST(test_protocol_spec_constants);
  // Diagnostics (debounce 2 khung / phuc hoi 100 khung)
  RUN_TEST(test_diag_initially_normal);
  RUN_TEST(test_diag_set_is_immediate);
  RUN_TEST(test_diag_one_faulty_frame_is_ignored);
  RUN_TEST(test_diag_two_consecutive_faulty_frames_raise_fault);
  RUN_TEST(test_diag_noise_between_frames_never_raises_fault);
  RUN_TEST(test_diag_fault_clears_only_after_100_safe_frames);
  RUN_TEST(test_diag_faulty_frame_during_recovery_restarts_count);
  RUN_TEST(test_diag_faults_are_independent);
  RUN_TEST(test_diag_summary_lists_faults_without_trailing_space);
  RUN_TEST(test_diag_invalid_fault_ids_are_ignored);
  // Monitor node: kich ban CAN
  RUN_TEST(test_mon_boot_forces_relay_open_even_if_pins_were_high);
  RUN_TEST(test_mon_no_data_at_boot_keeps_relay_open);
  RUN_TEST(test_mon_boot_closes_relay_only_after_100_safe_frames);
  RUN_TEST(test_mon_watchdog_started_once_and_fed_every_loop);
  RUN_TEST(test_mon_response_time_matches_readme);
  RUN_TEST(test_mon_overvoltage_needs_two_frames_then_opens_relay);
  RUN_TEST(test_mon_overvoltage_threshold_boundary);
  RUN_TEST(test_mon_overvoltage_recovers_after_100_safe_frames_and_relay_recloses);
  RUN_TEST(test_mon_voltage_noise_does_not_trip);
  RUN_TEST(test_mon_undervoltage_below_3v_opens_relay);
  RUN_TEST(test_mon_undervoltage_threshold_boundary);
  RUN_TEST(test_mon_overtemp_at_45c_opens_relay);
  RUN_TEST(test_mon_temp_below_45c_is_not_a_fault);
  RUN_TEST(test_mon_warning_temp_blinks_led_without_buzzer_or_relay_trip);
  RUN_TEST(test_mon_sensor_error_code_raises_fault_and_recovers);
  RUN_TEST(test_mon_rapid_temp_rise_detected);
  RUN_TEST(test_mon_slow_temp_drift_is_not_rapid_rise);
  RUN_TEST(test_mon_can_timeout_after_300ms_opens_relay_immediately);
  RUN_TEST(test_mon_can_recovery_needs_100_safe_frames_before_relay_recloses);
  RUN_TEST(test_mon_losing_only_temperature_frames_counts_as_can_timeout);
  RUN_TEST(test_mon_can_loss_flapping_keeps_relay_open);
  RUN_TEST(test_mon_extended_id_and_rtr_frames_are_ignored);
  RUN_TEST(test_mon_only_invalid_frames_never_close_relay);
  RUN_TEST(test_mon_display_refreshes_every_250ms_and_can_recovery_is_polled);
  // Relay
  RUN_TEST(test_relay_follows_allow_flag_and_is_open_after_begin);
  return UNITY_END();
}
