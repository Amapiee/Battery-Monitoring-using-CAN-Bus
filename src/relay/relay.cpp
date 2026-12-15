#include "relay.h"
#include "config.h"

namespace {
constexpr uint8_t RELAY_PINS[] = {RELAY_PIN_1, RELAY_PIN_2};
constexpr uint8_t RELAY_OFF_LEVEL = (RELAY_ON_LEVEL == HIGH) ? LOW : HIGH;
bool closed = false;

// Ghi muc ra tat ca chan ro-le (ghi lai moi lan goi de chong nhieu/glitch)
void drive(bool on) {
  for (const uint8_t pin : RELAY_PINS) {
    digitalWrite(pin, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
  }
  closed = on;
}
} // namespace

namespace Relay {
void begin() {
  // Dat muc "nha" truoc khi bat che do OUTPUT de tranh xung dong ro-le luc khoi dong
  for (const uint8_t pin : RELAY_PINS) {
    digitalWrite(pin, RELAY_OFF_LEVEL);
    pinMode(pin, OUTPUT);
  }
  closed = false;
}

void update(bool allowLoad) {
  drive(allowLoad);
}

bool isClosed() {
  return closed;
}
} // namespace Relay
