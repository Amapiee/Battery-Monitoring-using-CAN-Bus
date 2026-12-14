#pragma once
#include <cstdint>
typedef int esp_err_t;
struct twai_message_t { uint32_t extd:1; uint32_t rtr:1; uint32_t identifier; uint8_t data_length_code; uint8_t data[8]; };
struct twai_general_config_t { int tx_queue_len; int rx_queue_len; };
struct twai_timing_config_t { int brp; };
struct twai_filter_config_t { int a; };
enum twai_state_t { TWAI_STATE_STOPPED, TWAI_STATE_RUNNING, TWAI_STATE_BUS_OFF, TWAI_STATE_RECOVERING };
struct twai_status_info_t { twai_state_t state; };
#define TWAI_MODE_NORMAL 0
#define TWAI_GENERAL_CONFIG_DEFAULT(a,b,c) {5,5}
#define TWAI_TIMING_CONFIG_500KBITS() {8}
#define TWAI_FILTER_CONFIG_ACCEPT_ALL() {0}
esp_err_t twai_driver_install(const twai_general_config_t*,const twai_timing_config_t*,const twai_filter_config_t*);
esp_err_t twai_start(); esp_err_t twai_initiate_recovery();
esp_err_t twai_transmit(const twai_message_t*, uint32_t);
esp_err_t twai_receive(twai_message_t*, uint32_t);
esp_err_t twai_get_status_info(twai_status_info_t*);
