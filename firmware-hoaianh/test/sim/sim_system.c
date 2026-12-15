/*
 * Mô phỏng hệ thống Mini BMS, bước 0,1 ms, dùng CHÍNH các module firmware:
 *   sensor_conv.c, protocol.c, monitor_logic.c, diag.c
 * Mô hình thêm:
 *   - Biến trở -> cầu chia /2 -> ADC 12 bit 11 dB (nhiễu Gauss, trung bình 16 mẫu)
 *   - DS18B20: chuyển đổi 760 ms, lượng tử 1/16 °C, đọc scratchpad chặn ~6 ms
 *   - CAN: khung tới sau ~0,2 ms; hàng đợi nhận 32 khung
 *   - Node giám sát: vẽ OLED chặn vòng lặp 25 ms mỗi 250 ms
 *   - Rơ-le: tiếp điểm nhả sau 8 ms, hút sau 10 ms
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "monitoring/monitor_logic.h"
#include "protocol/protocol.h"
#include "sensor/sensor_conv.h"

#define TICK_US 100u

/* ---------------- kịch bản ---------------- */
typedef struct {
    double (*volt)(double t_s);
    double (*temp)(double t_s);
    double can_cut_from, can_cut_to;     /* giây */
    double sensor_off_from;              /* giây, <0 = không */
    double adc_noise_mv;                 /* nhiễu tại chân ADC (1 sigma) */
} scenario_t;

static double rnd_gauss(void)
{
    double u1 = (rand() + 1.0) / ((double)RAND_MAX + 2.0), u2 = (rand() + 1.0) / ((double)RAND_MAX + 2.0);
    return sqrt(-2.0 * log(u1)) * cos(6.283185307 * u2);
}

/* ---------------- trạng thái mô phỏng ---------------- */
typedef struct { uint32_t id; uint8_t d[8]; uint8_t dlc; uint64_t arrive_us; } frame_t;

typedef struct {
    /* kết quả */
    double relay_open_at, relay_close_at, first_close_at;
    int    relay_contact;  /* 1 = tải chạy */
    uint8_t faults_at_open;
    long   false_trips;
} result_t;

