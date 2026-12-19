#pragma once
#include <Arduino.h>

// Cau hinh trung tam he thong Mini BMS / BCM (2 node ESP32 qua CAN 2.0A).
// Kien truc tham chieu: EMUS G1 (Sensor = CCGM, Monitor = G1 Control Unit),
// co doi chieu them Orion BMS 2 va Sensata n3-BMS.
// Nguong dien ap tham chieu cell Li-ion NMC 1 cell (dinh sac CV ~4,20 V -> OVP > 4,25 V).

// ---------------- CAN & UART ----------------
constexpr gpio_num_t CAN_TX_PIN = GPIO_NUM_5;
constexpr gpio_num_t CAN_RX_PIN = GPIO_NUM_4;
constexpr uint32_t CAN_BITRATE = 500000U;            // 500 kbit/s, ID 11-bit (CAN 2.0A)
constexpr uint32_t SERIAL_BAUD_RATE = 115200U;       // UART Serial debug

constexpr uint32_t DATA_PERIOD_MS = 20U;             // 0x101: node do gui (50 Hz)
constexpr uint32_t HEARTBEAT_PERIOD_MS = 50U;        // 0x103: heartbeat node do (20 Hz)
constexpr uint32_t STATUS_PERIOD_MS = 50U;           // 0x102: trang thai node giam sat (20 Hz)
constexpr uint32_t LOG_PERIOD_MS = 250U;             // chu ky in log Serial (tranh ngop UART)
constexpr uint32_t CAN_TIMEOUT_MS = 100U;            // mat 5 khung 0x101 (> 100 ms) -> nha ro-le
constexpr uint32_t HEARTBEAT_TIMEOUT_MS = 150U;      // mat 3 chu ky heartbeat 0x103 (> 150 ms)
constexpr uint32_t MAX_MISSED_DATA_FRAMES = CAN_TIMEOUT_MS / DATA_PERIOD_MS;           // 5 khung
constexpr uint32_t MAX_MISSED_HB_FRAMES = HEARTBEAT_TIMEOUT_MS / HEARTBEAT_PERIOD_MS;  // 3 khung
constexpr uint32_t STARTUP_GRACE_MS = 2000U;         // cho node do khoi tao (loop van feed WDT)
constexpr uint32_t RESPONSE_TIME_TARGET_MS = 100U;   // muc tieu SPEC N1 (logic + co khi)

// ---------------- Node do (Sensor Node) ----------------
constexpr uint8_t TEMP_PIN = 15U;                    // DS18B20 DATA; tro keo len 4.7k len 3V3
constexpr uint32_t TEMP_CONVERSION_MS = 750U;        // DS18B20 12-bit max 750 ms (non-blocking)
constexpr uint8_t VOLTAGE_ADC_PIN = 34U;             // chi vao, ADC1
constexpr uint8_t ADC_SAMPLE_COUNT = 16U;            // lay trung binh 16 mau hieu chuan
constexpr float SIM_INPUT_MAX_V = 5.0f;              // bien tro mo phong 0-5 V
constexpr float ADC_MAX_SAFE_V = 3.3f;               // gioi han an toan chan GPIO34
constexpr float VOLTAGE_DIVIDER_RATIO = 2.0f;        // chia ap 10k/10k; cap nhat sau do H7 bang DMM

// ---------------- Node giam sat (Monitor Node) ----------------
constexpr uint8_t OLED_SDA_PIN = 21U;
constexpr uint8_t OLED_SCL_PIN = 22U;
constexpr uint8_t OLED_ADDRESS = 0x3CU;
constexpr uint32_t I2C_CLOCK_HZ = 400000U;           // I2C Fast Mode 400 kHz
constexpr uint32_t OLED_UPDATE_MS = 250U;            // chu ky lam moi OLED
constexpr uint8_t LED_PIN = 2U;
constexpr uint8_t BUZZER_PIN = 25U;                  // coi 5 V active qua transistor

// Ro-le ngat tai (tiep diem NO, fail-safe: chi dong khi co du lieu moi & khong loi).
// Module opto 5 V loai active-HIGH: dung tro keo xuong 10k, RELAY_ON_LEVEL = HIGH.
// Module opto 5 V loai active-LOW:  dung tro keo len 10k (3V3), doi thanh LOW.
constexpr uint8_t RELAY_PIN_1 = 26U;
constexpr uint8_t RELAY_PIN_2 = 27U;
constexpr uint8_t RELAY_ON_LEVEL = HIGH;

// ---------------- Nguong bao ve (dac ta nhom - Li-ion NMC) ----------------
// Ngat tai khi vuot nguong 2 khung lien tiep (2 x 20 ms = 40 ms ly thuyet, chua tinh ro-le).
constexpr float OVER_VOLTAGE_TRIP_V = 4.25f;         // > 4,25 V (cao hon dinh CV ~4,20 V)
constexpr float UNDER_VOLTAGE_TRIP_V = 3.00f;        // < 3,00 V (khop moc JBD / EMUS G1)
constexpr float OVER_TEMP_TRIP_C = 60.0f;            // > 60,0 C
constexpr float UNDER_TEMP_TRIP_C = 0.0f;            // < 0,0 C (tranh ma lithium khi sac lanh)

