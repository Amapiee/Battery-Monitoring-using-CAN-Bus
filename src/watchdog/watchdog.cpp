#include "watchdog.h"
#include "config.h"
#include <esp_task_wdt.h>

namespace Watchdog {
void begin() {
  // panic = true: khi qua han se reset ESP32 (ro-le tu nha do co pull-down phan cung)
  if (esp_task_wdt_init(WATCHDOG_TIMEOUT_S, true) != ESP_OK) {
    Serial.println("WARNING: watchdog init failed");
  }
  if (esp_task_wdt_add(nullptr) != ESP_OK) { // dang ky task hien tai (loopTask)
    Serial.println("WARNING: watchdog add task failed");
  }
}

void feed() {
  esp_task_wdt_reset();
}
} // namespace Watchdog
