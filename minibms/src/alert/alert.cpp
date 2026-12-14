#include "alert.h"
#include "config.h"

namespace {
constexpr uint32_t WARNING_BLINK_MS = 500U;

uint8_t relayLevel(bool closed) {
  const bool high = (closed == RELAY_ACTIVE_HIGH);
  return high ? HIGH : LOW;
}
} // namespace

namespace Alert {
void begin() {
  // Dat muc nha ro-le TRUOC khi bat output de khong dong tai trong luc khoi dong
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

void setRelay(bool closed) {
  digitalWrite(RELAY_PIN, relayLevel(closed));
}

void update(AlertLevel level) {
  if (level == AlertLevel::CRITICAL) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } else if (level == AlertLevel::WARNING) {
    const bool ledOn = ((millis() / WARNING_BLINK_MS) % 2U) == 0U;
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
}
} // namespace Alert
