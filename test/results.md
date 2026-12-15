# Kiểm thử

## 1. Unit test trên máy tính (`pio test -e native`)
Logic giao thức, chẩn đoán lỗi, node giám sát và module rơ-le chạy trên máy tính với CAN, OLED, GPIO, Watchdog và `millis()` giả lập trong `test/mocks/`.

Chạy: `pio test -e native` (cũng chạy tự động trên GitHub Actions cùng với build 2 firmware ESP32). Kết quả: **33/33 đạt**.

| Nhóm test | Số case | Nội dung chính |
| --- | --- | --- |
| `test_protocol` | 4 | Đóng gói/giải mã `uint16`/`int16` little-endian (kể cả số âm), kiểm tra hằng số `0x101`/`0x102`/`0x103` |
| `test_diagnostics` | 4 | Trạng thái ban đầu `NORMAL`, bật/tắt cờ lỗi, `summary()` không thừa khoảng trắng, bỏ qua ID không hợp lệ |
| `test_monitoring` | 24 | Fail-safe khởi động, startup grace 2 s, đáp ứng 40 ms, quá áp (> 4,25 V) / thấp áp (< 2,80 V) / quá nhiệt (> 60 °C) 2 khung, trễ 4,20 V / 2,95 V / 57 °C, phục hồi 50 khung an toàn, cảnh báo sớm 50/48 °C, tốc độ tăng nhiệt ≥ 0,5 / ≤ 0,3 °C/s, lỗi cảm biến `0x7FFF`, timeout CAN 100 ms, mất heartbeat 150 ms, đứng bộ đếm, bỏ qua khung extended/RTR, gửi `0x102`, làm mới OLED 250 ms |
| `test_relay` | 1 | `Relay::begin()` luôn nhả tải trên cả GPIO26/27, `Relay::update()` theo cờ cho phép tải |

## 2. Trên phần cứng (chưa làm)
| # | Kịch bản | Cách làm | Mục tiêu | Kết quả |
| --- | --- | --- | --- | --- |
| H1 | 2 node trao đổi khung | Log `TX`/`RX`, Logic Analyzer trên CANH/CANL | Thấy 0x101 mỗi 20 ms, 0x103 mỗi 50 ms | |
| H2 | Vặn biến trở vượt 4,25 V | Đo từ lúc vượt đến lúc rơ-le nhả | ≤ 100 ms | |
| H3 | Vặn về 3,7 V | Đếm thời gian đóng lại | ≈ 50 × 20 ms = 1 s | |
| H4 | Rút dây CAN | Rơ-le nhả, OLED "CAN:TIMEOUT" | ≤ 100 ms | |
| H5 | Hơ nóng DS18B20 | Cảnh báo 50 °C, ngắt 60 °C | | |
| H6 | Rút DS18B20 | TEMP_ERR, rơ-le nhả | | |
| H7 | So nhiệt độ với nhiệt kế | Sai số sau hiệu chuẩn | ±1 °C | |
| H8 | Chạy liên tục | Ghi log | ≥ 2 giờ không treo | |
