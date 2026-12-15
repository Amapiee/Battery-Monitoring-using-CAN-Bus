#include "diagnostics.h"
#include "config.h"
#include <cstring>

namespace {
constexpr uint8_t FAULT_COUNT = 7; // so luong gia tri trong enum Fault (ke ca FAULT_NONE)
static_assert(FAULT_UNDERVOLT < FAULT_COUNT, "FAULT_COUNT must cover every Fault value");

uint32_t mask = 0;  // Bien mat na 32 bit chua cac loi
uint16_t pending[FAULT_COUNT] = {0}; // So khung lien tiep "trai nguoc" trang thai hien tai cua tung loi
char summaryBuf[96] = "NORMAL"; // Bo dem cho chuoi tom tat cac loi

// Ham phu de them nhan loi vao chuoi tom tat
void appendFault(const char *label, size_t &len) {
  const size_t labelLen = strlen(label);
  if (len + labelLen + 1 >= sizeof(summaryBuf)) return;
  memcpy(summaryBuf + len, label, labelLen);
  len += labelLen;
  summaryBuf[len] = '\0';
}
} // namespace

namespace Diagnostics {
void reset() {
  mask = 0;
  memset(pending, 0, sizeof(pending));
  strcpy(summaryBuf, "NORMAL");
}

void set(Fault f, bool active) {
  if (f == FAULT_NONE || f >= FAULT_COUNT) return;
  const uint32_t bit = 1UL << f;
  if (active) {
    mask |= bit;  // Bat bit
  } else {
    mask &= ~bit; // Tat bit
  }
  pending[f] = 0;
}

void report(Fault f, bool condition) {
  if (f == FAULT_NONE || f >= FAULT_COUNT) return;
  const bool active = (mask & (1UL << f)) != 0U;
  if (condition == active) {
    pending[f] = 0; // Khung nay khop trang thai hien tai -> chuoi "lien tiep" bi cat
    return;
  }
  // Khung trai nguoc trang thai hien tai: dem, du so khung moi doi trang thai
  const uint16_t needed = condition ? FAULT_SET_FRAMES : FAULT_CLEAR_FRAMES;
  ++pending[f];
  if (pending[f] >= needed) {
    set(f, condition); // set() cung reset bo dem
  }
}

uint32_t activeMask() {
  return mask;  // Tra ve mask bao loi
}

const char *summary() {
  if (!mask) return "NORMAL";
  size_t len = 0;
  summaryBuf[0] = '\0';
  if (mask & (1UL << FAULT_TEMP_SENSOR)) appendFault("TEMP_ERR ", len);
  if (mask & (1UL << FAULT_CAN_TIMEOUT)) appendFault("CAN_TMO ", len);
  if (mask & (1UL << FAULT_OVERTEMP)) appendFault("OVERTEMP ", len);
  if (mask & (1UL << FAULT_OVERVOLT)) appendFault("OVERVOLT ", len);
  if (mask & (1UL << FAULT_UNDERVOLT)) appendFault("UNDERVOLT ", len);
  if (mask & (1UL << FAULT_RAPID_TEMP_RISE)) appendFault("TEMP_RISE ", len);
  if (len > 0 && summaryBuf[len - 1] == ' ') summaryBuf[len - 1] = '\0'; // bo khoang trang cuoi
  return summaryBuf;
}
} // namespace Diagnostics
