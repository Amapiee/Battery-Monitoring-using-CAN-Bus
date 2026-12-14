// Test logic node giam sat tren may tinh (khong can ESP32).
// Chay: bash test/host/run_tests.sh
#include <Arduino.h>
#include <Wire.h>
#include "driver/twai.h"
#include "config.h"
#include "diagnostics.h"
#include "monitoring.h"
#include "protocol.h"
#include <cstdio>
#include <deque>
#include <vector>

uint32_t g_millis = 0U;
uint8_t g_pin_level[64] = {0U};
SerialT Serial;
TwoWire Wire;
uint32_t analogReadMilliVolts(uint8_t) { return 0U; }

static std::deque<twai_message_t> rxQueue;
static std::vector<twai_message_t> txLog;
esp_err_t twai_driver_install(const twai_general_config_t *, const twai_timing_config_t *, const twai_filter_config_t *) { return 0; }
esp_err_t twai_start() { return 0; }
esp_err_t twai_initiate_recovery() { return 0; }
esp_err_t twai_transmit(const twai_message_t *m, uint32_t) { txLog.push_back(*m); return 0; }
esp_err_t twai_receive(twai_message_t *m, uint32_t) {
  if (rxQueue.empty()) { return 1; }
  *m = rxQueue.front();
  rxQueue.pop_front();
  return 0;
}
esp_err_t twai_get_status_info(twai_status_info_t *s) { s->state = TWAI_STATE_RUNNING; return 0; }

static int failures = 0;
static int passed = 0;
static void check(bool cond, const char *name) {
  if (cond) { ++passed; std::printf("  PASS  %s\n", name); }
  else { ++failures; std::printf("  FAIL  %s\n", name); }
}

static uint8_t dataCounter = 0U;
static uint8_t hbCounter = 0U;
static void pushData(float volt, float tempC, bool tempOk = true, bool freezeCounter = false) {
  twai_message_t m{};
  m.identifier = Protocol::ID_DATA;
  m.data_length_code = Protocol::DLC_DATA;
  Protocol::encodeU16(static_cast<uint16_t>(volt * 1000.0f + 0.5f), &m.data[0]);
  const int16_t centi = tempOk ? static_cast<int16_t>(tempC * 100.0f) : Protocol::TEMP_INVALID;
  Protocol::encodeI16(centi, &m.data[2]);
  m.data[4] = dataCounter;
  if (!freezeCounter) { dataCounter = static_cast<uint8_t>(dataCounter + 1U); }
  rxQueue.push_back(m);
}
static void pushHeartbeat() {
  twai_message_t m{};
  m.identifier = Protocol::ID_HEARTBEAT;
  m.data_length_code = Protocol::DLC_HEARTBEAT;
  m.data[0] = hbCounter++;
  m.data[1] = 1U;
  rxQueue.push_back(m);
}
// Chay n khung du lieu, moi khung 20 ms, heartbeat moi 50 ms (gan dung: moi khung thu 2-3)
static void frames(int n, float v, float t, bool tempOk = true) {
  for (int i = 0; i < n; ++i) {
    g_millis += DATA_PERIOD_MS;
    pushData(v, t, tempOk);
    if ((g_millis % HEARTBEAT_PERIOD_MS) < DATA_PERIOD_MS) { pushHeartbeat(); }
    Monitoring::update();
  }
}
static void idle(uint32_t ms) {
  for (uint32_t t = 0U; t < ms; t += 10U) { g_millis += 10U; Monitoring::update(); }
}
static bool relayClosed() { return g_pin_level[RELAY_PIN] == (RELAY_ACTIVE_HIGH ? HIGH : LOW); }
static bool on(Fault f) { return Diagnostics::isActive(f); }

