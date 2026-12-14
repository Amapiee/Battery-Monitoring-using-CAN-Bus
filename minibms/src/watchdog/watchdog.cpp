#include "watchdog.h"
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"

namespace Watchdog {
void begin() {
#if defined(ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION_MAJOR >= 5)
  // Arduino-ESP32 3.x (ESP-IDF 5)
  const esp_task_wdt_config_t cfg = {WATCHDOG_TIMEOUT_S * 1000U, 0U, true};
  (void)esp_task_wdt_reconfigure(&cfg);
#else
  // Arduino-ESP32 2.x (ESP-IDF 4.4)
  (void)esp_task_wdt_init(WATCHDOG_TIMEOUT_S, true);
#endif
  (void)esp_task_wdt_add(nullptr); // theo doi task dang chay loop()
}

void feed() {
  (void)esp_task_wdt_reset();
}
} // namespace Watchdog
