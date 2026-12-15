#pragma once
#include <Arduino.h>

// Dac ta muc tieu cua nhom: slide "Dac ta muc tieu cua nhom theo EMUS G1"
// (Node do = CCGM, node giam sat = G1 Control Unit).

// ---------------- CAN ----------------
constexpr gpio_num_t CAN_TX_PIN = GPIO_NUM_5;
constexpr gpio_num_t CAN_RX_PIN = GPIO_NUM_4;
constexpr uint32_t CAN_BITRATE = 500000U;       // 500 kbit/s, ID 11 bit

constexpr uint32_t DATA_PERIOD_MS = 20U;        // node do gui khung du lieu 0x101
constexpr uint32_t HEARTBEAT_PERIOD_MS = 50U;   // node do gui heartbeat 0x103
constexpr uint32_t STATUS_PERIOD_MS = 50U;      // node giam sat gui trang thai 0x102
constexpr uint32_t LOG_PERIOD_MS = 250U;        // chu ky in log Serial (tranh ngop UART)
constexpr uint32_t CAN_TIMEOUT_MS = 100U;       // mat khung du lieu hop le > 100 ms -> nha ro-le
constexpr uint32_t HEARTBEAT_TIMEOUT_MS = 150U; // 3 chu ky heartbeat
// Cho sau khi khoi dong: chua bao mat CAN khi node do chua kip gui khung dau tien
constexpr uint32_t STARTUP_GRACE_MS = 2000U;

// ---------------- Node do ----------------
constexpr uint8_t TEMP_PIN = 15U;               // DS18B20 data; 4.7k keo len 3V3
constexpr uint8_t VOLTAGE_ADC_PIN = 34U;        // chan chi vao, ADC1
constexpr float VOLTAGE_DIVIDER_RATIO = 2.0f;   // Vin = V_ADC * ratio; hieu chuan bang DMM

// ---------------- Node giam sat ----------------
constexpr uint8_t OLED_SDA_PIN = 21U;
constexpr uint8_t OLED_SCL_PIN = 22U;
constexpr uint8_t OLED_ADDRESS = 0x3CU;
constexpr uint8_t LED_PIN = 2U;
constexpr uint8_t BUZZER_PIN = 25U;             // qua transistor

// Ro-le ngat tai (fail-safe: chi dong khi co du lieu moi va khong co loi nao).
// Hai chan GPIO duoc lai cung muc; dung transistor + diode dap xung nguoc + tro keo xuong 10k
// de ro-le luon nha trong luc ESP32 reset/boot.
constexpr uint8_t RELAY_PIN_1 = 26U;
constexpr uint8_t RELAY_PIN_2 = 27U;
constexpr uint8_t RELAY_ON_LEVEL = HIGH;        // doi thanh LOW neu module ro-le kich muc thap

// ---------------- Nguong bao ve (dac ta nhom) ----------------
// Ngat tai thu khi vuot nguong 2 khung lien tiep.
constexpr float OVER_VOLTAGE_TRIP_V = 4.25f;    // ngat khi U > 4,25 V
constexpr float UNDER_VOLTAGE_TRIP_V = 2.80f;   // ngat khi U < 2,80 V
constexpr float OVER_TEMP_TRIP_C = 60.0f;       // ngat khi T > 60 C
// Dong lai khi 50 khung hop le lien tiep nam trong vung an toan:
constexpr float SAFE_VOLTAGE_MIN_V = 3.00f;     // 3,00 V < U
constexpr float SAFE_VOLTAGE_MAX_V = 4.15f;     // U < 4,15 V
constexpr float SAFE_TEMP_MAX_C = 55.0f;        // T < 55 C
constexpr uint8_t TRIP_CONFIRM_FRAMES = 2U;
constexpr uint8_t RECOVER_FRAMES = 50U;

// Canh bao som (chi LED nhap nhay, khong ngat tai), co hysteresis
constexpr float WARNING_TEMP_C = 50.0f;
constexpr float WARNING_TEMP_CLEAR_C = 48.0f;
// Toc do tang nhiet (heuristic, khong phai du doan thermal runaway)
constexpr float RAPID_RISE_C_PER_SEC = 0.5f;
constexpr float RAPID_RISE_CLEAR_C_PER_SEC = 0.3f;

// ---------------- Watchdog ----------------
constexpr uint32_t WATCHDOG_TIMEOUT_S = 1U; // loop treo > 1 s thi ESP32 tu khoi dong lai

static_assert(SAFE_VOLTAGE_MAX_V < OVER_VOLTAGE_TRIP_V, "vung an toan phai nam duoi nguong qua ap");
static_assert(SAFE_VOLTAGE_MIN_V > UNDER_VOLTAGE_TRIP_V, "vung an toan phai nam tren nguong thap ap");
static_assert(SAFE_TEMP_MAX_C < OVER_TEMP_TRIP_C, "vung an toan phai nam duoi nguong qua nhiet");
static_assert(WARNING_TEMP_CLEAR_C < WARNING_TEMP_C, "hysteresis: CLEAR phai nho hon SET");
static_assert(RAPID_RISE_CLEAR_C_PER_SEC < RAPID_RISE_C_PER_SEC, "hysteresis: CLEAR phai nho hon SET");
static_assert(HEARTBEAT_TIMEOUT_MS > HEARTBEAT_PERIOD_MS, "timeout phai dai hon chu ky");
