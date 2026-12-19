# Battery Monitoring using CAN Bus (Mini BMS)

[![CI](https://github.com/Amapiee/Battery-Monitoring-using-CAN-Bus/actions/workflows/ci.yml/badge.svg)](https://github.com/Amapiee/Battery-Monitoring-using-CAN-Bus/actions/workflows/ci.yml)

Đây là đồ án môn **Hệ thống nhúng và Môi trường phát triển** của Nhóm 6 (lớp ET-E9). Nhóm làm mô hình thu nhỏ hệ thống giám sát pin (Mini BMS) gồm 2 board ESP32 nói chuyện với nhau qua **CAN bus**:
- **Node đo (Sensor Node):** đo điện áp và nhiệt độ rồi gửi sang CAN.
- **Node giám sát (Monitor Node):** nhận dữ liệu, so ngưỡng, hiển thị lên OLED, bật LED/còi và **nhả rơ-le để ngắt tải thử** khi có lỗi.

Ý tưởng chia 2 node tham khảo từ **EMUS G1 BMS** (node đo giống CCGM, node giám sát giống G1 Control Unit). Bản hiện tại dùng biến trở để giả lập 1 cell pin Li-ion, mục đích chính là làm cho chạy ổn phần truyền thông CAN và logic ngắt tải an toàn. Phần đo dòng (ACS712/INA219) và IC đo nhiều cell nhóm chưa làm ở bản này.

## Thành viên

| Họ và tên | MSSV |
| --- | --- |
| Trần Nhật Huy (trưởng nhóm) | 202414917 |
| Đặng Quang Minh | 202414935 |
| Phan Hoài Anh | 202414885 |
| Nghiêm Thị Thanh Hường | 202414915 |

Quy ước làm việc: [CONTRIBUTING.md](CONTRIBUTING.md) · Lịch sử thay đổi: [CHANGELOG.md](CHANGELOG.md)

## Tài liệu

- Thiết kế hệ thống: [docs/system_design.md](docs/system_design.md)
- Yêu cầu & đặc tả: [docs/requirements.md](docs/requirements.md)
- Khảo sát sản phẩm: [docs/product_research.md](docs/product_research.md)
- Linh kiện & sơ đồ nối dây: [hardware/datasheet.md](hardware/datasheet.md)

## Giao thức CAN

Dùng CAN 2.0A (ID 11-bit), tốc độ 500 kbit/s, dữ liệu sắp xếp theo little-endian.

| ID | Chiều gửi | Chu kỳ | DLC | Nội dung byte dữ liệu |
| --- | --- | --- | --- | --- |
| `0x101` | Node đo → Giám sát | 20 ms (50 khung/s) | 5 | `[0–1]` điện áp mV (`uint16`) · `[2–3]` nhiệt độ × 0,01 °C (`int16`, `0x7FFF` là lỗi cảm biến) · `[4]` bộ đếm khung |
| `0x102` | Giám sát → Bus | 50 ms (20 khung/s) hoặc gửi ngay khi đổi lỗi | 4 | `[0]` mức (0 OK, 1 WARNING, 2 TRIP) · `[1]` bitmask lỗi · `[2]` rơ-le (1 = đóng) · `[3]` bộ đếm |
| `0x103` | Node đo → Giám sát | 50 ms (20 khung/s) | 2 | `[0]` bộ đếm heartbeat · `[1]` bit0 = có nhận được DS18B20 hay không |

Thông số bit timing (dùng cấu hình sẵn `TWAI_TIMING_CONFIG_500KBITS` của ESP-IDF, clock APB 80 MHz): BRP = 8 → Tq = 100 ns; 1 bit = 1 + 15 + 4 = 20 Tq = 2 µs (500 kbit/s), điểm lấy mẫu ở 16/20 = 80%.

## Ngưỡng bảo vệ và cảnh báo

Bộ ngưỡng dưới đây áp dụng cho **1 cell pin Li-ion (NMC)** giả lập. Tất cả hằng số và chân cắm đều gom trong [`include/config.h`](include/config.h).

### 1. Mức TRIP (Nhả rơ-le ngắt tải, sáng LED, kêu còi)

| Lỗi | Điều kiện ngắt tải | Điều kiện đóng lại |
| --- | --- | --- |
| Quá áp | `U > 4,25 V` trong **2 khung liên tiếp** (40 ms) | **50 khung liên tiếp** (~1 s) nằm trong vùng an toàn (`3,20 V < U < 4,15 V` và `5 °C < T < 55 °C`) |
| Thấp áp | `U < 3,00 V` trong **2 khung liên tiếp** | như trên |
| Quá nhiệt | `T > 60 °C` trong **2 khung liên tiếp** | như trên |
| Nhiệt độ thấp | `T < 0 °C` trong **2 khung liên tiếp** | như trên |
| Mất kết nối CAN | Mất `0x101` **5 khung liên tiếp** (> 100 ms), mất heartbeat `0x103` **3 khung liên tiếp** (> 150 ms), hoặc bộ đếm khung đứng yên | Có khung mới hợp lệ (nếu dính kèm lỗi ngưỡng thì vẫn phải chờ đủ 50 khung) |
| Lỗi cảm biến nhiệt | Nhận mã `0x7FFF` từ node đo | Nhận lại nhiệt độ bình thường |

### 2. Mức WARNING (Chỉ nháy LED cảnh báo sớm, chưa ngắt tải)

| Cảnh báo | Bật khi | Tắt khi |
| --- | --- | --- |
| Nhiệt độ cao | `T > 50 °C` | `T < 48 °C` |
| Nhiệt tăng nhanh | `dT/dt > 1,0 °C/s` (tính trên cửa sổ 2 s) | `dT/dt < 0,5 °C/s` |

Một vài lưu ý về an toàn mạch:
- Rơ-le dùng tiếp điểm thường hở (NO) nên khi mất nguồn hoặc ESP32 đang khởi động lại thì tải tự ngắt. Cả 2 chân `GPIO26` và `GPIO27` đều được kéo về mức nhả trước khi bật `OUTPUT`.
- Thời gian xử lý phần mềm là 2 khung × 20 ms = 40 ms, cộng thêm độ trễ cơ khí của rơ-le vẫn nằm dưới mục tiêu 100 ms (riêng nhiệt độ thì bị giới hạn thêm bởi thời gian đọc 750 ms của cảm biến DS18B20 12-bit).
- Cả 2 node đều bật **Watchdog 1 s**, nếu `loop()` bị treo quá 1 giây thì chip tự reset.

## Cấu trúc thư mục

```text
platformio.ini           Cấu hình build PlatformIO (sensor_node, monitor_node, native)
include/                 File header dùng chung và cấu hình chân/ngưỡng (config.h)
src/
  main.cpp               Chọn chạy node đo hoặc node giám sát theo cờ build
  sensor/                Đọc DS18B20 (không chặn) + đọc ADC trung bình 16 mẫu
  can_bus/               Driver TWAI (CAN trên ESP32)
  protocol/              Đóng gói và giải mã khung 0x101 / 0x102 / 0x103
  monitoring/            Logic kiểm tra ngưỡng, đếm 2/50 khung, timeout, rơ-le
  diagnostics/           Lưu cờ lỗi dạng bitmask
  display/               Hiển thị OLED SSD1306 qua I2C 400 kHz
  alert/                 Điều khiển LED và còi
  relay/                 Điều khiển rơ-le ngắt tải (GPIO26/27)
  watchdog/              Task watchdog 1 s
docs/                    Báo cáo ý tưởng, yêu cầu, thiết kế, khảo sát, MISRA_NOTES.md
hardware/                Danh sách linh kiện và sơ đồ nối dây
test/                    Kết quả test + bộ mock (mocks/) và unit test (test_bms/)
.github/workflows/ci.yml Tự động chạy unit test và build thử 2 firmware khi push

Nạp code cho node đo: pio run -e sensor_node -t upload

Nạp code cho node giám sát: pio run -e monitor_node -t upload

Mở Serial Monitor để xem log: pio device monitor -b 115200 (node đo in TX | ..., node giám sát in RX | ...).

Chạy Unit Test thẳng trên máy tính (không cần cắm mạch): pio test -e native (gồm 33 test case giả lập CAN, GPIO, OLED và Watchdog).

Chuẩn code
Nhóm viết bằng C++/Arduino nhưng áp dụng các quy tắc dùng chung của MISRA C:2012 (không dùng delay() trong loop(), không cấp phát động new/malloc, hằng số để hết trong config.h). Chi tiết các quy tắc áp dụng và ngoại lệ xem ở docs/MISRA_NOTES.md.