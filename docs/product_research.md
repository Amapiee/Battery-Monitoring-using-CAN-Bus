# Khảo sát

## BMS trên xe điện làm gì
- Đo điện áp từng cell, dòng điện và nhiệt độ của bộ pin.
- Ước lượng trạng thái sạc (SOC) và sức khỏe pin (SOH).
- Bảo vệ: ngắt khi quá áp, thấp áp, quá dòng, quá nhiệt.
- Cân bằng điện áp giữa các cell.
- Báo dữ liệu cho các bộ điều khiển khác qua CAN.

## Mô hình của nhóm so với BMS thật
| Chức năng | BMS xe điện | Mô hình nhóm |
| --- | --- | --- |
| Đo nhiệt độ | Nhiều điểm | 1 cảm biến DS18B20 |
| Đo điện áp | Từng cell | 1 điểm, qua cầu chia áp |
| Đo dòng, SOC | Có | Chưa (dự kiến INA219) |
| Truyền thông | CAN | CAN 500 kbit/s |
| Cảnh báo | Có | OLED, LED, còi |
| Ngắt tải | Có (contactor) | Chưa |
| Cân bằng cell | Có | Không |

## Lựa chọn linh kiện
| Thành phần | Chọn | Lý do |
| --- | --- | --- |
| Vi điều khiển | ESP32 DevKit V1 | Có sẵn bộ điều khiển CAN (TWAI), rẻ, lập trình bằng Arduino/PlatformIO |
| Transceiver CAN | SN65HVD230 | Chạy 3,3 V, nối thẳng với ESP32 |
| Cảm biến nhiệt | DS18B20 | Số, chỉ 1 dây dữ liệu, dải −55…125 °C |
| Hiển thị | OLED SSD1306 I2C | 2 dây, thư viện Adafruit sẵn có |
