#include "alert.h"
#include "config.h"

namespace {
constexpr uint32_t WARNING_BLINK_MS = 500U;
} // namespace

namespace Alert {
void begin() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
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
