# Mini BMS (2-node ESP32 CAN prototype)

Educational low-voltage prototype: sensor ESP32 sends voltage and DS18B20 temperature over Classical CAN to a monitoring ESP32. Monitoring node evaluates basic faults and drives OLED/LED/buzzer and a fail-safe load-disconnect relay.

## Build/upload
- PlatformIO project in VS Code.
- Upload to Sensor Node: `pio run -e sensor_node -t upload`
- Upload to Monitor Node: `pio run -e monitor_node -t upload`
- Serial monitor: `pio device monitor -b 115200`

## Wiring (adjust pins in `include/config.h`)
### Both ESP32 nodes + CAN transceiver
- ESP32 TX GPIO5 -> transceiver TXD (often called TX or DI)
- ESP32 RX GPIO4 <- transceiver RXD (often called RX or RO)
- ESP32 3V3 -> transceiver VCC (confirm module is 3.3V-compatible)
- ESP32 GND -> transceiver GND
- Transceiver CANH to CANH, CANL to CANL
- 120-ohm termination only at each physical end of the bus (two ends total)

### Sensor node
- DS18B20 data -> GPIO15; 4.7k pull-up from data to 3V3; sensor VDD -> 3V3, GND -> GND
- Voltage-divider output -> GPIO34. Never exceed ESP32 ADC input limits. Use a low-voltage/current-limited bench source for demo and calibrate against a DMM.

### Monitor node
- OLED SDA -> GPIO21, SCL -> GPIO22, VCC/GND according to module
- LED output GPIO2 (use series resistor if external LED)
- Buzzer GPIO25: use a transistor/driver as needed; do not drive a high-current buzzer directly from GPIO
- Load-disconnect relay: GPIO26 and GPIO27 (both driven with the same level, `RELAY_PIN_1/2` and `RELAY_ON_LEVEL` in `include/config.h`).
  - Use a transistor/driver and a flyback diode; never drive a relay coil directly from a GPIO.
  - Add an external 10k pull-down on the driver input (for an active-high driver) so the relay stays open while the ESP32 is in reset/booting. Use a pull-up instead for an active-low module and set `RELAY_ON_LEVEL = LOW`.
  - Wire the load through the relay's normally-open (NO) contact: coil de-energised = load disconnected.
  - The coil is energised only while no fault is active; it re-closes after 100 consecutive safe frames.

## Module layout (`src/` + `include/`)
- `can_bus` TWAI driver wrapper | `protocol` frame IDs and little-endian encode/decode
- `sensor` (Sensor node) DS18B20 + ADC | `monitoring` (Monitor node) frame processing and fault evaluation
- `diagnostics` debounced fault flags | `alert` LED/buzzer | `display` OLED | `relay` load-disconnect relay | `watchdog` 1 s task watchdog

## Fault logic
- Faults: sensor error, CAN timeout, over-temperature, over-voltage (>= 5.0 V), under-voltage (< 3.0 V), rapid temperature rise. Thresholds are demo values in `include/config.h`.
- Debounce is counted in received frames of the monitored signal: a fault is raised after 2 consecutive faulty frames (sensor sends every 20 ms, ~40 ms for voltage) and cleared after 100 consecutive safe frames.
- CAN timeout (no voltage/temperature frame for > 300 ms) is raised immediately; it is cleared after 100 consecutive valid frames. At boot the monitor starts in this state, so the relay stays open until data has been received.
- Temperature response is limited by the DS18B20 12-bit conversion time (750 ms): repeated frames carry the same cached value.

## Tests
- Host-side unit tests (no board needed): `pio test -e native`. Hardware modules (CAN, OLED, watchdog, GPIO, time) are replaced by mocks in `test/mocks` and `test/test_bms`.
- GitHub Actions (`.github/workflows/ci.yml`) runs the unit tests and builds both firmware environments on every push.
