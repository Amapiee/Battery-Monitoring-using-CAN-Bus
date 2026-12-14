# Kiểm thử

## 1. Test logic trên máy tính (08/12/2026)
Logic node giám sát chạy trên máy tính với khung CAN và `millis()` giả lập; biên dịch cả 2 node bằng `g++ -Wall -Wextra -Wpedantic -Wconversion` không lỗi, không cảnh báo.

Chạy: `bash test/host/run_tests.sh` (cũng chạy tự động trên GitHub Actions). Kết quả: **23/23 đạt**.

| # | Kịch bản | Kết quả |
| --- | --- | --- |
| 1 | Khởi động: rơ-le nhả | Đạt |
| 2 | 1,5 s đầu chưa có khung: chưa báo mất CAN | Đạt |
| 3 | Sau 2 s không có khung: mất CAN, rơ-le nhả | Đạt |
| 4 | 3,70 V / 25 °C: bình thường, rơ-le đóng | Đạt |
| 5 | 4,30 V một khung: chưa ngắt | Đạt |
| 6 | 4,30 V hai khung: quá áp, ngắt tải | Đạt |
| 7 | 49 khung an toàn: vẫn ngắt | Đạt |
| 8 | Khung an toàn thứ 50: đóng lại | Đạt |
| 9 | 4,20 V sau khi ngắt: không đóng lại | Đạt |
| 10 | Về 3,70 V đủ 50 khung: đóng lại | Đạt |
| 11 | 2,70 V hai khung: thấp áp | Đạt |
| 12 | Thấp áp phục hồi sau 50 khung | Đạt |
| 13 | 61 °C hai khung: quá nhiệt | Đạt |
| 14 | 57 °C: giữ ngắt | Đạt |
| 15 | Về 25 °C: hết lỗi | Đạt |
| 16 | Ngừng gửi 90 ms: chưa timeout | Đạt |
| 17 | Ngừng gửi > 100 ms: mất CAN, nhả rơ-le | Đạt |
| 18 | Bộ đếm không đổi (node đo treo): coi như mất dữ liệu | Đạt |
| 19 | Nhận `0x7FFF`: lỗi cảm biến, nhả rơ-le | Đạt |
| 20 | Mất heartbeat > 150 ms: mất CAN | Đạt |
| 21 | Gửi khung trạng thái `0x102` | Đạt |
| 22 | Mã hóa/giải mã `int16` âm | Đạt |
| 23 | Little-endian: byte thấp trước | Đạt |

Ngoài ra, cả 2 node biên dịch với `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror` không lỗi.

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
