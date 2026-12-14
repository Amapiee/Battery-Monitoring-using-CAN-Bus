/**
 * @file    sensor_conv.c
 */
#include "sensor/sensor_conv.h"

#include <stddef.h>

#include "config.h"
#include "protocol/protocol.h"

#define SCONV_RAW128_MAX  (125 * 128)   /* +125 °C */

uint16_t sconv_vbat_mv(uint32_t adc_pin_mv)
{
    const uint64_t r_sum = (uint64_t)CFG_VDIV_R_TOP_OHM + (uint64_t)CFG_VDIV_R_BOT_OHM;
    uint64_t v = ((uint64_t)adc_pin_mv * r_sum) / (uint64_t)CFG_VDIV_R_BOT_OHM;
    int64_t  s;
    uint16_t result;

    v = (v * (uint64_t)CFG_VCAL_GAIN_X10000) / 10000u;
    s = (int64_t)v + (int64_t)CFG_VCAL_OFFSET_MV;

    if (s < 0)
    {
        result = 0u;
    }
    else if (s > 65535)
    {
        result = 65535u;
    }
    else
    {
        result = (uint16_t)s;
    }
    return result;
}

int16_t sconv_temp_raw128_to_c01(int32_t raw128)
{
    int16_t result = PROTO_TEMP_INVALID;

    /* -7040 (= -55 °C) trùng với mã "mất kết nối" của thư viện: coi là lỗi. */
    if ((raw128 > SCONV_DS18B20_RAW_DISCONNECTED) && (raw128 <= SCONV_RAW128_MAX))
    {
        int32_t scaled = raw128 * 100;
        int32_t c01;
        /* làm tròn ra xa 0 */
        if (scaled >= 0)
        {
            c01 = (scaled + 64) / 128;
        }
        else
        {
            c01 = (scaled - 64) / 128;
        }
        c01 += (int32_t)CFG_TEMP_OFFSET_C01;

        /* 0x7FFF dành cho mã lỗi, không cho phép giá trị hợp lệ chạm tới */
        if ((c01 > -32768) && (c01 < 0x7FFF))
        {
            result = (int16_t)c01;
        }
    }
    return result;
}

void sconv_temp_filter_init(sconv_temp_filter_t *f)
{
    if (f != NULL)
    {
        f->last_valid_c01 = 0;
        f->have_valid     = false;
        f->fail_cnt       = 0u;
        f->output_c01     = PROTO_TEMP_INVALID;
    }
}

int16_t sconv_temp_filter_update(sconv_temp_filter_t *f, int16_t sample_c01)
{
    bool sample_ok;

    if (f == NULL)
    {
        return PROTO_TEMP_INVALID;
    }

    sample_ok = (sample_c01 != PROTO_TEMP_INVALID);

    /* 85,00 °C ngay sau cấp nguồn là giá trị reset của DS18B20, không phải nhiệt thật.
     * Chỉ chấp nhận 85 °C nếu lần đọc hợp lệ trước đó đã >= 80 °C. */
    if (sample_ok && (sample_c01 == SCONV_DS18B20_POWER_ON_C01))
    {
        if ((!f->have_valid) || (f->last_valid_c01 < 8000))
        {
            sample_ok = false;
        }
    }

    if (sample_ok)
    {
        f->fail_cnt       = 0u;
        f->last_valid_c01 = sample_c01;
        f->have_valid     = true;
        f->output_c01     = sample_c01;
    }
    else
    {
        if (f->fail_cnt < 0xFFu)
        {
            f->fail_cnt = (uint8_t)(f->fail_cnt + 1u);
        }
        if ((!f->have_valid) || (f->fail_cnt >= CFG_TEMP_FAIL_CONFIRM))
        {
            f->output_c01 = PROTO_TEMP_INVALID;
        }
        else
        {
            /* lỗi đơn lẻ (ví dụ CRC): giữ giá trị hợp lệ gần nhất */
            f->output_c01 = f->last_valid_c01;
        }
    }
    return f->output_c01;
}

bool sconv_temp_filter_failed(const sconv_temp_filter_t *f)
{
    bool failed = true;
    if (f != NULL)
    {
        failed = (f->fail_cnt >= CFG_TEMP_FAIL_CONFIRM);
    }
    return failed;
}