static result_t run(const scenario_t *sc, double t_end_s, double t_event_s, unsigned seed)
{
    result_t r = { -1, -1, -1, 0, 0, 0 };
    srand(seed);

    /* node đo */
    sconv_temp_filter_t tf; sconv_temp_filter_init(&tf);
    uint8_t meas_cnt = (uint8_t)(rand() & 0xFF), hb_cnt = 0;
    uint64_t phase = (uint64_t)(rand() % 20000);           /* lệch pha ngẫu nhiên giữa 2 node, µs */
    uint64_t next_meas = phase, next_hb = phase + 7000, ds_conv_start = 0, sensor_busy_until = 0;
    int ds_pending = 0;

    /* bus + node giám sát */
    frame_t q[64]; int qn = 0;
    mon_state_t mon; mon_init(&mon, 0);
    uint64_t mon_busy_until = 0, next_disp = 3000;
    int relay_cmd = 0; uint64_t relay_change_at = 0; int relay_target = 0;

    for (uint64_t t = 0; t < (uint64_t)(t_end_s * 1e6); t += TICK_US) {
        double ts = t / 1e6;
        int bus_ok = !(ts >= sc->can_cut_from && ts < sc->can_cut_to);

        /* ---------- NODE ĐO ---------- */
        if (t >= sensor_busy_until) {
            int sensor_present = !(sc->sensor_off_from >= 0 && ts >= sc->sensor_off_from);
            if (!ds_pending) { ds_pending = 1; ds_conv_start = t; }
            else if (t - ds_conv_start >= (uint64_t)CFG_DS18B20_CONV_MS * 1000u) {
                int32_t raw;
                if (sensor_present) { raw = (int32_t)lround(sc->temp(ts) * 16.0) * 8; }
                else { raw = SCONV_DS18B20_RAW_DISCONNECTED; }
                (void)sconv_temp_filter_update(&tf, sconv_temp_raw128_to_c01(raw));
                ds_pending = 0;
                sensor_busy_until = t + 6000;   /* đọc scratchpad chặn ~6 ms */
            }
            if (t >= next_meas) {
                next_meas += 20000;
                double sum = 0;
                for (int i = 0; i < 16; i++) {
                    double vpin = sc->volt(ts) / 2.0 * 1000.0 + sc->adc_noise_mv * rnd_gauss();
                    double code = fmax(0, fmin(4095, round(vpin / 3100.0 * 4095.0)));
                    sum += round(code * 3100.0 / 4095.0);
                }
                proto_meas_t m = { sconv_vbat_mv((uint32_t)(sum / 16.0)), tf.output_c01, meas_cnt++ };
                frame_t f = { CFG_CAN_ID_MEAS, {0}, 0, t + 200 };
                f.dlc = proto_encode_meas(&m, f.d);
                if (bus_ok && qn < 32) q[qn++] = f;
            }
            if (t >= next_hb) {
                next_hb += 50000;
                proto_heartbeat_t hb = { hb_cnt++, sensor_present };
                frame_t f = { CFG_CAN_ID_HEARTBEAT, {0}, 0, t + 150 };
                f.dlc = proto_encode_heartbeat(&hb, f.d);
                if (bus_ok && qn < 32) q[qn++] = f;
            }
        }

        /* ---------- NODE GIÁM SÁT ---------- */
        if (t >= mon_busy_until) {
            uint32_t now_ms = (uint32_t)(t / 1000);
            int k = 0;
            for (int i = 0; i < qn; i++) {
                if (q[i].arrive_us <= t) {
                    if (q[i].id == CFG_CAN_ID_MEAS) { proto_meas_t m; if (proto_decode_meas(q[i].d, q[i].dlc, &m)) mon_on_meas(&mon, &m, now_ms); }
                    else { proto_heartbeat_t h; if (proto_decode_heartbeat(q[i].d, q[i].dlc, &h)) mon_on_heartbeat(&mon, &h, now_ms); }
                } else q[k++] = q[i];
            }
            qn = k;
            mon_tick(&mon, now_ms);
            mon_output_t o; mon_get_output(&mon, &o);
            if (o.relay_closed != relay_cmd) {
                relay_cmd = o.relay_closed; relay_target = relay_cmd;
                relay_change_at = t + (relay_cmd ? 10000 : 8000);
                if (!relay_cmd) r.faults_at_open = o.faults;
            }
            if (t >= next_disp) { next_disp += 250000; mon_busy_until = t + 25000; }   /* vẽ OLED */
        }

        /* ---------- RƠ-LE CƠ KHÍ ---------- */
        if (relay_change_at && t >= relay_change_at) {
            relay_change_at = 0;
            if (relay_target != r.relay_contact) {
                r.relay_contact = relay_target;
                if (relay_target) { if (r.first_close_at < 0) r.first_close_at = ts; if (ts > t_event_s) r.relay_close_at = ts; }
                else {
                    if (ts > t_event_s && r.relay_open_at < 0) r.relay_open_at = ts;
                    if (ts <= t_event_s && r.first_close_at >= 0) r.false_trips++;
                }
            }
        }
    }
    return r;
}

/* ---------------- các dạng sóng ---------------- */
static double g_t0 = 3.0, g_v_after = 4.40;
static double v_nominal(double t) { (void)t; return 3.70; }
static double v_step(double t) { return t < g_t0 ? 3.70 : g_v_after; }
static double v_ramp(double t) { return t < 3.0 ? 4.0 : 4.0 + 0.05 * (t - 3.0); }   /* 0,05 V/s */
static double v_420(double t) { (void)t; return 4.20; }
static double t_room(double t) { (void)t; return 25.0; }
static double t_fast(double t) { return t < 5.0 ? 30.0 : 30.0 + 1.0 * (t - 5.0); }    /* 1 °C/s */
static double t_slow(double t) { return t < 5.0 ? 50.0 : 50.0 + 0.2 * (t - 5.0); }    /* 0,2 °C/s */
static double g_ramp_trip_v;

