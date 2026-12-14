/**
 * @file    monitor_logic.c
 * @brief   Máy trạng thái bảo vệ của node giám sát.
 *
 * Quy tắc:
 *  - Lỗi ngưỡng (OV/UV/OT) cần CFG_TRIP_CONFIRM_FRAMES khung liên tiếp, sau đó CHỐT.
 *    Chỉ xóa khi có CFG_RECOVER_FRAMES khung liên tiếp nằm trong vùng phục hồi
 *    (3,00 V < U < 4,15 V và T < 55 °C, nhiệt hợp lệ).
 *  - Lỗi truyền thông (CAN_DATA, CAN_HB, STALE) tự xóa khi có khung mới hợp lệ.
 *  - SENSOR xóa khi nhận nhiệt hợp lệ. ROR có trễ 0,5 / 0,3 °C/s.
 *  - Rơ-le đóng khi không còn lỗi nào VÀ không ở trạng thái "chờ phục hồi".
 *    Trạng thái chờ phục hồi bật lúc khởi động và mỗi khi có lỗi ngưỡng, chỉ tắt khi
 *    có >= 50 khung an toàn liên tiếp. Vùng phục hồi (4,15 V / 55 °C) KHÔNG được dùng
 *    làm ngưỡng ngắt: khi đang chạy bình thường, 4,20 V hay 57 °C vẫn giữ tải.
 */
#include "monitoring/monitor_logic.h"

#include <stddef.h>

#include "diagnostics/diag.h"

static uint8_t sat_inc_u8(uint8_t v)
{
    return (v < 0xFFu) ? (uint8_t)(v + 1u) : v;
}

static uint16_t sat_inc_u16(uint16_t v)
{
    return (v < 0xFFFFu) ? (uint16_t)(v + 1u) : v;
}

static void set_fault(mon_state_t *st, uint8_t fault, bool active)
{
    if (active)
    {
        st->faults = (uint8_t)(st->faults | fault);
    }
    else
    {
        st->faults = (uint8_t)(st->faults & (uint8_t)(~fault));
    }
}

static bool temp_valid(const mon_state_t *st)
{
    return st->have_meas && st->hb_temp_present && (st->temp_c01 != PROTO_TEMP_INVALID);
}

static void update_sensor_fault(mon_state_t *st)
{
    bool bad = (!st->hb_temp_present) ||
               (st->have_meas && (st->temp_c01 == PROTO_TEMP_INVALID));
    set_fault(st, DIAG_F_SENSOR, bad);
}

static void ror_reset(mon_state_t *st)
{
    st->ror_head       = 0u;
    st->ror_count      = 0u;
    st->ror_rate_c01ps = 0;
    st->ror_rate_valid = false;
}

static void ror_update(mon_state_t *st, uint32_t now_ms)
{
    bool take_sample;

    if (!temp_valid(st))
    {
        ror_reset(st);   /* giữ nguyên cờ ROR (nếu có) cho tới khi tính lại được */
        return;
    }

    if (st->ror_count == 0u)
    {
        take_sample = true;
    }
    else
    {
        uint8_t newest = (uint8_t)((st->ror_head + MON_ROR_BUF_LEN - 1u) % MON_ROR_BUF_LEN);
        take_sample = ((uint32_t)(now_ms - st->ror_time[newest]) >= CFG_ROR_SAMPLE_MS);
    }

    if (take_sample)
    {
        st->ror_time[st->ror_head] = now_ms;
        st->ror_temp[st->ror_head] = st->temp_c01;
        st->ror_head = (uint8_t)((st->ror_head + 1u) % MON_ROR_BUF_LEN);
        if (st->ror_count < MON_ROR_BUF_LEN)
        {
            st->ror_count = (uint8_t)(st->ror_count + 1u);
        }

        if (st->ror_count == MON_ROR_BUF_LEN)
        {
            /* bộ đệm đầy: head đang trỏ vào mẫu cũ nhất */
            uint8_t  oldest = st->ror_head;
            uint8_t  newest = (uint8_t)((st->ror_head + MON_ROR_BUF_LEN - 1u) % MON_ROR_BUF_LEN);
            uint32_t dt_ms  = (uint32_t)(st->ror_time[newest] - st->ror_time[oldest]);

            if ((dt_ms > 0u) && (dt_ms < 0x7FFFFFFFu))
            {
                int32_t d_temp = (int32_t)st->ror_temp[newest] - (int32_t)st->ror_temp[oldest];
                st->ror_rate_c01ps = (d_temp * 1000) / (int32_t)dt_ms;
                st->ror_rate_valid = true;

                if (st->ror_rate_c01ps >= CFG_ROR_TRIP_C01_PER_S)
                {
                    set_fault(st, DIAG_F_ROR, true);
                }
                else if (st->ror_rate_c01ps <= CFG_ROR_CLEAR_C01_PER_S)
                {
                    set_fault(st, DIAG_F_ROR, false);
                }
                else
                {
                    /* vùng trễ: giữ nguyên trạng thái */
                }
            }
        }
    }
}