// Dong lai sau 50 khung hop le lien tiep (~1 s ly thuyet) trong vung an toan:
constexpr float SAFE_VOLTAGE_MIN_V = 3.20f;          // 3,20 V < U (hysteresis 200 mV)
constexpr float SAFE_VOLTAGE_MAX_V = 4.15f;          // U < 4,15 V (hysteresis 100 mV)
constexpr float SAFE_TEMP_MIN_C = 5.0f;              // 5,0 C < T (hysteresis 5 C)
constexpr float SAFE_TEMP_MAX_C = 55.0f;             // T < 55,0 C (hysteresis 5 C; 50-55 C van WARNING)
constexpr uint8_t TRIP_CONFIRM_FRAMES = 2U;
constexpr uint8_t RECOVER_FRAMES = 50U;

// Canh bao som (chi LED nhap nhay, khong ngat tai), co hysteresis
constexpr float WARNING_TEMP_C = 50.0f;
constexpr float WARNING_TEMP_CLEAR_C = 48.0f;
// Toc do tang nhiet (cua so 2 s; tham chieu Deye BOS-B-Pro & GB 38031 / AIS-156)
constexpr uint32_t DTDT_WINDOW_MS = 2000U;
constexpr float RAPID_RISE_C_PER_SEC = 1.0f;         // > 1,0 C/s -> bat LED canh bao
constexpr float RAPID_RISE_CLEAR_C_PER_SEC = 0.5f;   // < 0,5 C/s -> tat canh bao

// ---------------- Watchdog ----------------
constexpr uint32_t WATCHDOG_TIMEOUT_S = 1U;          // loop treo > 1 s thi ESP32 tu reset

// ---------------- Kiem tra rang buoc luc bien dich ----------------
static_assert(SAFE_VOLTAGE_MAX_V < OVER_VOLTAGE_TRIP_V, "vung an toan phai nam duoi nguong qua ap");
static_assert(SAFE_VOLTAGE_MIN_V > UNDER_VOLTAGE_TRIP_V, "vung an toan phai nam tren nguong thap ap");
static_assert(SAFE_VOLTAGE_MIN_V < SAFE_VOLTAGE_MAX_V, "vung an toan dien ap khong hop le");
static_assert(SAFE_TEMP_MAX_C < OVER_TEMP_TRIP_C, "vung an toan phai nam duoi nguong qua nhiet");
static_assert(SAFE_TEMP_MIN_C > UNDER_TEMP_TRIP_C, "vung an toan phai nam tren nguong nhiet thap");
static_assert(SAFE_TEMP_MIN_C < SAFE_TEMP_MAX_C, "vung an toan nhiet do khong hop le");
static_assert(WARNING_TEMP_CLEAR_C < WARNING_TEMP_C, "hysteresis: CLEAR phai nho hon SET");
static_assert(WARNING_TEMP_C < OVER_TEMP_TRIP_C, "canh bao som phai thap hon nguong ngat qua nhiet");
static_assert(RAPID_RISE_CLEAR_C_PER_SEC < RAPID_RISE_C_PER_SEC, "hysteresis: CLEAR phai nho hon SET");
static_assert(CAN_TIMEOUT_MS > DATA_PERIOD_MS, "CAN timeout phai dai hon chu ky khung 0x101");
static_assert(HEARTBEAT_TIMEOUT_MS > HEARTBEAT_PERIOD_MS, "timeout phai dai hon chu ky");
static_assert(MAX_MISSED_DATA_FRAMES >= 3U, "tranh cat oan do mat 1-2 khung nhieu ngan");
static_assert(MAX_MISSED_HB_FRAMES >= 3U, "heartbeat timeout phai >= 3 chu ky");
static_assert(TRIP_CONFIRM_FRAMES >= 1U, "so khung xac nhan loi phai >= 1");
static_assert(RECOVER_FRAMES >= 1U, "so khung phuc hoi phai >= 1");
static_assert((DATA_PERIOD_MS * static_cast<uint32_t>(TRIP_CONFIRM_FRAMES)) <= RESPONSE_TIME_TARGET_MS,
              "do tre logic vuot muc tieu SPEC");
static_assert(CAN_TIMEOUT_MS < (WATCHDOG_TIMEOUT_S * 1000U), "CAN timeout phai ngan hon watchdog");
static_assert(HEARTBEAT_TIMEOUT_MS < (WATCHDOG_TIMEOUT_S * 1000U), "heartbeat timeout phai ngan hon watchdog");
static_assert(VOLTAGE_DIVIDER_RATIO > 0.0f, "he so chia ap phai duong");
static_assert((SIM_INPUT_MAX_V / VOLTAGE_DIVIDER_RATIO) <= ADC_MAX_SAFE_V,
              "dien ap sau chia ap vuot gioi han an toan ADC ESP32");