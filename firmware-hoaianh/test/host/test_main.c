/**
 * @file    test_main.c
 * @brief   Test logic Mini BMS chạy trên máy tính (gcc), không cần ESP32.
 *
 * Chạy: bash test/host/run_tests.sh
 */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "diagnostics/diag.h"
#include "monitoring/monitor_logic.h"
#include "protocol/protocol.h"
#include "sensor/sensor_conv.h"

/* ------------------------------------------------------------------ */
/* Khung test tối giản                                                 */
/* ------------------------------------------------------------------ */
static int g_failed_checks = 0;
static int g_tests_run     = 0;
static int g_tests_failed  = 0;
static int g_current_fail  = 0;

#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
            g_failed_checks++;                                                \
            g_current_fail = 1;                                               \
        }                                                                     \
    } while (0)

#define CHECK_EQ(a, b)                                                        \
    do {                                                                      \
        long _a = (long)(a);                                                  \
        long _b = (long)(b);                                                  \
        if (_a != _b) {                                                       \
            printf("    FAIL %s:%d: %s == %s (%ld != %ld)\n", __FILE__,       \
                   __LINE__, #a, #b, _a, _b);                                 \
            g_failed_checks++;                                                \
            g_current_fail = 1;                                               \
        }                                                                     \
    } while (0)

#define RUN(test)                                                             \
    do {                                                                      \
        g_current_fail = 0;                                                   \
        g_tests_run++;                                                        \
        test();                                                               \
        if (g_current_fail != 0) { g_tests_failed++; printf("[FAIL] %s\n", #test); } \
        else { printf("[ OK ] %s\n", #test); }                                \
    } while (0)

/* ------------------------------------------------------------------ */
/* Bộ mô phỏng node đo: gửi 0x101 mỗi 20 ms, 0x103 mỗi 50 ms           */
/* ------------------------------------------------------------------ */
typedef struct
{
    mon_state_t mon;
    uint32_t    now;
    uint8_t     meas_cnt;
    uint8_t     hb_cnt;
    uint32_t    last_hb;
    bool        temp_present;
} sim_t;

static void sim_init(sim_t *s, uint32_t start_ms)
{
    memset(s, 0, sizeof(*s));
    s->now          = start_ms;
    s->last_hb      = start_ms;
    s->temp_present = true;
    mon_init(&s->mon, start_ms);
}

/* Tiến 20 ms, gửi 1 khung 0x101 (và 0x103 nếu tới hạn), rồi tick. */
static void sim_step(sim_t *s, uint16_t mv, int16_t t_c01)
{
    proto_meas_t m;
    s->now += CFG_MEAS_PERIOD_MS;
    m.voltage_mv = mv;
    m.temp_c01   = t_c01;
    m.counter    = s->meas_cnt;
    s->meas_cnt  = (uint8_t)(s->meas_cnt + 1u);
    mon_on_meas(&s->mon, &m, s->now);

    if ((uint32_t)(s->now - s->last_hb) >= CFG_HB_PERIOD_MS)
    {
        proto_heartbeat_t hb;
        hb.counter      = s->hb_cnt;
        hb.temp_present = s->temp_present;
        s->hb_cnt  = (uint8_t)(s->hb_cnt + 1u);
        s->last_hb = s->now;
        mon_on_heartbeat(&s->mon, &hb, s->now);
    }
    mon_tick(&s->mon, s->now);
}

static void sim_run(sim_t *s, uint16_t mv, int16_t t_c01, uint32_t frames)
{
    uint32_t i;
    for (i = 0u; i < frames; i++)
    {
        sim_step(s, mv, t_c01);
    }
}

static mon_output_t sim_out(const sim_t *s)
{
    mon_output_t o;
    mon_get_output(&s->mon, &o);
    return o;
}

#define V_OK   3700u
#define T_OK   2500

/* Đưa hệ thống về trạng thái chạy bình thường, rơ-le đã đóng */
static void sim_ready(sim_t *s)
{
    sim_init(s, 1000u);
    sim_run(s, V_OK, T_OK, CFG_RECOVER_FRAMES);
}

/* ================================================================== */
/* PROTOCOL                                                            */
/* ================================================================== */
static void test_proto_meas_little_endian(void)
{
    uint8_t d[8] = {0};
    proto_meas_t m = { 3712u, 2531, 42u };
    CHECK_EQ(proto_encode_meas(&m, d), 5);
    CHECK_EQ(d[0], 0x80);   /* 3712 = 0x0E80 */
    CHECK_EQ(d[1], 0x0E);
    CHECK_EQ(d[2], 0xE3);   /* 2531 = 0x09E3 */
    CHECK_EQ(d[3], 0x09);
    CHECK_EQ(d[4], 42);
}

static void test_proto_meas_negative_roundtrip(void)
{
    uint8_t d[8];
    proto_meas_t in  = { 2900u, -1234, 255u };
    proto_meas_t out;
    uint8_t dlc = proto_encode_meas(&in, d);
    CHECK_EQ(d[2], 0x2E);   /* -1234 = 0xFB2E */
    CHECK_EQ(d[3], 0xFB);
    CHECK(proto_decode_meas(d, dlc, &out));
    CHECK_EQ(out.voltage_mv, 2900);
    CHECK_EQ(out.temp_c01, -1234);
    CHECK_EQ(out.counter, 255);
}

static void test_proto_meas_invalid_temp(void)
{
    uint8_t d[8];
    proto_meas_t in = { 3700u, PROTO_TEMP_INVALID, 1u };
    proto_meas_t out;
    uint8_t dlc = proto_encode_meas(&in, d);
    CHECK_EQ(d[2], 0xFF);
    CHECK_EQ(d[3], 0x7F);
    CHECK(proto_decode_meas(d, dlc, &out));
    CHECK_EQ(out.temp_c01, PROTO_TEMP_INVALID);
}

static void test_proto_wrong_dlc_rejected(void)
{
    uint8_t d[8] = {0};
    proto_meas_t m;
    proto_status_t st;
    proto_heartbeat_t hb;
    CHECK(!proto_decode_meas(d, 4u, &m));
    CHECK(!proto_decode_meas(d, 8u, &m));
    CHECK(!proto_decode_status(d, 5u, &st));
    CHECK(!proto_decode_heartbeat(d, 1u, &hb));
    CHECK(!proto_decode_meas(NULL, 5u, &m));
}

static void test_proto_status_roundtrip_and_range(void)
{
    uint8_t d[8];
    proto_status_t in = { PROTO_LEVEL_TRIP, (uint8_t)(DIAG_F_OV | DIAG_F_CAN_HB), false, 7u };
    proto_status_t out;
    uint8_t dlc = proto_encode_status(&in, d);
    CHECK_EQ(dlc, 4);
    CHECK(proto_decode_status(d, dlc, &out));
    CHECK_EQ(out.level, PROTO_LEVEL_TRIP);
    CHECK_EQ(out.fault_mask, DIAG_F_OV | DIAG_F_CAN_HB);
    CHECK(!out.relay_closed);
    CHECK_EQ(out.counter, 7);
    d[0] = 3u;   /* mức không tồn tại */
    CHECK(!proto_decode_status(d, dlc, &out));
    d[0] = 0u; d[2] = 2u;   /* rơ-le chỉ được 0/1 */
    CHECK(!proto_decode_status(d, dlc, &out));
}

static void test_proto_heartbeat_roundtrip(void)
{
    uint8_t d[8];
    proto_heartbeat_t in = { 200u, true };
    proto_heartbeat_t out;
    uint8_t dlc = proto_encode_heartbeat(&in, d);
    CHECK_EQ(dlc, 2);
    CHECK_EQ(d[1], 0x01);
    CHECK(proto_decode_heartbeat(d, dlc, &out));
    CHECK_EQ(out.counter, 200);
    CHECK(out.temp_present);
    d[1] = 0xFEu;  /* bit0 = 0, các bit khác bỏ qua */
    CHECK(proto_decode_heartbeat(d, dlc, &out));
    CHECK(!out.temp_present);
}

/* ================================================================== */
/* SENSOR CONVERSION                                                   */
/* ================================================================== */
static void test_vbat_divider(void)
{
    CHECK_EQ(sconv_vbat_mv(1856u), 3712);   /* cầu chia 10k/10k: x2 */
    CHECK_EQ(sconv_vbat_mv(0u), 0);
}

static void test_vbat_clamp(void)
{
    CHECK_EQ(sconv_vbat_mv(40000u), 65535);
}

static void test_temp_raw_conversion(void)
{
    CHECK_EQ(sconv_temp_raw128_to_c01(25 * 128 + 8), 2506);   /* 25,0625 °C */
    CHECK_EQ(sconv_temp_raw128_to_c01(-1296), -1013);         /* -10,125 °C */
    CHECK_EQ(sconv_temp_raw128_to_c01(0), 0);
    CHECK_EQ(sconv_temp_raw128_to_c01(125 * 128), 12500);
}

static void test_temp_raw_invalid(void)
{
    CHECK_EQ(sconv_temp_raw128_to_c01(SCONV_DS18B20_RAW_DISCONNECTED), PROTO_TEMP_INVALID);
    CHECK_EQ(sconv_temp_raw128_to_c01(126 * 128), PROTO_TEMP_INVALID);
}

static void test_temp_filter_rejects_power_on_85(void)
{
    sconv_temp_filter_t f;
    sconv_temp_filter_init(&f);
    CHECK_EQ(sconv_temp_filter_update(&f, 8500), PROTO_TEMP_INVALID);   /* lần đầu = 85 °C */
    CHECK_EQ(sconv_temp_filter_update(&f, 2500), 2500);
    /* đang 25 °C mà nhảy lên đúng 85 °C: coi là cảm biến vừa reset -> giữ 25 °C */
    CHECK_EQ(sconv_temp_filter_update(&f, 8500), 2500);
}

static void test_temp_filter_accepts_85_when_hot(void)
{
    sconv_temp_filter_t f;
    sconv_temp_filter_init(&f);
    (void)sconv_temp_filter_update(&f, 8450);
    CHECK_EQ(sconv_temp_filter_update(&f, 8500), 8500);
}

static void test_temp_filter_fail_confirm(void)
{
    sconv_temp_filter_t f;
    sconv_temp_filter_init(&f);
    (void)sconv_temp_filter_update(&f, 3000);
    CHECK_EQ(sconv_temp_filter_update(&f, PROTO_TEMP_INVALID), 3000);   /* lỗi đơn: giữ */
    CHECK(!sconv_temp_filter_failed(&f));
    CHECK_EQ(sconv_temp_filter_update(&f, PROTO_TEMP_INVALID), PROTO_TEMP_INVALID);
    CHECK(sconv_temp_filter_failed(&f));
    CHECK_EQ(sconv_temp_filter_update(&f, 3100), 3100);                 /* hồi phục */
    CHECK(!sconv_temp_filter_failed(&f));
}

/* ================================================================== */
/* MONITOR LOGIC                                                       */
/* ================================================================== */
static void test_boot_relay_waits_50_frames(void)
{
    sim_t s;
    mon_output_t o;
    sim_init(&s, 0u);
    o = sim_out(&s);
    CHECK(!o.relay_closed);
    CHECK(o.waiting_recovery);
    sim_run(&s, V_OK, T_OK, CFG_RECOVER_FRAMES - 1u);
    CHECK(!sim_out(&s).relay_closed);
    sim_step(&s, V_OK, T_OK);
    o = sim_out(&s);
    CHECK(o.relay_closed);
    CHECK_EQ(o.level, PROTO_LEVEL_OK);
    CHECK_EQ(o.faults, 0);
}

static void test_ov_single_frame_no_trip(void)
{
    sim_t s;
    sim_ready(&s);
    sim_step(&s, 4300u, T_OK);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_OV, 0);
    sim_step(&s, V_OK, T_OK);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_OV, 0);
}

static void test_ov_two_frames_trip(void)
{
    sim_t s;
    mon_output_t o;
    sim_ready(&s);
    CHECK(sim_out(&s).relay_closed);
    sim_run(&s, 4300u, T_OK, 2u);
    o = sim_out(&s);
    CHECK((o.faults & DIAG_F_OV) != 0);
    CHECK(!o.relay_closed);
    CHECK_EQ(o.level, PROTO_LEVEL_TRIP);
}

static void test_ov_boundary_exact_no_trip(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, CFG_OV_TRIP_MV, T_OK, 5u);          /* 4,250 V: chưa vượt */
    CHECK_EQ(sim_out(&s).faults & DIAG_F_OV, 0);
    sim_run(&s, CFG_OV_TRIP_MV + 1u, T_OK, 2u);     /* 4,251 V */
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
}

static void test_ov_hysteresis_no_recover_at_4200(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 4300u, T_OK, 2u);
    sim_run(&s, 4200u, T_OK, 200u);   /* dưới ngưỡng ngắt nhưng trên 4,15 V */
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
    CHECK(!sim_out(&s).relay_closed);
}

static void test_ov_recover_after_50_frames(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 4300u, T_OK, 2u);
    sim_run(&s, V_OK, T_OK, CFG_RECOVER_FRAMES - 1u);
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
    sim_step(&s, V_OK, T_OK);
    CHECK_EQ(sim_out(&s).faults, 0);
    CHECK(sim_out(&s).relay_closed);
}

