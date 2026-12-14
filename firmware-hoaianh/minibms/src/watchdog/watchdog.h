/**
 * @file    watchdog.h
 * @brief   Task watchdog cho loopTask của Arduino: loop() treo quá thời hạn -> reset ESP32.
 */
#ifndef MINIBMS_WATCHDOG_H
#define MINIBMS_WATCHDOG_H

#include <stdbool.h>
#include <stdint.h>

/** Cấu hình TWDT với thời hạn timeout_ms và đăng ký task đang gọi (loopTask). */
bool wdt_init(uint32_t timeout_ms);

/** "Cho chó ăn": gọi mỗi vòng loop(). */
void wdt_feed(void);

#endif /* MINIBMS_WATCHDOG_H */
