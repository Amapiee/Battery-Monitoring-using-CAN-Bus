# Yêu cầu hệ thống

Nguồn: slide "Yêu cầu & đặc tả kỹ thuật" và "Đặc tả mục tiêu của nhóm theo EMUS G1".

## Yêu cầu chức năng
| Mã | Mức | Yêu cầu | Trạng thái |
| --- | --- | --- | --- |
| F1 | Must | Đo điện áp (ADC + chia áp) và nhiệt độ (DS18B20) | Đã làm |
| F2 | Must | Gửi dữ liệu qua CAN từ node đo sang node giám sát mỗi 20 ms, heartbeat 50 ms | Đã làm |
| F3 | Must | Phát hiện quá áp > 4,25 V, thấp áp < 2,80 V, quá nhiệt > 60 °C sau 2 khung liên tiếp | Đã làm |
| F4 | Must | Đóng lại sau 50 khung hợp lệ liên tiếp với 3,00 < U < 4,15 V và T < 55 °C | Đã làm |
| F5 | Must | Phát hiện mất bản tin > 100 ms, mất heartbeat, cảm biến lỗi | Đã làm |
| F6 | Must | Cảnh báo bằng OLED, LED, còi; nhả rơ-le thường hở để ngắt tải thử | Đã làm (chờ lắp phần cứng) |
| F7 | Must | Node giám sát gửi trạng thái/lỗi 0x102 mỗi 50 ms và ngay khi đổi | Đã làm |
| F8 | Should | Đo dòng sạc/xả | Chưa làm |
| F9 | Could | Ước tính SOC, cân bằng cell | Hướng mở rộng |

## Yêu cầu phi chức năng
| Mã | Yêu cầu | Cách kiểm |
| --- | --- | --- |
| N1 | Ngắt tải ≤ 100 ms từ lúc vượt ngưỡng | Logic Analyzer: khung CAN và chân rơ-le |
| N2 | Sai số nhiệt độ ±1 °C sau hiệu chuẩn | So với nhiệt kế tham chiếu |
| N3 | Chạy ổn định liên tục ≥ 2 giờ | Chạy thử, ghi log |
| N4 | Watchdog chống treo phần mềm | Đã bật, 1 s |
| N5 | Code chia module, theo MISRA C:2012 (phần áp dụng cho C++) | Review, `test/host/run_tests.sh` |
| N6 | Không cấp phát động, không `delay()` trong `loop()` | Review |