int main(void)
{
    scenario_t sc;
    result_t r;
    int pass = 1;

    printf("== MÔ PHỎNG HỆ THỐNG (dùng code firmware thật) ==\n\n");

    /* S1. Khởi động */
    sc = (scenario_t){ v_nominal, t_room, -1, -1, -1, 0.0 };
    sc.adc_noise_mv = 8.0;
    r = run(&sc, 5.0, 99, 1);
    printf("S1 Khởi động, 3,70 V / 25 °C: rơ-le đóng lần đầu lúc %.3f s (chờ DS18B20 đọc lần đầu + 50 khung)\n", r.first_close_at);
    pass &= (r.first_close_at > 0.8 && r.first_close_at < 2.5);

    /* S2. Quá áp đột ngột, 2000 lần với pha ngẫu nhiên */
    {
        double mn = 1e9, mx = 0, sum = 0; int n = 0, miss = 0;
        for (unsigned s = 0; s < 2000; s++) {
            g_t0 = 3.0 + (s % 997) * 0.000137; g_v_after = 4.40;
            sc = (scenario_t){ v_step, t_room, -1, -1, -1, 8.0 };
            r = run(&sc, 3.5, g_t0, 100 + s);
            if (r.relay_open_at < 0) { miss++; continue; }
            double d = (r.relay_open_at - g_t0) * 1000.0;
            mn = fmin(mn, d); mx = fmax(mx, d); sum += d; n++;
        }
        printf("S2 Quá áp 3,70 → 4,40 V (2000 lần, lệch pha ngẫu nhiên): ngắt tải sau min %.1f / tb %.1f / max %.1f ms "
               "(tính tới lúc tiếp điểm rơ-le mở), bỏ sót %d\n", mn, sum / n, mx, miss);
        pass &= (miss == 0 && mx <= 100.0);
    }

    /* S3. Tăng chậm 0,05 V/s: ngắt ở điện áp thật bao nhiêu */
    sc = (scenario_t){ v_ramp, t_room, -1, -1, -1, 8.0 };
    r = run(&sc, 12.0, 3.0, 7);
    g_ramp_trip_v = v_ramp(r.relay_open_at);
    printf("S3 Tăng chậm 0,05 V/s: tải ngắt khi điện áp thật = %.4f V (ngưỡng 4,25 V)\n", g_ramp_trip_v);
    pass &= (g_ramp_trip_v > 4.245 && g_ramp_trip_v < 4.265);

    /* S4. Đứng yên 4,20 V có nhiễu trong 60 s: không được ngắt nhầm */
    sc = (scenario_t){ v_420, t_room, -1, -1, -1, 15.0 };
    r = run(&sc, 60.0, 99, 11);
    printf("S4 Đứng yên 4,20 V, nhiễu 15 mV tại chân ADC, 60 s: số lần ngắt nhầm = %ld\n", r.false_trips);
    pass &= (r.false_trips == 0);

    /* S5. Đứt dây CAN 3,0 → 4,0 s */
    sc = (scenario_t){ v_nominal, t_room, 3.0, 4.0, -1, 8.0 };
    r = run(&sc, 6.0, 3.0, 13);
    printf("S5 Đứt dây CAN lúc 3,000 s: tải ngắt lúc %.3f s (+%.0f ms), lỗi = 0x%02X; nối lại lúc 4,000 s: tải đóng lại lúc %.3f s\n",
           r.relay_open_at, (r.relay_open_at - 3.0) * 1000, r.faults_at_open, r.relay_close_at);
    pass &= (r.relay_open_at > 3.09 && r.relay_open_at < 3.16 && r.relay_close_at > 4.0 && r.relay_close_at < 4.1);

    /* S6. Rút cảm biến nhiệt */
    sc = (scenario_t){ v_nominal, t_room, -1, -1, 3.0, 8.0 };
    r = run(&sc, 6.0, 3.0, 17);
    printf("S6 Rút DS18B20 lúc 3,000 s: tải ngắt sau %.0f ms, lỗi = 0x%02X (SENSOR=0x10)\n",
           (r.relay_open_at - 3.0) * 1000, r.faults_at_open);
    pass &= (r.relay_open_at > 3.0 && (r.faults_at_open & 0x10));

    /* S7. Nhiệt tăng nhanh 1 °C/s từ 30 °C */
    sc = (scenario_t){ v_nominal, t_fast, -1, -1, -1, 8.0 };
    r = run(&sc, 20.0, 5.0, 19);
    printf("S7 Nhiệt tăng 1 °C/s từ 5,0 s: tải ngắt sau %.2f s ở %.1f °C, lỗi = 0x%02X (ROR=0x08)\n",
           r.relay_open_at - 5.0, t_fast(r.relay_open_at), r.faults_at_open);
    pass &= (r.relay_open_at > 5.0 && (r.faults_at_open & 0x08) && t_fast(r.relay_open_at) < 45.0);

    /* S8. Nhiệt tăng chậm 0,2 °C/s từ 50 °C -> phải ngắt do quá nhiệt quanh 60 °C */
    sc = (scenario_t){ v_nominal, t_slow, -1, -1, -1, 8.0 };
    r = run(&sc, 70.0, 5.0, 23);
    printf("S8 Nhiệt tăng chậm 0,2 °C/s từ 50 °C: tải ngắt ở %.2f °C, lỗi = 0x%02X (OT=0x04)\n",
           t_slow(r.relay_open_at), r.faults_at_open);
    pass &= ((r.faults_at_open & 0x04) && t_slow(r.relay_open_at) > 60.0 && t_slow(r.relay_open_at) < 61.5);

    printf("\nKẾT QUẢ MÔ PHỎNG: %s\n", pass ? "TẤT CẢ ĐẠT" : "CÓ KỊCH BẢN KHÔNG ĐẠT");
    return pass ? 0 : 1;
}