static void test_recovery_interrupted_restarts(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 4300u, T_OK, 2u);
    sim_run(&s, V_OK, T_OK, 49u);
    sim_step(&s, 4160u, T_OK);           /* 1 khung ra khỏi vùng phục hồi */
    sim_run(&s, V_OK, T_OK, 49u);
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
    sim_step(&s, V_OK, T_OK);
    CHECK_EQ(sim_out(&s).faults, 0);
}

static void test_uv_trip(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 2700u, T_OK, 2u);
    CHECK((sim_out(&s).faults & DIAG_F_UV) != 0);
    CHECK(!sim_out(&s).relay_closed);
    sim_run(&s, 2950u, T_OK, 100u);     /* > 2,80 V nhưng chưa > 3,00 V: chưa phục hồi */
    CHECK((sim_out(&s).faults & DIAG_F_UV) != 0);
}

static void test_ot_trip_and_boundary(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, V_OK, CFG_OT_TRIP_C01, 5u);          /* 60,00 °C: chưa vượt */
    CHECK_EQ(sim_out(&s).faults & DIAG_F_OT, 0);
    sim_run(&s, V_OK, CFG_OT_TRIP_C01 + 1, 2u);
    CHECK((sim_out(&s).faults & DIAG_F_OT) != 0);
    CHECK(!sim_out(&s).relay_closed);
    sim_run(&s, V_OK, 5600, 100u);                   /* < 60 nhưng >= 55: chưa phục hồi */
    CHECK((sim_out(&s).faults & DIAG_F_OT) != 0);
}

