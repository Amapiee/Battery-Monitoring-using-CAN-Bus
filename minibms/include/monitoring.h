#pragma once

namespace Monitoring {
/** Initialize monitor node peripherals (Alert, Display, CanBus). */
void begin();

/** Non-blocking monitor loop: drain CAN frames, evaluate faults, update outputs. */
void update();
} // namespace Monitoring
