# Ghi chú MISRA C:2012

## Phạm vi áp dụng

Dự án chia code thành 2 lớp:

| Lớp | File | Ngôn ngữ | Mức áp dụng MISRA |
|---|---|---|---|
| Logic thuần (quyết định an toàn) | `protocol/protocol.c`, `monitoring/monitor_logic.c`, `diagnostics/diag.c`, `sensor/sensor_conv.c` | C99 | Áp dụng MISRA C:2012, kiểm tra bằng cppcheck + gcc `-Wconversion -Wsign-conversion` |
| Lớp phần cứng (Arduino) | `main.cpp`, `can_bus/`, `sensor/sensor.cpp`, `display/`, `alert/`, `watchdog/` | C++ (Arduino) | Áp dụng các quy tắc dùng chung được giữa C và C++ (bảng dưới); không tuyên bố tuân thủ đầy đủ |
| Thư viện bên thứ ba | Arduino core, ESP-IDF, OneWire, DallasTemperature, Adafruit SSD1306/GFX | C/C++ | Ngoài phạm vi |

Lý do tách: MISRA C:2012 là chuẩn cho ngôn ngữ C. Với C++ thì chuẩn tương ứng là MISRA C++:2023.
Vì vậy toàn bộ logic quyết định ngắt tải được viết bằng C thuần để có thể áp dụng và kiểm tra MISRA C thật sự,
đồng thời chạy test được trên máy tính.

## Quy tắc đã áp dụng

| Quy tắc | Nội dung | Cách thực hiện trong code |
|---|---|---|
| Dir 4.6 | Dùng kiểu có kích thước cố định | `uint8_t/uint16_t/int16_t/uint32_t` thay cho `int`, `long` |
| Rule 7.2 | Hằng không dấu có hậu tố `u` | `4250u`, `0xFFu`, `CFG_*_MS` |
| Rule 10.1, 10.3, 10.4 | Không trộn kiểu cơ bản ngầm định | Ép kiểu tường minh; gcc `-Wconversion -Wsign-conversion -Werror` trong test |
| Rule 10.8 | Không ép kiểu biểu thức phức hợp sang kiểu rộng hơn | Tính trên `int32_t`/`uint64_t` trước rồi mới thu hẹp |
| Rule 12.2 | Phép dịch trong khoảng độ rộng kiểu | `(uint16_t)(v >> 8u)` |
| Rule 13.5 | Vế phải `&&`/`\|\|` không có hiệu ứng phụ | Mọi điều kiện chỉ đọc biến |
| Rule 14.4 | Điều kiện `if` có kiểu bool | `(x & BIT) != 0u` thay cho `if (x & BIT)` |
| Rule 15.6 | Thân `if/else/for/while` luôn có `{}` | Toàn bộ code logic |
| Rule 15.7 | `if … else if` kết thúc bằng `else` | Có `else { /* ghi chú */ }` |
| Rule 16.4 | Mỗi `switch` có `default` | `diag_level_str`, `alert_update`, `can_state_str` |
| Rule 17.7 | Giá trị trả về được dùng hoặc ép `(void)` | `(void)twai_clear_transmit_queue()` |
| Rule 21.3 | Không dùng `malloc/free` | Không cấp phát động trong code của nhóm |
| Rule 21.6 | Không dùng stdio | Logic thuần không dùng `printf`; `diag_faults_to_str` tự ghép chuỗi |
| Không "số ma thuật" | | Mọi ngưỡng, chu kỳ, chân nằm trong `include/config.h` |

Ngoài ra (không phải quy tắc MISRA nhưng cùng tinh thần):

- So sánh thời gian bằng phép trừ không dấu `(uint32_t)(now - last) > timeout`, đúng cả khi `millis()` tràn số.
- Chuyển `int16_t ↔ uint16_t` trong `protocol.c` bằng phép tính tường minh, không dựa vào hành vi phụ thuộc trình biên dịch.
- Bộ đếm có bão hòa (`sat_inc_u8`) để không quay vòng ngoài ý muốn.

## Ngoại lệ (deviation)

| # | Quy tắc | Vị trí | Lý do |
|---|---|---|---|
| D1 | Rule 21.6 (stdio) | `main.cpp`, `display.cpp` dùng `snprintf`, `Serial.printf` | Chỉ để log/hiển thị, không ảnh hưởng quyết định ngắt tải |
| D2 | Rule 21.3 (cấp phát động) | Thư viện Adafruit SSD1306 cấp phát bộ đệm màn hình bằng `malloc` một lần trong `begin()` | Chỉ cấp phát một lần lúc khởi động; nếu lỗi thì hệ thống vẫn chạy, chỉ mất hiển thị |
| D3 | Rule 15.5 (một điểm thoát) – advisory | Một số hàm trả về sớm khi gặp con trỏ `NULL` | Giúp code dễ đọc hơn; mọi nhánh đều đã được test |
| D4 | Ngôn ngữ C++ | Lớp phần cứng dùng C++/Arduino | Bắt buộc theo framework; logic an toàn đã tách sang C thuần |

## Cách kiểm tra

```bash
# Test + cờ cảnh báo chuyển đổi kiểu (MISRA chương 10)
bash test/host/run_tests.sh

# Phân tích tĩnh (giống CI)
cppcheck --std=c99 --language=c --enable=warning,portability \
  -I minibms/include -I minibms/src \
  minibms/src/protocol/protocol.c minibms/src/diagnostics/diag.c \
  minibms/src/sensor/sensor_conv.c minibms/src/monitoring/monitor_logic.c

# Addon MISRA của cppcheck (cần cppcheck >= 2.x)
cppcheck --addon=misra --std=c99 --language=c -I minibms/include -I minibms/src <các file trên>
```

Addon MISRA của cppcheck chỉ in số hiệu quy tắc vì văn bản quy tắc có bản quyền.
Muốn có nội dung quy tắc, tra trong bản MISRA C:2012 của thư viện trường.