static void test_can_data_timeout(void)
{
    sim_t s;
    sim_ready(&s);
    /* Dùng số theo đặc tả (100 ms), không dùng lại hằng trong config.h */
    mon_tick(&s.mon, s.now + 100u);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_CAN_DATA, 0);       /* đúng 100 ms: chưa lỗi */
    mon_tick(&s.mon, s.now + 101u);
    CHECK((sim_out(&s).faults & DIAG_F_CAN_DATA) != 0);
    CHECK(!sim_out(&s).relay_closed);
}

static void test_can_timeout_recovers_on_new_frame(void)
{
    sim_t s;
    sim_ready(&s);
    s.now += 120u;                       /* mất 120 ms (cả 0x101 lẫn 0x103 đều trễ < 150) */
    mon_tick(&s.mon, s.now);
    CHECK((sim_out(&s).faults & DIAG_F_CAN_DATA) != 0);
    sim_step(&s, V_OK, T_OK);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_CAN_DATA, 0);
    CHECK(sim_out(&s).relay_closed);     /* lỗi ngưỡng không có -> đóng lại ngay */
}

static void test_heartbeat_timeout(void)
{
    sim_t s;
    uint32_t t0;
    sim_ready(&s);
    t0 = s.mon.last_hb_ms;
    mon_tick(&s.mon, t0 + 150u);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_CAN_HB, 0);
    mon_tick(&s.mon, t0 + 151u);
    CHECK((sim_out(&s).faults & DIAG_F_CAN_HB) != 0);
}

