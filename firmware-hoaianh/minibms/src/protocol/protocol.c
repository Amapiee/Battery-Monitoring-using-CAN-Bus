/**
 * @file    protocol.c
 * @brief   Mã hóa / giải mã khung CAN. Dùng phép dịch bit thay cho memcpy struct
 *          để không phụ thuộc thứ tự byte và cách căn lề của trình biên dịch.
 */
#include "protocol/protocol.h"

#include <stddef.h>

static void put_u16_le(uint8_t dst[], uint16_t value)
{
    dst[0] = (uint8_t)(value & 0xFFu);
    dst[1] = (uint8_t)((uint16_t)(value >> 8u) & 0xFFu);
}

static uint16_t get_u16_le(const uint8_t src[])
{
    return (uint16_t)((uint16_t)src[0] | (uint16_t)((uint16_t)src[1] << 8u));
}

/* Chuyển int16 <-> uint16 theo bù 2 một cách tường minh, không dựa vào
 * hành vi phụ thuộc trình biên dịch khi ép kiểu có dấu/không dấu. */
static uint16_t i16_to_u16(int16_t value)
{
    uint16_t result;
    if (value < 0)
    {
        result = (uint16_t)((int32_t)value + 65536);
    }
    else
    {
        result = (uint16_t)value;
    }
    return result;
}

static int16_t u16_to_i16(uint16_t value)
{
    int16_t result;
    if (value > 0x7FFFu)
    {
        result = (int16_t)((int32_t)value - 65536);
    }
    else
    {
        result = (int16_t)value;
    }
    return result;
}

uint8_t proto_encode_meas(const proto_meas_t *msg, uint8_t data[])
{
    uint8_t dlc = 0u;
    if ((msg != NULL) && (data != NULL))
    {
        put_u16_le(&data[0], msg->voltage_mv);
        put_u16_le(&data[2], i16_to_u16(msg->temp_c01));
        data[4] = msg->counter;
        dlc = PROTO_DLC_MEAS;
    }
    return dlc;
}

uint8_t proto_encode_status(const proto_status_t *msg, uint8_t data[])
{
    uint8_t dlc = 0u;
    if ((msg != NULL) && (data != NULL))
    {
        data[0] = msg->level;
        data[1] = msg->fault_mask;
        data[2] = msg->relay_closed ? 1u : 0u;
        data[3] = msg->counter;
        dlc = PROTO_DLC_STATUS;
    }
    return dlc;
}

uint8_t proto_encode_heartbeat(const proto_heartbeat_t *msg, uint8_t data[])
{
    uint8_t dlc = 0u;
    if ((msg != NULL) && (data != NULL))
    {
        data[0] = msg->counter;
        data[1] = msg->temp_present ? PROTO_HB_FLAG_TEMP_PRESENT : 0u;
        dlc = PROTO_DLC_HEARTBEAT;
    }
    return dlc;
}

bool proto_decode_meas(const uint8_t data[], uint8_t dlc, proto_meas_t *msg)
{
    bool ok = false;
    if ((data != NULL) && (msg != NULL) && (dlc == PROTO_DLC_MEAS))
    {
        msg->voltage_mv = get_u16_le(&data[0]);
        msg->temp_c01   = u16_to_i16(get_u16_le(&data[2]));
        msg->counter    = data[4];
        ok = true;
    }
    return ok;
}

bool proto_decode_status(const uint8_t data[], uint8_t dlc, proto_status_t *msg)
{
    bool ok = false;
    if ((data != NULL) && (msg != NULL) && (dlc == PROTO_DLC_STATUS))
    {
        if ((data[0] <= PROTO_LEVEL_TRIP) && (data[2] <= 1u))
        {
            msg->level        = data[0];
            msg->fault_mask   = data[1];
            msg->relay_closed = (data[2] == 1u);
            msg->counter      = data[3];
            ok = true;
        }
    }
    return ok;
}

bool proto_decode_heartbeat(const uint8_t data[], uint8_t dlc, proto_heartbeat_t *msg)
{
    bool ok = false;
    if ((data != NULL) && (msg != NULL) && (dlc == PROTO_DLC_HEARTBEAT))
    {
        msg->counter      = data[0];
        msg->temp_present = ((data[1] & PROTO_HB_FLAG_TEMP_PRESENT) != 0u);
        ok = true;
    }
    return ok;
}