int main() {
  std::printf("Test logic node giam sat\n");
  g_millis = 5U;
  Monitoring::begin();
  check(!relayClosed(), "khoi dong: ro-le nha (fail-safe)");

  idle(1500U);
  check(!on(FAULT_CAN_TIMEOUT), "1,5 s dau chua co khung: chua bao mat CAN");
  idle(600U);
  check(on(FAULT_CAN_TIMEOUT) && !relayClosed(), "sau 2 s khong co khung: bao mat CAN, ro-le nha");

  frames(10, 3.70f, 25.0f);
  check(Diagnostics::activeMask() == 0U && relayClosed(), "3,70 V / 25 C: binh thuong, ro-le dong");

  frames(1, 4.30f, 25.0f);
  check(!on(FAULT_OVERVOLT) && relayClosed(), "4,30 V mot khung: chua ngat (can 2 khung)");
  frames(1, 4.30f, 25.0f);
  check(on(FAULT_OVERVOLT) && !relayClosed(), "4,30 V hai khung lien tiep: qua ap, ngat tai");

  frames(49, 3.70f, 25.0f);
  check(on(FAULT_OVERVOLT), "49 khung an toan: van giu ngat");
  frames(1, 3.70f, 25.0f);
  check(!on(FAULT_OVERVOLT) && relayClosed(), "khung an toan thu 50: dong lai");

  frames(2, 4.30f, 25.0f);
  frames(100, 4.20f, 25.0f);
  check(on(FAULT_OVERVOLT), "4,20 V (giua 4,15 va 4,25): khong dong lai (hysteresis)");
  frames(50, 3.70f, 25.0f);
  check(!on(FAULT_OVERVOLT), "ve 3,70 V du 50 khung: dong lai");

  frames(2, 2.70f, 25.0f);
  check(on(FAULT_UNDERVOLT) && !relayClosed(), "2,70 V hai khung: thap ap, ngat tai");
  frames(50, 3.70f, 25.0f);
  check(!on(FAULT_UNDERVOLT), "thap ap phuc hoi sau 50 khung");

  frames(2, 3.70f, 61.0f);
  check(on(FAULT_OVERTEMP) && !relayClosed(), "61 C hai khung: qua nhiet, ngat tai");
  frames(100, 3.70f, 57.0f);
  check(on(FAULT_OVERTEMP), "57 C (giua 55 va 60): giu ngat");
  frames(150, 3.70f, 25.0f); // cho ca toc do tang/giam nhiet on dinh
  check(Diagnostics::activeMask() == 0U, "ve 25 C: het loi");

  // Mat CAN trong luc dang chay
  frames(5, 3.70f, 25.0f);
  idle(90U);
  check(!on(FAULT_CAN_TIMEOUT), "ngung gui 90 ms: chua timeout");
  idle(30U);
  check(on(FAULT_CAN_TIMEOUT) && !relayClosed(), "ngung gui > 100 ms: mat CAN, nha ro-le");

  // Node do treo: lap lai cung bo dem
  frames(60, 3.70f, 25.0f);
  for (int i = 0; i < 10; ++i) { g_millis += 20U; pushData(3.70f, 25.0f, true, true); pushHeartbeat(); Monitoring::update(); }
  check(on(FAULT_CAN_TIMEOUT), "khung lap bo dem (node do treo): coi nhu mat du lieu");

  frames(60, 3.70f, 25.0f);
  frames(1, 3.70f, 25.0f, false);
  check(on(FAULT_TEMP_SENSOR) && !relayClosed(), "nhan 0x7FFF: loi cam bien nhiet, nha ro-le");
  frames(60, 3.70f, 25.0f);

  // Mat heartbeat nhung van co du lieu
  for (int i = 0; i < 10; ++i) { g_millis += 20U; pushData(3.70f, 25.0f); Monitoring::update(); }
  check(on(FAULT_CAN_TIMEOUT), "mat heartbeat > 150 ms: bao mat CAN");
  frames(60, 3.70f, 25.0f);

  txLog.clear();
  idle(60U);
  bool statusSent = false;
  for (const twai_message_t &m : txLog) { if (m.identifier == Protocol::ID_STATUS) { statusSent = true; } }
  check(statusSent, "node giam sat gui khung trang thai 0x102");

  uint8_t b[2];
  Protocol::encodeI16(-1234, b);
  check(Protocol::decodeI16(b) == -1234, "ma hoa/giai ma int16 am");
  Protocol::encodeU16(0xABCDU, b);
  check((b[0] == 0xCDU) && (b[1] == 0xABU), "little-endian: byte thap truoc");

  std::printf("\n%d dat, %d loi\n", passed, failures);
  return (failures == 0) ? 0 : 1;
}
