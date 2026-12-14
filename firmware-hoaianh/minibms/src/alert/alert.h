/**
 * @file    alert.h
 * @brief   LED (GPIO2), còi active qua S8050 (GPIO25), rơ-le NO (GPIO26).
 *
 * Fail-safe: trạng thái mặc định của rơ-le là NHẢ (tải tắt). Firmware phải chủ động
 * giữ rơ-le đóng; mất nguồn, reset, watchdog -> rơ-le nhả.
 */
#ifndef MINIBMS_ALERT_H
#define MINIBMS_ALERT_H

#include <stdbool.h>
#include <stdint.h>

/** Gọi ĐẦU TIÊN trong setup(): đặt rơ-le nhả trước mọi việc khác. */
void alert_init(void);

void alert_set_relay(bool closed);
bool alert_relay_closed(void);

/**
 * TRIP    -> LED sáng liên tục + còi kêu
 * WARNING -> LED nhấp nháy, còi tắt
 * OK      -> LED tắt, còi tắt
 */
void alert_update(uint8_t level, uint32_t now_ms);

#endif /* MINIBMS_ALERT_H */
