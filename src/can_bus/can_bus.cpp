#include "can_bus.h"
#include "config.h"

namespace CanBus {
  // Ham khoi tao
bool begin() {
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
      static_cast<gpio_num_t>(CAN_TX_PIN),
      static_cast<gpio_num_t>(CAN_RX_PIN),
      TWAI_MODE_NORMAL);  
  g.tx_queue_len = 10;  // Bo nho dem chua 10 goi tin cho gui
  g.rx_queue_len = 10;  // Bo nho dem chua 10 goi tin cho nhan
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL(); // Cho phep nhan thong tin tu tat ca cac Node
  if (twai_driver_install(&g, &t, &f) != ESP_OK) return false;  
  return twai_start() == ESP_OK;
}

// Ham gui goi tin
bool send(uint32_t id, const uint8_t *data, uint8_t length) {
  if (length > 8) return false; // Cho phep gui 8 byte
  pollRecovery(); // Kiem tra loi
  twai_message_t m{};
  m.identifier = id; // ID cua goi tin
  m.extd = 0; // 0 = ID chuan 11-bit
  m.rtr = 0;  // 0 = Data frame
  m.data_length_code = length;  // Do dai du lieu thuc te
  for (uint8_t i = 0; i < length; ++i) {
    m.data[i] = data[i];
  }
  return twai_transmit(&m, pdMS_TO_TICKS(20)) == ESP_OK;  // Tra ve thong bao oke
}

// Ham nhan
bool receive(twai_message_t &m, uint32_t timeout_ms) {
  return twai_receive(&m, pdMS_TO_TICKS(timeout_ms)) == ESP_OK;
}

void pollRecovery() {
  twai_status_info_t status{};
  if (twai_get_status_info(&status) != ESP_OK) return;

  if (status.state == TWAI_STATE_BUS_OFF) {
    twai_initiate_recovery();   // Khoi dong lai qua trinh phuc hoi
  } else if (status.state == TWAI_STATE_STOPPED) {
    twai_start();               // Reset ket noi driver
  }
}
} // namespace CanBus