static void evaluate_thresholds(mon_state_t *st)
{
    const bool     tv = temp_valid(st);
    const uint16_t v  = st->voltage_mv;
    const int16_t  t  = st->temp_c01;
    bool in_window;

    update_sensor_fault(st);

    /* --- xác nhận lỗi: N khung liên tiếp --- */
    st->ov_cnt = (v > CFG_OV_TRIP_MV) ? sat_inc_u8(st->ov_cnt) : 0u;
    st->uv_cnt = (v < CFG_UV_TRIP_MV) ? sat_inc_u8(st->uv_cnt) : 0u;
    st->ot_cnt = (tv && (t > CFG_OT_TRIP_C01)) ? sat_inc_u8(st->ot_cnt) : 0u;

    if (st->ov_cnt >= CFG_TRIP_CONFIRM_FRAMES) { set_fault(st, DIAG_F_OV, true); }
    if (st->uv_cnt >= CFG_TRIP_CONFIRM_FRAMES) { set_fault(st, DIAG_F_UV, true); }
    if (st->ot_cnt >= CFG_TRIP_CONFIRM_FRAMES) { set_fault(st, DIAG_F_OT, true); }
    if ((st->faults & DIAG_F_THRESHOLD_MASK) != 0u)
    {
        st->need_recovery = true;
    }

    /* --- cảnh báo sớm có trễ --- */
    if (tv)
    {
        if (t >= CFG_WARN_T_ON_C01)
        {
            st->warn = true;
        }
        else if (t <= CFG_WARN_T_OFF_C01)
        {
            st->warn = false;
        }
        else
        {
            /* 48..50 °C: giữ nguyên */
        }
    }

    /* --- phục hồi: N khung liên tiếp trong vùng an toàn --- */
    in_window = (v > CFG_RECOVER_V_MIN_MV) && (v < CFG_RECOVER_V_MAX_MV) &&
                tv && (t < CFG_RECOVER_T_MAX_C01);

    st->ok_cnt = in_window ? sat_inc_u16(st->ok_cnt) : 0u;

    if (st->ok_cnt >= CFG_RECOVER_FRAMES)
    {
        set_fault(st, DIAG_F_THRESHOLD_MASK, false);
        st->need_recovery = false;
    }
}