static void test_counter_stuck_detected(void)
{
    sim_t s;
    proto_meas_t m;
    uint32_t i;
    sim_ready(&s);
    m.voltage_mv = V_OK;
    m.temp_c01   = T_OK;
    m.counter    = (uint8_t)(s.meas_cnt - 1u);   /* lặp lại bộ đếm cuối */
    for (i = 0u; i < CFG_COUNTER_STUCK_FRAMES - 1u; i++)
    {
        s.now += 20u;
        mon_on_meas(&s.mon, &m, s.now);
    }
    CHECK_EQ(sim_out(&s).faults & DIAG_F_STALE, 0);
    s.now += 20u;
    mon_on_meas(&s.mon, &m, s.now);
    CHECK((sim_out(&s).faults & DIAG_F_STALE) != 0);
    CHECK(!sim_out(&s).relay_closed);
    sim_step(&s, V_OK, T_OK);                     /* bộ đếm chạy lại */
    CHECK_EQ(sim_out(&s).faults & DIAG_F_STALE, 0);
}

static void test_counter_wrap_and_lost_frames(void)
{
    sim_t s;
    proto_meas_t m;
    sim_ready(&s);
    s.meas_cnt = 254u;
    sim_run(&s, V_OK, T_OK, 4u);                  /* 254,255,0,1 */
    CHECK_EQ(sim_out(&s).faults, 0);
    CHECK_EQ(s.mon.last_counter, 1);
    {
        uint32_t lost_before = s.mon.lost_frames;
        m.voltage_mv = V_OK; m.temp_c01 = T_OK; m.counter = 5u;   /* mất 2,3,4 */
        s.now += 20u;
        mon_on_meas(&s.mon, &m, s.now);
        CHECK_EQ(s.mon.lost_frames - lost_before, 3);
    }
}

