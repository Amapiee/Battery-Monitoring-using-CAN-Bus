# Firmware Mini BMS – bản bổ sung của Phan Hoài Anh

Bản firmware độc lập cho 2 node ESP32 (TWAI + SN65HVD230, 500 kbit/s). Thư mục này **không thay đổi** code hiện có của nhóm; nhóm có thể so sánh, chọn phần dùng được rồi gộp sau.

| Thư mục | Nội dung |
|---|---|
| `minibms/` | Project PlatformIO: `sensor_node` (node đo) và `monitor_node` (node giám sát) |
| `minibms/include/config.h` | Chân, ngưỡng, chu kỳ, hướng dẫn hiệu chuẩn điện áp |
| `minibms/src/monitoring/monitor_logic.c` | Logic bảo vệ (C thuần): xác nhận 2 khung, phục hồi 50 khung, timeout CAN, heartbeat, bộ đếm đứng, tốc độ tăng nhiệt |
| `minibms/docs/MISRA_NOTES.md` | Phạm vi áp dụng MISRA C:2012, quy tắc và ngoại lệ |
| `test/host/` | 38 test logic chạy trên máy tính (gcc + ASan/UBSan) |
| `test/sim/` | Mô phỏng cả hệ thống bằng code firmware: thời gian ngắt, đứt CAN, rút cảm biến, nhiệt tăng nhanh |

## Chạy

```bash
# Build và nạp (mở thư mục firmware-hoaianh/minibms bằng VS Code + PlatformIO)
pio run -e sensor_node  -t upload
pio run -e monitor_node -t upload

# Test và mô phỏng trên máy tính (cần gcc)
bash firmware-hoaianh/test/host/run_tests.sh
bash firmware-hoaianh/test/sim/run_sim.sh
```

CI riêng: `.github/workflows/ci-firmware-hoaianh.yml`, chỉ chạy khi thư mục này thay đổi.
