# Lịch sử thay đổi

## [Chưa phát hành] — gộp nhánh `main` + `NTTH303-ban_sua-1`
### Hợp nhất
- Đưa mã nguồn PlatformIO ra thư mục gốc (`include/`, `src/`, `platformio.ini`), bỏ thư mục `minibms/` lồng nhau và file build thừa (`.pio/`, `.vscode/`).
- Tách module `Relay` (`GPIO26/27`, chống xung đóng khi khởi động), cấu hình I2C OLED 400 kHz, ghim `espressif32 @ 6.9.0` trong `platformio.ini`, CI `.github/workflows/ci.yml`.
- Giữ đặc tả EMUS G1 (`0x101`/`0x102`/`0x103`), ngưỡng 4,25 / 2,80 V và 60 °C, xác nhận 2 khung, phục hồi 50 khung, timeout 100 ms, heartbeat 150 ms, chống đứng bộ đếm, hysteresis và chuẩn MISRA C:2012.
- Hợp nhất unit test về bộ Unity `pio test -e native` (33 test case trong `test/test_bms/`) và bỏ `test/host/` trùng lặp.

### Sửa
- Không dùng nhiệt độ/điện áp cũ để báo lỗi khi mất CAN; OLED hiện `--`.
- Sửa lỗi biên dịch tiềm ẩn (narrowing) khi tạo khung heartbeat.
- Bỏ thư mục build `.pio` khỏi Git.
- Không báo mất CAN trong 2 s đầu sau khởi động; node cảm biến đọc nhiệt độ thật ngay khi khởi động và không chặn `loop()` khi tìm lại cảm biến.
- Thêm hysteresis cho mọi ngưỡng cảnh báo.
- Làm tròn khi đổi nhiệt độ/điện áp sang số nguyên.
### Thêm
- Làm firmware khớp đặc tả nhóm (EMUS G1): ngưỡng 4,25 / 2,80 V và 60 °C, xác nhận 2 khung, phục hồi 50 khung, timeout CAN 100 ms.
- Giao thức mới: `0x101` dữ liệu 20 ms (có bộ đếm), `0x102` trạng thái 50 ms, `0x103` heartbeat 50 ms (thay `0x100`/`0x101` cũ).
- Rơ-le thường hở fail-safe (GPIO26/27), watchdog 1 s, phát hiện thấp áp và node đo bị treo.
- Unit test trên máy tính (`pio test -e native`, 33 trường hợp) và GitHub Actions CI.
- Áp dụng MISRA C:2012, ghi chú tại `docs/MISRA_NOTES.md`.
- README, tài liệu `docs/`, `hardware/`, `test/`, quy ước làm việc nhóm.

## 02/12/2026 — `076ac9a`
- Tách logic node giám sát ra module `monitoring`; DS18B20 không chặn CPU; tính tốc độ tăng nhiệt; tự phục hồi CAN bus-off; OLED, LED, còi.

## 25/11/2026 — khởi tạo
- Khung dự án PlatformIO cho 2 node ESP32, giao thức CAN `0x100`/`0x101`.
