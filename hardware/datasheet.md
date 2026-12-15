# Phần cứng

## Danh sách linh kiện
| Linh kiện | SL | Vai trò |
| --- | --- | --- |
| ESP32 DevKit V1 (ESP32-WROOM-32) | 2 | Vi điều khiển, có bộ CAN (TWAI) |
| Module SN65HVD230 (3,3 V) | 2 | Transceiver CAN |
| DS18B20 (đầu dò chống nước) | 1 | Cảm biến nhiệt độ |
| OLED 0,96" I2C SSD1306 128×64 | 1 | Hiển thị |
| Còi 5 V loại active | 1 | Báo động |
| Transistor NPN S8050 / 2N2222 | 1 | Lái còi |
| LED 5 mm | 1 | Đèn cảnh báo |
| Module rơ-le 1 kênh 5 V (có opto, kích được bằng 3,3 V) | 1 | Ngắt tải thử, dùng tiếp điểm thường hở NO |
| Tải thử (LED công suất nhỏ hoặc quạt 5 V) | 1 | Thể hiện tải bị ngắt |
| Biến trở 10 kΩ | 1 | Giả lập điện áp pin 0–5 V |
| Điện trở 10 kΩ ×2, 4,7 kΩ, 1 kΩ, 330 Ω | | Chia áp, kéo lên DS18B20, chân B transistor, LED |
| Điện trở 120 Ω | 2 | Trở đầu cuối CAN (nhiều module đã gắn sẵn) |
| Breadboard, dây cắm, 2 cáp USB | | Lắp mạch, nạp code |

## Nối dây
| Từ | Đến | Ghi chú |
| --- | --- | --- |
| ESP32 GPIO5 | SN65HVD230 TXD | cả 2 board |
| ESP32 GPIO4 | SN65HVD230 RXD | cả 2 board |
| ESP32 3V3, GND | SN65HVD230 VCC, GND | không cấp 5 V |
| CANH, CANL board 1 | CANH, CANL board 2 | dây xoắn đôi, 120 Ω ở hai đầu |
| GND board 1 | GND board 2 | bắt buộc |
| DS18B20 data | GPIO15 | 4,7 kΩ lên 3V3 |
| Biến trở (2 chân ngoài) | 5V (VIN), GND | chân giữa ra 0–5 V |
| Chân giữa → 10 kΩ → điểm giữa → 10 kΩ → GND | điểm giữa → GPIO34 | GPIO34 nhận tối đa 2,5 V |
| OLED SDA, SCL | GPIO21, GPIO22 | VCC 3V3 |
| GPIO2 → 330 Ω → LED → GND | | |
| GPIO25 → 1 kΩ → B (S8050) | E → GND, C → cực âm còi | cực dương còi → 5V |
| GPIO26, GPIO27 | IN của module rơ-le | VCC 5V (VIN), GND; cả 2 chân lái cùng mức, gắn trở kéo xuống 10 kΩ; nếu module kích mức thấp thì đặt `RELAY_ON_LEVEL = LOW` |
| 5V → COM rơ-le, NO → tải thử → GND | | rơ-le nhả = tải tắt (fail-safe) |

## Tài liệu tham khảo
- SN65HVD230: https://www.ti.com/product/SN65HVD230
- DS18B20: datasheet Analog Devices (Maxim)
- ESP32 TWAI: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/twai.html
- ESP32 ADC: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/adc_oneshot.html

## Lưu ý an toàn
Chỉ dùng nguồn điện áp thấp có giới hạn dòng. Không nối GPIO34 thẳng vào điện áp trên 3,3 V. Còi lấy dòng qua transistor, không cấp trực tiếp từ GPIO.
