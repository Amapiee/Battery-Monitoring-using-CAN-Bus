# Battery Monitoring using CAN Bus (Mini BMS)

[![CI](https://github.com/Amapiee/Battery-Monitoring-using-CAN-Bus/actions/workflows/ci.yml/badge.svg)](https://github.com/Amapiee/Battery-Monitoring-using-CAN-Bus/actions/workflows/ci.yml)

Hệ thống giám sát thông số pin và cảnh báo an toàn trên xe điện, làm ở dạng mô hình thu nhỏ: một node ESP32 đo điện áp và nhiệt độ, gửi qua **CAN bus** sang node ESP32 thứ hai để kiểm tra ngưỡng, cảnh báo và **ngắt tải thử bằng rơ-le**. Kiến trúc tham chiếu **EMUS G1 BMS**: node đo đóng vai mô-đun đo CCGM, node giám sát đóng vai G1 Control Unit.

Bài tập lớn môn **Hệ thống nhúng và Môi trường phát triển**, lớp ET-E9, Nhóm 6.

> Đây là mô hình học tập điện áp thấp, **không phải BMS thật**. Không nối vào pin xe hay bộ pin điện áp cao.

## Thành viên

| Thành viên | MSSV | Vai trò | Phụ trách |
| --- | --- | --- | --- |
| Trần Nhật Huy (trưởng nhóm) | 202414917 | CAN Bus & Communication | Cấu hình TWAI, transceiver, khung/ID CAN, truyền nhận giữa 2 ESP32 |
| Đặng Quang Minh | 202414935 | Hardware & Sensor | Kết nối ESP32, cảm biến nhiệt, đo điện áp, OLED, LED/còi; kiểm tra mạch và nguồn |
| Phan Hoài Anh | 202414885 | Monitoring & Firmware | Logic giám sát, ngưỡng, lỗi cảm biến, timeout CAN, trạng thái cảnh báo |
| Nghiêm Thị Thanh Hường | 202414915 | Integration, Testing & Documentation | Cấu trúc project, tích hợp code, kiểm thử, sơ đồ khối, flowchart, báo cáo |

Quy ước làm việc: [CONTRIBUTING.md](CONTRIBUTING.md) · Lịch sử thay đổi: [CHANGELOG.md](CHANGELOG.md)

## Hệ thống

```
 Node đo (ESP32 #1, vai CCGM)                  Node giám sát (ESP32 #2, vai G1)
 ┌────────────────────────┐                    ┌─────────────────────────┐
 │ DS18B20  ──► GPIO15    │                    │ GPIO21/22 ──► OLED      │
 │ Chia áp  ──► GPIO34    │                    │ GPIO2     ──► LED       │
 │ (ADC)                  │                    │ GPIO25    ──► Còi       │
 │                        │                    │ GPIO26    ──► Rơ-le NO  │──► tải thử
 │ GPIO5/4 ◄─► SN65HVD230 │══ CANH / CANL ═════│ SN65HVD230 ◄─► GPIO5/4  │
 └────────────────────────┘  500 kbps, 120 Ω   └─────────────────────────┘
                             ở hai đầu bus
```

Chi tiết: [docs/system_design.md](docs/system_design.md) · Yêu cầu: [docs/requirements.md](docs/requirements.md) · Khảo sát: [docs/product_research.md](docs/product_research.md) · Linh kiện và nối dây: [hardware/datasheet.md](hardware/datasheet.md)

## Giao thức CAN

CAN 2.0A (ID 11 bit), 500 kbit/s, dữ liệu little-endian.

| ID | Hướng | Chu kỳ | DLC | Nội dung |
| --- | --- | --- | --- | --- |
| `0x101` | Node đo → giám sát | 20 ms | 5 | [0–1] điện áp mV (`uint16`) · [2–3] nhiệt độ 0,01 °C (`int16`, `0x7FFF` = cảm biến lỗi) · [4] bộ đếm |
| `0x102` | Giám sát → bus | 50 ms và ngay khi lỗi đổi | 4 | [0] mức (0 OK, 1 WARNING, 2 TRIP) · [1] mặt nạ lỗi · [2] rơ-le (1 = đóng) · [3] bộ đếm |
| `0x103` | Node đo → giám sát | 50 ms | 2 | [0] bộ đếm heartbeat · [1] bit0 = có cảm biến nhiệt |

Bit timing (ESP-IDF `TWAI_TIMING_CONFIG_500KBITS`, APB 80 MHz): BRP = 8 → Tq = 8 / 80 MHz = 100 ns; một bit = 1 + 15 + 4 = 20 Tq = 2 µs → 500 kbit/s; điểm lấy mẫu = 16/20 = 80 %.

## Bảo vệ và cảnh báo

| Điều kiện | Ngắt tải khi | Đóng lại khi |
| --- | --- | --- |
| Quá áp | U > 4,25 V, **2 khung liên tiếp** | **50 khung liên tiếp** có 3,00 V < U < 4,15 V và T < 55 °C |
| Thấp áp | U < 2,80 V, 2 khung liên tiếp | như trên |
| Quá nhiệt | T > 60 °C, 2 khung liên tiếp | như trên |
| Mất CAN | không có khung dữ liệu mới > 100 ms, hoặc mất heartbeat > 150 ms, hoặc bộ đếm không đổi | có khung mới (các lỗi ngưỡng vẫn cần 50 khung) |
| Cảm biến nhiệt lỗi | nhận `0x7FFF` | nhận giá trị hợp lệ |
| Nhiệt tăng nhanh | ≥ 0,5 °C/s | ≤ 0,3 °C/s |
| Cảnh báo sớm (không ngắt) | T ≥ 50 °C: LED nhấp nháy | T ≤ 48 °C |

- Có lỗi bất kỳ: LED sáng, còi kêu, **rơ-le nhả** (fail-safe: mất nguồn hay khởi động lại cũng là nhả).
- Thời gian phản ứng lý thuyết: 2 khung × 20 ms = 40 ms < mục tiêu 100 ms.
- **Watchdog** 1 s trên cả 2 node: `loop()` treo thì ESP32 tự khởi động lại.
- Ngưỡng nằm trong [`minibms/include/config.h`](minibms/include/config.h).

## Cấu trúc thư mục

```
minibms/                 Firmware (PlatformIO, Arduino, ESP32)
  include/config.h       Chân, ngưỡng, chu kỳ
  src/main.cpp           Chọn node theo NODE_SENSOR / NODE_MONITOR
  src/sensor/            DS18B20 + ADC
  src/can_bus/           Driver TWAI (CAN của ESP32)
  src/protocol/          Mã hóa/giải mã khung
  src/monitoring/        Logic node giám sát (2/50 khung, timeout, rơ-le)
  src/diagnostics/       Cờ lỗi
  src/display/           OLED SSD1306
  src/alert/             LED, còi, rơ-le
  src/watchdog/          Task watchdog
  docs/MISRA_NOTES.md    Quy tắc MISRA C:2012 đã áp dụng
docs/                    Ý tưởng, yêu cầu, thiết kế, khảo sát
hardware/                Linh kiện, sơ đồ nối dây
test/                    Kết quả kiểm thử; test/host = test logic chạy trên máy tính
.github/                 CI, mẫu Issue và Pull Request
```

## Build, nạp, kiểm thử

1. Cài VS Code và extension **PlatformIO IDE**, mở thư mục `minibms/`.
2. Nạp node đo: `pio run -e sensor_node -t upload`
3. Nạp node giám sát: `pio run -e monitor_node -t upload`
4. Xem log: `pio device monitor -b 115200` (node đo in `TX | ...`, node giám sát in `RX | ...`).
5. Test logic trên máy tính (cần `g++`): `bash test/host/run_tests.sh`

Mỗi lần push, GitHub Actions tự chạy test logic và build cả 2 firmware (tab **Actions**).

## Chuẩn lập trình

MISRA C:2012 cho các quy tắc dùng chung được giữa C và C++ (code viết bằng C++/Arduino). Danh sách quy tắc và ngoại lệ: [minibms/docs/MISRA_NOTES.md](minibms/docs/MISRA_NOTES.md).

## Tiến độ (08/12/2026)

- [x] Khung dự án PlatformIO, 2 cấu hình build
- [x] Đọc DS18B20 và điện áp qua ADC
- [x] Giao thức CAN 0x101 / 0x102 / 0x103 theo đặc tả nhóm
- [x] Ngưỡng quá áp, thấp áp, quá nhiệt; xác nhận 2 khung, phục hồi 50 khung
- [x] Timeout CAN 100 ms, heartbeat, phát hiện bộ đếm đứng
- [x] Rơ-le fail-safe, OLED, LED, còi, watchdog
- [x] Áp dụng MISRA C:2012; test logic 23 trường hợp; CI
- [ ] Lắp phần cứng và chạy thử trên 2 board
- [ ] Hiệu chuẩn điện áp và nhiệt độ (mục tiêu ±1 °C)
- [ ] Đo thời gian ngắt thực tế bằng Logic Analyzer (mục tiêu ≤ 100 ms)
- [ ] Chạy liên tục ≥ 2 giờ
- [ ] Mở rộng: đo dòng (INA219), SOC
- [ ] Báo cáo, slide
