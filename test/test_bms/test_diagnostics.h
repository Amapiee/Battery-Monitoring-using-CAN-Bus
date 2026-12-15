// Nhom test: co loi va chuoi tom tat (Diagnostics)
#pragma once
#include <unity.h>
#include "diagnostics.h"

static void test_diag_initially_normal() {
  Diagnostics::reset();
  TEST_ASSERT_EQUAL_UINT32(0U, Diagnostics::activeMask());
  TEST_ASSERT_EQUAL_STRING("NORMAL", Diagnostics::summary());
}

static void test_diag_set_and_is_active() {
  Diagnostics::reset();
  Diagnostics::set(FAULT_CAN_TIMEOUT, true);
  TEST_ASSERT_TRUE(Diagnostics::isActive(FAULT_CAN_TIMEOUT));
  TEST_ASSERT_FALSE(Diagnostics::isActive(FAULT_OVERVOLT));
  Diagnostics::set(FAULT_CAN_TIMEOUT, false);
  TEST_ASSERT_FALSE(Diagnostics::isActive(FAULT_CAN_TIMEOUT));
}

static void test_diag_summary_lists_faults_without_trailing_space() {
  Diagnostics::reset();
  Diagnostics::set(FAULT_OVERVOLT, true);
  TEST_ASSERT_EQUAL_STRING("OVERVOLT", Diagnostics::summary());
  Diagnostics::set(FAULT_UNDERVOLT, true);
  TEST_ASSERT_EQUAL_STRING("OVERVOLT UNDERVOLT", Diagnostics::summary());
}

static void test_diag_invalid_fault_ids_are_ignored() {
  Diagnostics::reset();
  Diagnostics::set(FAULT_NONE, true);
  Diagnostics::set(static_cast<Fault>(40), true);
  TEST_ASSERT_FALSE(Diagnostics::isActive(FAULT_NONE));
  TEST_ASSERT_FALSE(Diagnostics::isActive(static_cast<Fault>(40)));
  TEST_ASSERT_EQUAL_UINT32(0U, Diagnostics::activeMask());
}
