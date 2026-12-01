#include "diagnostics.h"
#include <cstring>

namespace {
uint32_t mask = 0;
char summaryBuf[96] = "NORMAL";

void appendFault(const char *label, size_t &len) {
  const size_t labelLen = strlen(label);
  if (len + labelLen + 1 >= sizeof(summaryBuf)) return;
  memcpy(summaryBuf + len, label, labelLen);
  len += labelLen;
  summaryBuf[len] = '\0';
}
} // namespace

namespace Diagnostics {
void set(Fault f, bool active) {
  if (f == FAULT_NONE) return;
  const uint32_t bit = 1UL << f;
  if (active) {
    mask |= bit;
  } else {
    mask &= ~bit;
  }
}

uint32_t activeMask() {
  return mask;
}

const char *summary() {
  if (!mask) return "NORMAL";
  size_t len = 0;
  summaryBuf[0] = '\0';
  if (mask & (1UL << FAULT_TEMP_SENSOR)) appendFault("TEMP_ERR ", len);
  if (mask & (1UL << FAULT_CAN_TIMEOUT)) appendFault("CAN_TMO ", len);
  if (mask & (1UL << FAULT_OVERTEMP)) appendFault("OVERTEMP ", len);
  if (mask & (1UL << FAULT_OVERVOLT)) appendFault("OVERVOLT ", len);
  if (mask & (1UL << FAULT_RAPID_TEMP_RISE)) appendFault("TEMP_RISE ", len);
  return summaryBuf;
}
} // namespace Diagnostics
