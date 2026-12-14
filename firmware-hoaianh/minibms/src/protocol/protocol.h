/**
 * @file    protocol.h
 * @brief   Mã hóa / giải mã khung CAN của Mini BMS (C thuần, không phụ thuộc phần cứng).
 *
 * 0x101 (DLC 5): [0-1] điện áp mV uint16 LE | [2-3] nhiệt 0,01 °C int16 LE
 *                (0x7FFF = cảm biến lỗi) | [4] bộ đếm
 * 0x102 (DLC 4): [0] mức 0 OK/1 WARNING/2 TRIP | [1] mặt nạ lỗi | [2] rơ-le 1=đóng | [3] bộ đếm
 * 0x103 (DLC 2): [0] bộ đếm heartbeat | [1] bit0 = có cảm biến nhiệt
 */
#ifndef MINIBMS_PROTOCOL_H
#define MINIBMS_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PROTO_MAX_DLC               8u
#define PROTO_DLC_MEAS              5u
#define PROTO_DLC_STATUS            4u
#define PROTO_DLC_HEARTBEAT         2u

#define PROTO_TEMP_INVALID          ((int16_t)0x7FFF)
#define PROTO_HB_FLAG_TEMP_PRESENT  0x01u

#define PROTO_LEVEL_OK              0u
#define PROTO_LEVEL_WARNING         1u
#define PROTO_LEVEL_TRIP            2u

typedef struct
{
    uint16_t voltage_mv;
    int16_t  temp_c01;
    uint8_t  counter;
} proto_meas_t;

typedef struct
{
    uint8_t level;
    uint8_t fault_mask;
    bool    relay_closed;
    uint8_t counter;
} proto_status_t;

typedef struct
{
    uint8_t counter;
    bool    temp_present;
} proto_heartbeat_t;

/* Hàm encode trả về DLC (0 nếu tham số NULL). data phải có >= 8 byte. */
uint8_t proto_encode_meas(const proto_meas_t *msg, uint8_t data[]);
uint8_t proto_encode_status(const proto_status_t *msg, uint8_t data[]);
uint8_t proto_encode_heartbeat(const proto_heartbeat_t *msg, uint8_t data[]);

/* Hàm decode trả về false nếu NULL, sai DLC hoặc giá trị ngoài miền. */
bool proto_decode_meas(const uint8_t data[], uint8_t dlc, proto_meas_t *msg);
bool proto_decode_status(const uint8_t data[], uint8_t dlc, proto_status_t *msg);
bool proto_decode_heartbeat(const uint8_t data[], uint8_t dlc, proto_heartbeat_t *msg);

#ifdef __cplusplus
}
#endif

#endif /* MINIBMS_PROTOCOL_H */
