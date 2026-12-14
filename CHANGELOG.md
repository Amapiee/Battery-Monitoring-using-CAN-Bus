# Lịch sử thay đổi

## [Chưa phát hành] — nhánh `fix/logic-misra`
### Sửa
- Không dùng nhiệt độ/điện áp cũ để báo lỗi khi mất CAN; OLED hiện `--`.
- Sửa lỗi biên dịch tiềm ẩn (narrowing) khi tạo khung heartbeat.
- Bỏ thư mục build `minibms/.pio` khỏi Git.
- Không báo mất CAN trong 2 s đầu sau khởi động; node cảm biến đọc nhiệt độ thật ngay khi khởi động.
- Thêm hysteresis cho mọi ngưỡng cảnh báo.
- Làm tròn khi đổi nhiệt độ/điện áp sang số nguyên.
### Thêm
- Làm firmware khớp đặc tả nhóm (EMUS G1): ngưỡng 4,25 / 2,80 V và 60 °C, xác nhận 2 khung, phục hồi 50 khung, timeout CAN 100 ms.
- Giao thức mới: `0x101` dữ liệu 20 ms (có bộ đếm), `0x102` trạng thái 50 ms, `0x103` heartbeat 50 ms (thay `0x100`/`0x101` cũ).
- Rơ-le thường hở fail-safe (GPIO26), watchdog 1 s, phát hiện thấp áp và node đo bị treo.
- Test logic trên máy tính (`test/host`, 23 trường hợp) và GitHub Actions build 2 firmware.
- Áp dụng MISRA C:2012, ghi chú tại `minibms/docs/MISRA_NOTES.md`.
- README, tài liệu `docs/`, `hardware/`, `test/`, quy ước làm việc nhóm.

## 02/12/2026 — `076ac9a`
- Tách logic node giám sát ra module `monitoring`; DS18B20 không chặn CPU; tính tốc độ tăng nhiệt; tự phục hồi CAN bus-off; OLED, LED, còi.

## 25/11/2026 — khởi tạo
- Khung dự án PlatformIO cho 2 node ESP32, giao thức CAN `0x100`/`0x101`.