static void test_sensor_fault_0x7fff(void)
{
    sim_t s;
    sim_ready(&s);
    sim_step(&s, V_OK, PROTO_TEMP_INVALID);
    CHECK((sim_out(&s).faults & DIAG_F_SENSOR) != 0);
    CHECK(!sim_out(&s).relay_closed);
    sim_step(&s, V_OK, T_OK);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_SENSOR, 0);
    /* theo đặc tả: lỗi cảm biến hết khi nhận giá trị hợp lệ -> đóng lại ngay */
    CHECK(sim_out(&s).relay_closed);
}

/* Hồi quy (lỗi tìm ra khi mô phỏng hệ thống): vùng phục hồi 3,00–4,15 V / < 55 °C
 * KHÔNG được làm ngắt tải khi đang chạy bình thường. Chỉ ngưỡng ngắt mới ngắt. */
static void test_between_recover_and_trip_keeps_load(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 4200u, T_OK, 200u);          /* 4,20 V: trên 4,15 nhưng dưới 4,25 */
    CHECK(sim_out(&s).relay_closed);
    CHECK_EQ(sim_out(&s).faults, 0);
    sim_run(&s, 2900u, T_OK, 200u);          /* 2,90 V: dưới 3,00 nhưng trên 2,80 */
    CHECK(sim_out(&s).relay_closed);
    {   /* tăng từ từ 0,25 °C/s (dưới ngưỡng ROR) lên 57 °C: trên 55 nhưng dưới 60 */
        int16_t t = T_OK;
        while (t < 5700) { sim_run(&s, V_OK, t, 2u); t = (int16_t)(t + 1); }
        sim_run(&s, V_OK, 5700, 400u);
    }
    CHECK(sim_out(&s).relay_closed);
    CHECK_EQ(sim_out(&s).level, PROTO_LEVEL_WARNING);
    sim_run(&s, 4251u, T_OK, 2u);            /* chỉ khi vượt ngưỡng ngắt mới ngắt */
    CHECK(!sim_out(&s).relay_closed);
}

static void test_sensor_fault_from_heartbeat_flag(void)
{
    sim_t s;
    sim_ready(&s);
    s.temp_present = false;
    sim_run(&s, V_OK, T_OK, 3u);   /* đủ để có 1 heartbeat */
    CHECK((sim_out(&s).faults & DIAG_F_SENSOR) != 0);
    s.temp_present = true;
    sim_run(&s, V_OK, T_OK, 3u);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_SENSOR, 0);
}

