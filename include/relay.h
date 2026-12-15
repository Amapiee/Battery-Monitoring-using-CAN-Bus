#pragma once
#include <Arduino.h>

namespace Relay {
/** Drive every relay output to the de-energised level (relay open, load disconnected). Call first at boot. */
void begin();

/** Fail-safe drive: relay is energised (closed) only while allowLoad is true; false opens it immediately. */
void update(bool allowLoad);

/** True if the relay is currently commanded closed. */
bool isClosed();
} // namespace Relay