void mon_init(mon_state_t *st, uint32_t now_ms)
{
    uint8_t i;
    if (st == NULL)
    {
        return;
    }
    st->voltage_mv      = 0u;
    st->temp_c01        = PROTO_TEMP_INVALID;
    st->have_meas       = false;
    st->hb_temp_present = true;   /* chưa biết; lỗi CAN_HB sẽ báo nếu không có heartbeat */
    st->last_meas_ms    = now_ms;
    st->last_hb_ms      = now_ms;
    st->last_counter    = 0u;
    st->stuck_cnt       = 0u;
    st->ov_cnt          = 0u;
    st->uv_cnt          = 0u;
    st->ot_cnt          = 0u;
    st->ok_cnt          = 0u;
    st->need_recovery   = true;   /* tải chỉ được cấp sau 50 khung an toàn đầu tiên */
    st->faults          = 0u;
    st->warn            = false;
    for (i = 0u; i < MON_ROR_BUF_LEN; i++)
    {
        st->ror_time[i] = 0u;
        st->ror_temp[i] = 0;
    }
    ror_reset(st);
    st->rx_meas     = 0u;
    st->rx_hb       = 0u;
    st->lost_frames = 0u;
    st->bad_frames  = 0u;
}

void mon_on_meas(mon_state_t *st, const proto_meas_t *meas, uint32_t now_ms)
{
    if ((st == NULL) || (meas == NULL))
    {
        return;
    }
    st->rx_meas++;

    if (st->have_meas && (meas->counter == st->last_counter))
    {
        /* Bộ đếm không đổi: dữ liệu cũ. Không làm mới timeout, không đánh giá ngưỡng. */
        st->stuck_cnt = sat_inc_u8(st->stuck_cnt);
        if (st->stuck_cnt >= CFG_COUNTER_STUCK_FRAMES)
        {
            set_fault(st, DIAG_F_STALE, true);
        }
        return;
    }

    if (st->have_meas)
    {
        /* số khung bị mất giữa 2 lần nhận (bộ đếm 8 bit tự quay vòng) */
        uint8_t gap = (uint8_t)((uint8_t)(meas->counter - st->last_counter) - 1u);
        st->lost_frames += gap;
    }

    st->stuck_cnt    = 0u;
    st->have_meas    = true;
    st->last_counter = meas->counter;
    st->last_meas_ms = now_ms;
    st->voltage_mv   = meas->voltage_mv;
    st->temp_c01     = meas->temp_c01;
    set_fault(st, DIAG_F_STALE, false);
    set_fault(st, DIAG_F_CAN_DATA, false);

    evaluate_thresholds(st);
    ror_update(st, now_ms);
}

void mon_on_heartbeat(mon_state_t *st, const proto_heartbeat_t *hb, uint32_t now_ms)
{
    if ((st == NULL) || (hb == NULL))
    {
        return;
    }
    st->rx_hb++;
    st->last_hb_ms      = now_ms;
    st->hb_temp_present = hb->temp_present;
    set_fault(st, DIAG_F_CAN_HB, false);
    update_sensor_fault(st);
}

void mon_on_bad_frame(mon_state_t *st)
{
    if (st != NULL)
    {
        st->bad_frames++;
    }
}

void mon_tick(mon_state_t *st, uint32_t now_ms)
{
    if (st == NULL)
    {
        return;
    }
    /* Phép trừ không dấu: vẫn đúng khi millis() tràn số sau ~49,7 ngày */
    if ((uint32_t)(now_ms - st->last_meas_ms) > CFG_CAN_DATA_TIMEOUT_MS)
    {
        set_fault(st, DIAG_F_CAN_DATA, true);
    }
    if ((uint32_t)(now_ms - st->last_hb_ms) > CFG_CAN_HB_TIMEOUT_MS)
    {
        set_fault(st, DIAG_F_CAN_HB, true);
    }
}

void mon_get_output(const mon_state_t *st, mon_output_t *out)
{
    if ((st == NULL) || (out == NULL))
    {
        return;
    }
    out->faults       = st->faults;
    out->warn         = st->warn;
    out->relay_closed = (st->faults == 0u) && (!st->need_recovery);
    out->waiting_recovery = (st->faults == 0u) && (!out->relay_closed);

    if (st->faults != 0u)
    {
        out->level = PROTO_LEVEL_TRIP;
    }
    else if (st->warn)
    {
        out->level = PROTO_LEVEL_WARNING;
    }
    else
    {
        out->level = PROTO_LEVEL_OK;
    }
}
