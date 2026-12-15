#pragma once
#include <Arduino.h>

// CAN wiring to SN65HVD230 (adjust for your board)
constexpr uint8_t CAN_TX_PIN = 5;
constexpr uint8_t CAN_RX_PIN = 4;
constexpr uint32_t CAN_BITRATE = 500000;

// Sensor node pins
constexpr uint8_t TEMP_PIN = 15;       // DS18B20 data; use 4.7k pull-up to 3V3
constexpr uint8_t VOLTAGE_ADC_PIN = 34; // input-only ADC pin
constexpr float VOLTAGE_DIVIDER_RATIO = 2.0f; // Vinput = ADC voltage * ratio; calibrate, depends on the actual resistor values used in the voltage divider

// Monitoring node display and alert pins
constexpr uint8_t OLED_SDA_PIN = 21;
constexpr uint8_t OLED_SCL_PIN = 22;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BUZZER_PIN = 25; // external buzzer driver as appropriate

// Monitoring node load-disconnect relay (fail-safe: coil energised ONLY while no fault is active).
// Both pins are driven with the same level. Use a transistor/driver + flyback diode, and an external
// pull-down (10k) on the driver input so the relay stays open while the ESP32 is in reset/booting.
constexpr uint8_t RELAY_PIN_1 = 26;
constexpr uint8_t RELAY_PIN_2 = 27;
constexpr uint8_t RELAY_ON_LEVEL = HIGH; // level that energises (closes) the relay; use LOW for active-low modules

constexpr uint32_t SAMPLE_PERIOD_MS = 20;   // sensor node frame period (2 frames -> ~40 ms fault response)
constexpr uint32_t LOG_PERIOD_MS = 250;     // serial log period (kept slow so 20 ms sampling does not flood the UART)
constexpr uint32_t CAN_TIMEOUT_MS = 300;
constexpr float OVER_TEMP_C = 45.0f; // DEMO threshold; adjust for sensor/prototype
constexpr float WARNING_TEMP_C = 35.0f;
constexpr float OVER_VOLTAGE_V = 5.0f; // demo signal threshold, not pack voltage
constexpr float UNDER_VOLTAGE_V = 3.0f; // fault when voltage < this value
constexpr float RAPID_RISE_C_PER_SEC = 0.5f; // heuristic, not thermal-runaway prediction

// Debounce (counted in received CAN frames of the signal being checked)
constexpr uint16_t FAULT_SET_FRAMES = 2;     // consecutive faulty frames before a fault is raised
constexpr uint16_t FAULT_CLEAR_FRAMES = 100; // consecutive safe frames before a fault is cleared

constexpr uint32_t WATCHDOG_TIMEOUT_S = 1;
