/**
 * @file    monitor_logic.h
 * @brief   Logic node giám sát (C thuần, test được trên PC):
 *          xác nhận lỗi 2 khung, phục hồi 50 khung, timeout CAN, heartbeat,
 *          bộ đếm đứng, cảm biến lỗi, tốc độ tăng nhiệt, cảnh báo sớm.
 *
 * Không gọi millis()/digitalWrite(): thời gian được truyền vào qua now_ms,
 * đầu ra đọc qua mon_get_output(). Nhờ vậy chạy được trong test/host.
 */
#ifndef MINIBMS_MONITOR_LOGIC_H
#define MINIBMS_MONITOR_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MON_ROR_BUF_LEN  (CFG_ROR_WINDOW_SAMPLES + 1u)

typedef struct
{
    /* dữ liệu gần nhất */
    uint16_t voltage_mv;
    int16_t  temp_c01;
    bool     have_meas;
    bool     hb_temp_present;

    /* phát hiện mất / đứng dữ liệu */
    uint32_t last_meas_ms;
    uint32_t last_hb_ms;
    uint8_t  last_counter;
    uint8_t  stuck_cnt;

    /* bộ đếm xác nhận và phục hồi */
    uint8_t  ov_cnt;
    uint8_t  uv_cnt;
    uint8_t  ot_cnt;
    uint16_t ok_cnt;
    bool     need_recovery; /* true: phải có đủ CFG_RECOVER_FRAMES khung an toàn mới cho đóng tải
                               (lúc khởi động và sau mỗi lần lỗi ngưỡng) */

    uint8_t  faults;    /* mặt nạ DIAG_F_* */
    bool     warn;      /* cảnh báo sớm nhiệt độ */

    /* tốc độ tăng nhiệt: bộ đệm vòng các mẫu (thời gian, nhiệt) */
    uint32_t ror_time[MON_ROR_BUF_LEN];
    int16_t  ror_temp[MON_ROR_BUF_LEN];
    uint8_t  ror_head;
    uint8_t  ror_count;
    int32_t  ror_rate_c01ps;
    bool     ror_rate_valid;

    /* thống kê */
    uint32_t rx_meas;
    uint32_t rx_hb;
    uint32_t lost_frames;
    uint32_t bad_frames;
} mon_state_t;

typedef struct
{
    uint8_t level;            /* PROTO_LEVEL_*                              */
    uint8_t faults;           /* DIAG_F_*                                   */
    bool    relay_closed;     /* true = cho phép tải                        */
    bool    warn;             /* cảnh báo sớm nhiệt                         */
    bool    waiting_recovery; /* không lỗi nhưng chưa đủ 50 khung an toàn   */
} mon_output_t;

void mon_init(mon_state_t *st, uint32_t now_ms);
void mon_on_meas(mon_state_t *st, const proto_meas_t *meas, uint32_t now_ms);
void mon_on_heartbeat(mon_state_t *st, const proto_heartbeat_t *hb, uint32_t now_ms);
void mon_on_bad_frame(mon_state_t *st);
void mon_tick(mon_state_t *st, uint32_t now_ms);
void mon_get_output(const mon_state_t *st, mon_output_t *out);

#ifdef __cplusplus
}
#endif

#endif /* MINIBMS_MONITOR_LOGIC_H */
