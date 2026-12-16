#include "diagnostics.h"
#include <cstring>

namespace {
uint32_t mask = 0U;
char summaryBuf[96] = "NORMAL";

// MISRA 10.1: khong dich bit truc tiep tren kieu enum -> doi sang uint32_t truoc
uint32_t faultBit(Fault f) {
  return static_cast<uint32_t>(1U) << static_cast<uint32_t>(f);
}

void appendFault(const char *label, size_t &len) {
  const size_t labelLen = strlen(label);
  if ((len + labelLen + 1U) < sizeof(summaryBuf)) {
    // MISRA 18.4: dung &buf[i] thay vi cong con tro (buf + i)
    (void)memcpy(&summaryBuf[len], label, labelLen); // MISRA 17.7: bo qua gia tri tra ve thi ep (void)
    len += labelLen;
    summaryBuf[len] = '\0';
  }
}
} // namespace

namespace Diagnostics {
void reset() {
  mask = 0U;
  (void)memcpy(&summaryBuf[0], "NORMAL", 7U); // MISRA 17.7: bo qua gia tri tra ve thi ep (void)
}

void set(Fault f, bool active) {
  if ((f != FAULT_NONE) && (f <= FAULT_UNDERVOLT)) {  // MISRA 14.4: dieu kien phai co kieu bool
    const uint32_t bit = faultBit(f);
    if (active) {
      mask |= bit;
    } else {
      mask &= ~bit;
    }
  }
}

uint32_t activeMask() {
  return mask;
}

bool isActive(Fault f) {
  return (f != FAULT_NONE) && (f <= FAULT_UNDERVOLT) && ((mask & faultBit(f)) != 0U);
}

const char *summary() {
  const char *result = "NORMAL"; // MISRA 15.5 (advisory): mot diem return duy nhat
  if (mask != 0U) {               // MISRA 14.4: dieu kien phai co kieu bool
    size_t len = 0U;
    summaryBuf[0] = '\0';
    if (isActive(FAULT_TEMP_SENSOR)) {
      appendFault("TEMP_ERR ", len);
    }
    if (isActive(FAULT_CAN_TIMEOUT)) {
      appendFault("CAN_TMO ", len);
    }
    if (isActive(FAULT_OVERTEMP)) {
      appendFault("OVERTEMP ", len);
    }
    if (isActive(FAULT_OVERVOLT)) {
      appendFault("OVERVOLT ", len);
    }
    if (isActive(FAULT_UNDERVOLT)) {
      appendFault("UNDERVOLT ", len);
    }
    if (isActive(FAULT_RAPID_TEMP_RISE)) {
      appendFault("TEMP_RISE ", len);
    }
    if ((len > 0U) && (summaryBuf[len - 1U] == ' ')) {
      summaryBuf[len - 1U] = '\0';
    }
    result = summaryBuf;
  }
  return result;
}
} // namespace Diagnostics
