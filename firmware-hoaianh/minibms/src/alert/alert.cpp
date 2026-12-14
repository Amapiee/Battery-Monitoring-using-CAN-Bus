/**
 * @file    alert.cpp
 */
#include "alert/alert.h"

#include <Arduino.h>

#include "config.h"
#include "protocol/protocol.h"

namespace
{
bool s_relay_closed = false;

uint8_t relay_level(bool closed)
{
    const bool high = (closed == RELAY_ACTIVE_HIGH);
    return high ? HIGH : LOW;
}
} // namespace

void alert_init(void)
{
    /* Ghi mức "nhả" vào thanh ghi ra TRƯỚC khi bật chế độ OUTPUT
     * để rơ-le không bị hút thoáng qua lúc khởi động. */
    digitalWrite(CFG_PIN_RELAY, relay_level(false));
    pinMode(CFG_PIN_RELAY, OUTPUT);
    digitalWrite(CFG_PIN_RELAY, relay_level(false));
    s_relay_closed = false;

    digitalWrite(CFG_PIN_LED, LOW);
    pinMode(CFG_PIN_LED, OUTPUT);
    digitalWrite(CFG_PIN_BUZZER, LOW);
    pinMode(CFG_PIN_BUZZER, OUTPUT);
}

void alert_set_relay(bool closed)
{
    if (closed != s_relay_closed)
    {
        digitalWrite(CFG_PIN_RELAY, relay_level(closed));
        s_relay_closed = closed;
    }
}

bool alert_relay_closed(void)
{
    return s_relay_closed;
}

void alert_update(uint8_t level, uint32_t now_ms)
{
    bool led_on;
    bool buzzer_on;

    switch (level)
    {
        case PROTO_LEVEL_TRIP:
            led_on    = true;
            buzzer_on = true;
            break;
        case PROTO_LEVEL_WARNING:
            led_on    = (((now_ms / CFG_LED_BLINK_HALF_MS) % 2u) == 0u);
            buzzer_on = false;
            break;
        case PROTO_LEVEL_OK:
            led_on    = false;
            buzzer_on = false;
            break;
        default:
            /* mức không hợp lệ: xử lý như TRIP */
            led_on    = true;
            buzzer_on = true;
            break;
    }

    digitalWrite(CFG_PIN_LED, led_on ? HIGH : LOW);
    digitalWrite(CFG_PIN_BUZZER, buzzer_on ? HIGH : LOW);
}
