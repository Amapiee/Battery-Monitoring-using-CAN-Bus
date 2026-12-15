// Nhom test: debounce / phuc hoi loi (Diagnostics)
#pragma once
#include <unity.h>
#include "config.h"
#include "diagnostics.h"

static bool faultActive(Fault f) { return (Diagnostics::activeMask() & (1UL << f)) != 0U; }

static void feedFrames(Fault f, bool condition, uint16_t count) {
  for (uint16_t i = 0; i < count; ++i) Diagnostics::report(f, condition);
}

static void test_diag_initially_normal() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  TEST_ASSERT_EQUAL_UINT32(0, Diagnostics::activeMask());
  TEST_ASSERT_EQUAL_STRING("NORMAL", Diagnostics::summary());
}

static void test_diag_set_is_immediate() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  Diagnostics::set(FAULT_CAN_TIMEOUT, true);
  TEST_ASSERT_TRUE(faultActive(FAULT_CAN_TIMEOUT));
  Diagnostics::set(FAULT_CAN_TIMEOUT, false);
  TEST_ASSERT_FALSE(faultActive(FAULT_CAN_TIMEOUT));
}

static void test_diag_one_faulty_frame_is_ignored() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  Diagnostics::report(FAULT_OVERVOLT, true);
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERVOLT));
}

static void test_diag_two_consecutive_faulty_frames_raise_fault() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  TEST_ASSERT_EQUAL_UINT16(2, FAULT_SET_FRAMES); // README: 2 khung lien tiep
  feedFrames(FAULT_OVERVOLT, true, FAULT_SET_FRAMES - 1);
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERVOLT));
  Diagnostics::report(FAULT_OVERVOLT, true);
  TEST_ASSERT_TRUE(faultActive(FAULT_OVERVOLT));
}

static void test_diag_noise_between_frames_never_raises_fault() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  for (int i = 0; i < 50; ++i) {
    Diagnostics::report(FAULT_OVERTEMP, true);
    Diagnostics::report(FAULT_OVERTEMP, false); // cat chuoi "lien tiep"
  }
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERTEMP));
}

static void test_diag_fault_clears_only_after_100_safe_frames() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  TEST_ASSERT_EQUAL_UINT16(100, FAULT_CLEAR_FRAMES); // README: 100 khung an toan
  feedFrames(FAULT_OVERVOLT, true, FAULT_SET_FRAMES);
  TEST_ASSERT_TRUE(faultActive(FAULT_OVERVOLT));
  feedFrames(FAULT_OVERVOLT, false, FAULT_CLEAR_FRAMES - 1);
  TEST_ASSERT_TRUE(faultActive(FAULT_OVERVOLT)); // 99 khung: van con loi
  Diagnostics::report(FAULT_OVERVOLT, false);
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERVOLT)); // khung thu 100: xoa loi
}

static void test_diag_faulty_frame_during_recovery_restarts_count() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  feedFrames(FAULT_OVERVOLT, true, FAULT_SET_FRAMES);
  feedFrames(FAULT_OVERVOLT, false, 99);
  Diagnostics::report(FAULT_OVERVOLT, true); // 1 khung loi chen vao -> dem lai tu dau
  feedFrames(FAULT_OVERVOLT, false, 99);
  TEST_ASSERT_TRUE(faultActive(FAULT_OVERVOLT));
  Diagnostics::report(FAULT_OVERVOLT, false);
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERVOLT));
}

static void test_diag_faults_are_independent() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  feedFrames(FAULT_OVERVOLT, true, FAULT_SET_FRAMES);
  feedFrames(FAULT_UNDERVOLT, true, FAULT_SET_FRAMES);
  feedFrames(FAULT_OVERVOLT, false, FAULT_CLEAR_FRAMES);
  TEST_ASSERT_FALSE(faultActive(FAULT_OVERVOLT));
  TEST_ASSERT_TRUE(faultActive(FAULT_UNDERVOLT));
}

static void test_diag_summary_lists_faults_without_trailing_space() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  Diagnostics::set(FAULT_OVERVOLT, true);
  TEST_ASSERT_EQUAL_STRING("OVERVOLT", Diagnostics::summary());
  Diagnostics::set(FAULT_UNDERVOLT, true);
  TEST_ASSERT_EQUAL_STRING("OVERVOLT UNDERVOLT", Diagnostics::summary());
}

static void test_diag_invalid_fault_ids_are_ignored() {
  Diagnostics::reset(); // Bat dau tu trang thai trong (setUp da chay Monitoring::begin)
  Diagnostics::set(FAULT_NONE, true);
  Diagnostics::report(FAULT_NONE, true);
  Diagnostics::set(static_cast<Fault>(40), true);
  Diagnostics::report(static_cast<Fault>(40), true);
  Diagnostics::report(static_cast<Fault>(40), true);
  TEST_ASSERT_EQUAL_UINT32(0, Diagnostics::activeMask());
}
