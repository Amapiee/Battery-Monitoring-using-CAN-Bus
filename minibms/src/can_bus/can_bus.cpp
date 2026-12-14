#include "can_bus.h"
#include "config.h"

namespace {
constexpr uint8_t CAN_MAX_DLC = 8U;
constexpr uint32_t CAN_TX_TIMEOUT_MS = 20U;
constexpr uint32_t CAN_QUEUE_LEN = 10U;
} // namespace

namespace CanBus {
bool begin() {
  bool ok = false;
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
  g.tx_queue_len = CAN_QUEUE_LEN;
  g.rx_queue_len = CAN_QUEUE_LEN;
  const twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  const twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) == ESP_OK) {
    ok = (twai_start() == ESP_OK);
  }
  return ok; // MISRA 15.5 (advisory): mot diem return
}

bool send(uint32_t id, const uint8_t *data, uint8_t length) {
  bool ok = false;
  // Kiem tra tham so truoc khi dung (MISRA Dir 4.11): con tro khong NULL, DLC <= 8
  if ((data != nullptr) && (length <= CAN_MAX_DLC)) {
    pollRecovery();
    twai_message_t m{};
    m.identifier = id;
    m.extd = 0U;
    m.rtr = 0U;
    m.data_length_code = length;
    for (uint8_t i = 0U; i < length; ++i) {
      m.data[i] = data[i];
    }
    ok = (twai_transmit(&m, pdMS_TO_TICKS(CAN_TX_TIMEOUT_MS)) == ESP_OK);
  }
  return ok;
}

bool receive(twai_message_t &m, uint32_t timeout_ms) {
  return twai_receive(&m, pdMS_TO_TICKS(timeout_ms)) == ESP_OK;
}

void pollRecovery() {
  twai_status_info_t status{};
  if (twai_get_status_info(&status) == ESP_OK) {
    if (status.state == TWAI_STATE_BUS_OFF) {
      (void)twai_initiate_recovery(); // MISRA 17.7: bo qua gia tri tra ve phai ghi ro (void)
    } else if (status.state == TWAI_STATE_STOPPED) {
      (void)twai_start();
    } else {
      // RUNNING hoac RECOVERING: khong can lam gi (MISRA 15.7: else if phai co else cuoi)
    }
  }
}
} // namespace CanBus
