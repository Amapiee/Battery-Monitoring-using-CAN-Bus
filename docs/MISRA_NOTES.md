# Ghi chú áp dụng MISRA C:2012

## Phạm vi
Dự án viết bằng C++ trên framework Arduino (ESP32). MISRA C:2012 viết cho ngôn ngữ C; chuẩn tương ứng cho C++ là MISRA C++:2023.
Nhóm áp dụng các quy tắc MISRA C:2012 có ý nghĩa như nhau trong C và C++ (theo nội dung môn học). Code của thư viện
(Arduino core, ESP-IDF TWAI, OneWire, DallasTemperature, Adafruit) nằm ngoài phạm vi kiểm tra.

## Các quy tắc đã áp dụng
| Quy tắc | Nội dung | Áp dụng ở |
|---|---|---|
| Rule 7.2 | Hằng số không dấu phải có hậu tố `U` | `config.h`, `protocol.h`, mọi hằng `uint*_t` |
| Rule 10.1 | Toán hạng phải có kiểu bản chất phù hợp (không dịch bit trên `enum`) | `diagnostics.cpp` (`faultBit`) |
| Rule 10.3 / 10.8 | Không gán/ép biểu thức phức hợp sang kiểu khác loại hoặc hẹp hơn một cách ngầm | `protocol.cpp`, `main.cpp` (`voltageToMilliVolts`, `temperatureToCenti`) |
| Rule 10.4 | Hai toán hạng của phép toán số học phải cùng loại kiểu | `monitoring.cpp`, `sensor.cpp`, `alert.cpp` |
| Rule 14.4 | Biểu thức điều kiện phải có kiểu bool | `if (mask != 0U)`, `faults != nullptr` |
| Rule 15.5 (advisory) | Một điểm `return` duy nhất trong hàm | `can_bus.cpp`, `diagnostics.cpp`, `display.cpp`, `sensor.cpp` |
| Rule 15.6 | Thân `if`/`for`/`while` luôn có `{ }` | toàn bộ |
| Rule 15.7 | Chuỗi `if ... else if` kết thúc bằng `else` | toàn bộ |
| Rule 17.7 | Giá trị trả về không dùng thì ép `(void)` | `twai_start`, `twai_initiate_recovery`, `memcpy`, `Serial.println` |
| Rule 18.4 (advisory) | Không dùng `+`/`-` trên con trỏ | `diagnostics.cpp` (`&summaryBuf[len]`) |
| Dir 4.11 | Kiểm tra tham số đầu vào của hàm | `CanBus::send` (con trỏ khác `nullptr`, DLC ≤ 8) |
| Thực hành tốt | Không so sánh `==` / `!=` với số thực; dùng sai số | `temperatureToCenti` (giá trị power-on 85 °C) |

## Các ngoại lệ (deviation) đã ghi nhận
| Quy tắc | Chỗ vi phạm | Lý do giữ |
|---|---|---|
| Rule 21.6 | `Serial.printf` (định dạng chuỗi kiểu stdio) | Chỉ dùng để debug qua UART, không ảnh hưởng chức năng giám sát |
| Rule 17.1 | `Serial.printf` là hàm có số tham số thay đổi | Như trên |
| Dir 4.12 / Rule 21.3 | Thư viện Arduino/Adafruit có thể cấp phát động bên trong | Code của nhóm không gọi `malloc`/`new`; bộ đệm OLED cấp phát một lần lúc khởi động |
| Rule 2.2 / 14.3 | `while (true) { delay(); }` khi khởi tạo CAN thất bại | Cố ý: rơ-le đã nhả, còi bật, không báo watchdog nên ESP32 tự khởi động lại và thử lại |
| Rule 20.9 | `#if defined(ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION_MAJOR >= 5)` trong `watchdog.cpp` | Chọn API watchdog theo phiên bản ESP-IDF; macro luôn được kiểm tra `defined` trước |
