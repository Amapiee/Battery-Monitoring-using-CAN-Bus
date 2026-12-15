/**
 * @file    diag.h
 * @brief   Cờ lỗi (mặt nạ 8 bit, gửi trong byte [1] của khung 0x102) và hàm in tên lỗi.
 */
#ifndef MINIBMS_DIAG_H
#define MINIBMS_DIAG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DIAG_F_OV        0x01u  /* quá áp                                  */
#define DIAG_F_UV        0x02u  /* thấp áp                                 */
#define DIAG_F_OT        0x04u  /* quá nhiệt                               */
#define DIAG_F_ROR       0x08u  /* nhiệt tăng nhanh                        */
#define DIAG_F_SENSOR    0x10u  /* cảm biến nhiệt lỗi (0x7FFF / không có)  */
#define DIAG_F_CAN_DATA  0x20u  /* mất khung 0x101 > 100 ms                */
#define DIAG_F_CAN_HB    0x40u  /* mất heartbeat 0x103 > 150 ms            */
#define DIAG_F_STALE     0x80u  /* bộ đếm 0x101 không đổi                  */

/* Lỗi ngưỡng: chốt lại, chỉ xóa sau CFG_RECOVER_FRAMES khung an toàn */
#define DIAG_F_THRESHOLD_MASK  (DIAG_F_OV | DIAG_F_UV | DIAG_F_OT)

/**
 * Ghi tên các lỗi vào buf, ngăn cách bằng dấu phẩy, ví dụ "OV,CAN_HB".
 * mask == 0 -> "-". Luôn kết thúc bằng '\0' nếu len > 0.
 * @return số ký tự đã ghi (không tính '\0').
 */
size_t diag_faults_to_str(uint8_t mask, char buf[], size_t len);

/** Tên mức: "OK", "WARN", "TRIP" hoặc "?". */
const char *diag_level_str(uint8_t level);

#ifdef __cplusplus
}
#endif

#endif /* MINIBMS_DIAG_H */
