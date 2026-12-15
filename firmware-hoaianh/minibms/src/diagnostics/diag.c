/**
 * @file    diag.c
 * @brief   Chuyển mặt nạ lỗi sang chuỗi, không dùng stdio (MISRA C:2012 Rule 21.6).
 */
#include "diagnostics/diag.h"

#include "protocol/protocol.h"

#define DIAG_FAULT_COUNT 8u

static const char *const k_fault_names[DIAG_FAULT_COUNT] =
{
    "OV", "UV", "OT", "ROR", "SENSOR", "CAN_DATA", "CAN_HB", "STALE"
};

static size_t append_str(char buf[], size_t len, size_t pos, const char *text)
{
    size_t p = pos;
    size_t i = 0u;
    while ((text[i] != '\0') && ((p + 1u) < len))
    {
        buf[p] = text[i];
        p++;
        i++;
    }
    buf[p] = '\0';
    return p;
}

size_t diag_faults_to_str(uint8_t mask, char buf[], size_t len)
{
    size_t pos = 0u;
    uint8_t i;

    if ((buf == NULL) || (len == 0u))
    {
        return 0u;
    }

    buf[0] = '\0';
    if (mask == 0u)
    {
        pos = append_str(buf, len, pos, "-");
    }
    else
    {
        for (i = 0u; i < DIAG_FAULT_COUNT; i++)
        {
            uint8_t bit = (uint8_t)(1u << i);
            if ((mask & bit) != 0u)
            {
                if (pos > 0u)
                {
                    pos = append_str(buf, len, pos, ",");
                }
                pos = append_str(buf, len, pos, k_fault_names[i]);
            }
        }
    }
    return pos;
}

const char *diag_level_str(uint8_t level)
{
    const char *name;
    switch (level)
    {
        case PROTO_LEVEL_OK:
            name = "OK";
            break;
        case PROTO_LEVEL_WARNING:
            name = "WARN";
            break;
        case PROTO_LEVEL_TRIP:
            name = "TRIP";
            break;
        default:
            name = "?";
            break;
    }
    return name;
}
