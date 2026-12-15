/**
 * @file    can_bus.h
 * @brief   Driver CAN dùng bộ TWAI của ESP32 + transceiver SN65HVD230.
 *          500 kbit/s, CAN 2.0A, gửi/nhận không chặn, tự phục hồi khi bus-off.
 */
#ifndef MINIBMS_CAN_BUS_H
#define MINIBMS_CAN_BUS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint32_t tx_ok;
    uint32_t tx_fail;        /* hàng đợi đầy / driver lỗi                */
    uint32_t rx_ok;
    uint32_t rx_ignored;     /* khung mở rộng 29 bit hoặc RTR           */
    uint32_t bus_off_count;
    uint32_t tx_err_counter; /* TEC */
    uint32_t rx_err_counter; /* REC */
    uint32_t rx_missed;      /* tràn hàng đợi nhận (driver đếm)         */
    uint32_t bus_errors;
} can_stats_t;

/** Cài driver và bắt đầu. false nếu lỗi (sai chân, đã cài...). */
bool        can_init(void);

/** Gửi không chặn. false nếu hàng đợi đầy hoặc driver chưa chạy. */
bool        can_send(uint32_t id, const uint8_t data[], uint8_t dlc);

/** Nhận một khung chuẩn 11 bit nếu có (không chặn). false nếu hàng đợi rỗng. */
bool        can_receive(uint32_t *id, uint8_t data[], uint8_t *dlc);

/** Gọi mỗi vòng loop(): cập nhật thống kê, xử lý bus-off -> recovery -> start lại. */
void        can_service(void);

void        can_get_stats(can_stats_t *out);

/** "RUN", "STOP", "BUSOFF", "RECOV" hoặc "N/A". */
const char *can_state_str(void);

#endif /* MINIBMS_CAN_BUS_H */
