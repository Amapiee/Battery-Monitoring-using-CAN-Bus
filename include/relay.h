#pragma once
#include <Arduino.h>

namespace Relay {
/** Dua tat ca ngo ra ro-le ve muc nha (ro-le mo, ngat tai). Goi dau tien khi khoi dong. */
void begin();

/** Dieu khien an toan (fail-safe): ro-le chi dong khi allowLoad la true; false se nha ngay lap tuc. */
void update(bool allowLoad);

/** Tra ve true neu ro-le dang duoc lenh dong. */
bool isClosed();
} // namespace Relay