static void test_early_warning_hysteresis(void)
{
    sim_t s;
    mon_output_t o;
    sim_ready(&s);
    sim_step(&s, V_OK, 4999);
    CHECK(!sim_out(&s).warn);
    sim_step(&s, V_OK, 5000);
    o = sim_out(&s);
    CHECK(o.warn);
    CHECK_EQ(o.level, PROTO_LEVEL_WARNING);
    CHECK(o.relay_closed);              /* cảnh báo sớm không ngắt tải */
    sim_step(&s, V_OK, 4900);           /* 49 °C: vẫn cảnh báo */
    CHECK(sim_out(&s).warn);
    sim_step(&s, V_OK, 4800);           /* 48 °C: tắt */
    CHECK(!sim_out(&s).warn);
    CHECK_EQ(sim_out(&s).level, PROTO_LEVEL_OK);
}

static void test_ror_fast_rise_trips_then_clears(void)
{
    sim_t s;
    uint32_t i;
    int16_t t = 3000;
    sim_ready(&s);
    /* tăng 1 °C/s: +2 (0,01 °C) mỗi khung 20 ms, trong 6 s */
    for (i = 0u; i < 300u; i++)
    {
        t = (int16_t)(t + 2);
        sim_step(&s, V_OK, t);
    }
    CHECK((sim_out(&s).faults & DIAG_F_ROR) != 0);
    CHECK(!sim_out(&s).relay_closed);
    CHECK(s.mon.ror_rate_c01ps >= 90);
    /* đứng yên 6 s -> tốc độ về 0 -> hết lỗi */
    sim_run(&s, V_OK, t, 300u);
    CHECK_EQ(sim_out(&s).faults & DIAG_F_ROR, 0);
    CHECK(sim_out(&s).relay_closed);
}

static void test_ror_slow_rise_no_trip(void)
{
    sim_t s;
    uint32_t i;
    uint32_t start;
    sim_ready(&s);
    start = s.now;
    /* 0,2 °C/s trong 10 s */
    for (i = 0u; i < 500u; i++)
    {
        int16_t t = (int16_t)(3000 + (int32_t)(((s.now + 20u) - start) * 20u / 1000u));
        sim_step(&s, V_OK, t);
    }
    CHECK_EQ(sim_out(&s).faults & DIAG_F_ROR, 0);
    CHECK(s.mon.ror_rate_valid);
    CHECK(s.mon.ror_rate_c01ps < CFG_ROR_CLEAR_C01_PER_S);
}

static void test_millis_overflow_no_false_timeout(void)
{
    sim_t s;
    uint32_t i;
    uint8_t  seen = 0u;
    sim_init(&s, 0xFFFFFF00u);          /* sát điểm tràn số 32 bit */
    for (i = 0u; i < 100u; i++)         /* chạy qua mốc 0, kiểm tra TỪNG bước */
    {
        sim_step(&s, V_OK, T_OK);
        seen = (uint8_t)(seen | sim_out(&s).faults);
    }
    CHECK_EQ(seen, 0);
    CHECK(s.now < 0x00001000u);
    CHECK_EQ(sim_out(&s).faults, 0);
    CHECK(sim_out(&s).relay_closed);
}

static void test_no_frames_at_boot_trips(void)
{
    sim_t s;
    sim_init(&s, 500u);
    mon_tick(&s.mon, 500u + 200u);
    CHECK((sim_out(&s).faults & (DIAG_F_CAN_DATA | DIAG_F_CAN_HB)) == (DIAG_F_CAN_DATA | DIAG_F_CAN_HB));
    CHECK_EQ(sim_out(&s).level, PROTO_LEVEL_TRIP);
}

