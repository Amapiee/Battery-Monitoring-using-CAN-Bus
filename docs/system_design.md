# Thiết kế hệ thống

## Sơ đồ khối
```
[DS18B20]──OneWire──┐                               ┌──I2C──[OLED]
[Chia áp]───ADC─────┤ ESP32 #1 ──TWAI── SN65HVD230 ═╪═ CAN ═ SN65HVD230 ──TWAI── ESP32 #2 ├──GPIO──[LED]
                    │ (sensor)                      │                         (monitor)    └──GPIO──[Còi]
```

## Phần mềm
Hai node dùng chung một mã nguồn, chọn vai trò lúc build bằng cờ `NODE_SENSOR` hoặc `NODE_MONITOR` (`platformio.ini`).

| Module | Vai trò |
| --- | --- |
| `sensor` | DS18B20 chế độ không chờ (đọc kết quả sau 750 ms), ADC trung bình 16 mẫu |
| `can_bus` | Cài driver TWAI, gửi/nhận khung, tự phục hồi khi bus-off |
| `protocol` | Mã hóa/giải mã số nguyên 16 bit little-endian |
| `monitoring` | Nhận khung, xác nhận 2 khung / phục hồi 50 khung, timeout, heartbeat, rơ-le, khung trạng thái |
| `diagnostics` | Lưu cờ lỗi dạng bitmask, tạo chuỗi tóm tắt không cấp phát động |
| `display` | Vẽ OLED mỗi 250 ms (I2C 400 kHz) |
| `alert` | LED, còi theo mức NONE / WARNING / CRITICAL |
| `relay` | Rơ-le ngắt tải fail-safe (GPIO26/27) |
| `watchdog` | Task watchdog 1 s cho `loop()` |

## Ánh xạ từ EMUS G1
| EMUS G1 | Mô hình nhóm |
| --- | --- |
| CCGM (mô-đun đo cụm cell) | ESP32 #1: đo 1 điện áp giả lập bằng biến trở + DS18B20 |
| G1 Control Unit | ESP32 #2: kiểm tra bản tin, ngưỡng, OLED, LED/còi, rơ-le |
| Contactor | Rơ-le thường hở, ngắt tải thử |

## Luồng node giám sát (mỗi vòng `loop`)
1. Báo watchdog, đọc hết khung CAN trong hàng đợi.
2. Mỗi khung `0x101` mới (bộ đếm đổi): cập nhật U, T, đếm khung vượt ngưỡng và khung an toàn.
3. Lỗi ngưỡng bật khi đếm vượt ≥ 2; tất cả lỗi ngưỡng xóa khi đếm an toàn ≥ 50.
4. Kiểm tra timeout: dữ liệu > 100 ms, heartbeat > 150 ms (chờ 2 s sau khởi động).
5. Cập nhật cờ lỗi → rơ-le chỉ đóng khi có dữ liệu mới và không lỗi → LED/còi.
6. Gửi `0x102` mỗi 50 ms hoặc khi mặt nạ lỗi đổi; mỗi 250 ms vẽ OLED và in log.

```
 khung 0x101 ──► vượt ngưỡng? ──có──► đếm vượt +1 ──► ≥ 2? ──có──► LỖI, nhả rơ-le
                      │không
                      ▼
               trong vùng an toàn? ──có──► đếm an toàn +1 ──► ≥ 50? ──có──► xóa lỗi ngưỡng
                      │không (vùng trễ)
                      ▼
               đếm an toàn = 0
```

## Tốc độ tăng nhiệt
Tính trên cửa sổ 2 s: `dT/dt = (T_mới − T_đầu cửa sổ) / Δt`. Cửa sổ 2 s giúp tránh nhiễu do bước 0,0625 °C của DS18B20. Mất dữ liệu hoặc cảm biến lỗi thì bắt đầu lại cửa sổ.

## Giao thức CAN
Xem bảng trong [README](../README.md#giao-thức-can).
