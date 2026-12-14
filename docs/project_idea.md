# Ý tưởng dự án

## Bài toán
Pin xe điện có thể quá nhiệt, quá áp hoặc nóng lên rất nhanh trước khi hỏng. Xe điện dùng hệ thống quản lý pin (BMS) đo liên tục các thông số và báo cho người lái. Các bộ điều khiển trên xe trao đổi dữ liệu qua **CAN bus**, chuẩn truyền thông chống nhiễu dùng trong ô tô.

## Ý tưởng
Làm một mô hình thu nhỏ gồm 2 vi điều khiển ESP32 nối với nhau qua CAN:
- **Node cảm biến** đặt cạnh "pin": đo nhiệt độ và điện áp, gửi đi định kỳ.
- **Node giám sát** đóng vai bảng đồng hồ: nhận dữ liệu, phát hiện bất thường, hiển thị và báo động.

## Kiến thức môn học được dùng
| Kiến thức | Dùng ở đâu |
| --- | --- |
| GPIO | LED, còi |
| ADC | Đo điện áp qua cầu chia áp |
| I2C | Màn hình OLED |
| OneWire | Cảm biến DS18B20 |
| CAN | Truyền dữ liệu giữa 2 node |
| Timer / millis | Chu kỳ lấy mẫu 100 ms, hiển thị 250 ms, timeout 300 ms |
| MISRA C | Quy tắc viết code an toàn |
| Git | Quản lý mã nguồn của nhóm |

## Phạm vi
Mô hình điện áp thấp để học tập. Không đo từng cell, không cân bằng cell, không ngắt tải. Các phần mở rộng được ghi trong [requirements.md](requirements.md).