static void test_multiple_faults_need_all_cleared(void)
{
    sim_t s;
    sim_ready(&s);
    sim_run(&s, 4300u, T_OK, 2u);                         /* OV */
    s.now += 200u;
    mon_tick(&s.mon, s.now);                              /* + mất CAN */
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
    CHECK((sim_out(&s).faults & DIAG_F_CAN_DATA) != 0);
    sim_step(&s, V_OK, T_OK);                             /* CAN về, OV còn */
    CHECK_EQ(sim_out(&s).faults & DIAG_F_CAN_DATA, 0);
    CHECK((sim_out(&s).faults & DIAG_F_OV) != 0);
    CHECK(!sim_out(&s).relay_closed);
    sim_run(&s, V_OK, T_OK, CFG_RECOVER_FRAMES);
    CHECK_EQ(sim_out(&s).faults, 0);
    CHECK(sim_out(&s).relay_closed);
}

static void test_bad_frame_counted(void)
{
    sim_t s;
    sim_init(&s, 0u);
    mon_on_bad_frame(&s.mon);
    mon_on_bad_frame(&s.mon);
    CHECK_EQ(s.mon.bad_frames, 2);
    CHECK_EQ(sim_out(&s).faults, 0);
}

/* ================================================================== */
/* DIAG                                                                */
/* ================================================================== */
static void test_diag_strings(void)
{
    char buf[64];
    size_t n = diag_faults_to_str((uint8_t)(DIAG_F_OV | DIAG_F_CAN_HB), buf, sizeof(buf));
    CHECK(strcmp(buf, "OV,CAN_HB") == 0);
    CHECK_EQ(n, 9);
    (void)diag_faults_to_str(0u, buf, sizeof(buf));
    CHECK(strcmp(buf, "-") == 0);
    (void)diag_faults_to_str(0xFFu, buf, 6u);          /* buffer nhỏ: cắt, vẫn có '\0' */
    CHECK(strlen(buf) == 5u);
    CHECK(strcmp(diag_level_str(PROTO_LEVEL_TRIP), "TRIP") == 0);
    CHECK(strcmp(diag_level_str(9u), "?") == 0);
}

int main(void)
{
    printf("== Mini BMS host tests ==\n");

    RUN(test_proto_meas_little_endian);
    RUN(test_proto_meas_negative_roundtrip);
    RUN(test_proto_meas_invalid_temp);
    RUN(test_proto_wrong_dlc_rejected);
    RUN(test_proto_status_roundtrip_and_range);
    RUN(test_proto_heartbeat_roundtrip);

    RUN(test_vbat_divider);
    RUN(test_vbat_clamp);
    RUN(test_temp_raw_conversion);
    RUN(test_temp_raw_invalid);
    RUN(test_temp_filter_rejects_power_on_85);
    RUN(test_temp_filter_accepts_85_when_hot);
    RUN(test_temp_filter_fail_confirm);

    RUN(test_boot_relay_waits_50_frames);
    RUN(test_ov_single_frame_no_trip);
    RUN(test_ov_two_frames_trip);
    RUN(test_ov_boundary_exact_no_trip);
    RUN(test_ov_hysteresis_no_recover_at_4200);
    RUN(test_ov_recover_after_50_frames);
    RUN(test_recovery_interrupted_restarts);
    RUN(test_uv_trip);
    RUN(test_ot_trip_and_boundary);
    RUN(test_can_data_timeout);
    RUN(test_can_timeout_recovers_on_new_frame);
    RUN(test_heartbeat_timeout);
    RUN(test_counter_stuck_detected);
    RUN(test_counter_wrap_and_lost_frames);
    RUN(test_sensor_fault_0x7fff);
    RUN(test_sensor_fault_from_heartbeat_flag);
    RUN(test_between_recover_and_trip_keeps_load);
    RUN(test_early_warning_hysteresis);
    RUN(test_ror_fast_rise_trips_then_clears);
    RUN(test_ror_slow_rise_no_trip);
    RUN(test_millis_overflow_no_false_timeout);
    RUN(test_no_frames_at_boot_trips);
    RUN(test_multiple_faults_need_all_cleared);
    RUN(test_bad_frame_counted);

    RUN(test_diag_strings);

    printf("\n%d test, %d FAIL (%d check sai)\n", g_tests_run, g_tests_failed, g_failed_checks);
    return (g_tests_failed == 0) ? 0 : 1;
}
