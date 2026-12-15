#include "watchdog.h"
#include "config.h"
#include <esp_task_wdt.h>

namespace Watchdog {
void begin() {
  esp_err_t initErr = ESP_OK;
#if defined(ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION_MAJOR >= 5)
  // Arduino-ESP32 3.x (ESP-IDF 5)
  const esp_task_wdt_config_t cfg = {WATCHDOG_TIMEOUT_S * 1000U, 0U, true};
  initErr = esp_task_wdt_reconfigure(&cfg);
#else
  // Arduino-ESP32 2.x (ESP-IDF 4.4)
  initErr = esp_task_wdt_init(WATCHDOG_TIMEOUT_S, true);
#endif
  if (initErr != ESP_OK) {
    (void)Serial.println("WARNING: watchdog init failed");
  }
  if (esp_task_wdt_add(nullptr) != ESP_OK) { // theo doi task dang chay loop()
    (void)Serial.println("WARNING: watchdog add task failed");
  }
}

void feed() {
  (void)esp_task_wdt_reset();
}
} // namespace Watchdog
