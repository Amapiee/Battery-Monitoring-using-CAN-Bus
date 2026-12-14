/**
 * @file    watchdog.cpp
 *
 * API TWDT khác nhau giữa 2 đời Arduino-ESP32:
 *   - core 2.x (ESP-IDF 4.4): esp_task_wdt_init(timeout_giây, panic) – gọi lại được để đổi cấu hình
 *   - core 3.x (ESP-IDF 5.x): esp_task_wdt_reconfigure(&config) với timeout tính bằng ms
 */
#include "watchdog/watchdog.h"

#include <Arduino.h>
#include <esp_arduino_version.h>
#include <esp_task_wdt.h>

namespace
{
bool s_enabled = false;
}

bool wdt_init(uint32_t timeout_ms)
{
    esp_err_t err;

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    esp_task_wdt_config_t cfg = {};
    cfg.timeout_ms     = timeout_ms;
    cfg.idle_core_mask = 0u;      /* chỉ giám sát các task đã đăng ký */
    cfg.trigger_panic  = true;    /* hết hạn -> panic -> reset           */
    err = esp_task_wdt_reconfigure(&cfg);
    if (err == ESP_ERR_INVALID_STATE)
    {
        err = esp_task_wdt_init(&cfg);   /* TWDT chưa được khởi tạo */
    }
#else
    /* IDF 4.4 chỉ nhận đơn vị giây: làm tròn lên, tối thiểu 1 s */
    uint32_t timeout_s = (timeout_ms + 999u) / 1000u;
    if (timeout_s == 0u)
    {
        timeout_s = 1u;
    }
    err = esp_task_wdt_init(timeout_s, true);
#endif

    if (err != ESP_OK)
    {
        return false;
    }

    err = esp_task_wdt_add(nullptr);   /* đăng ký task hiện tại (loopTask) */
    s_enabled = (err == ESP_OK) || (err == ESP_ERR_INVALID_ARG); /* INVALID_ARG: đã đăng ký */
    return s_enabled;
}

void wdt_feed(void)
{
    if (s_enabled)
    {
        (void)esp_task_wdt_reset();
    }
}
