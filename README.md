🔋 Hệ thống Giám sát Cell Pin & Cảnh báo An toàn (BMS Prototype)
Tổng quan: Dự án xây dựng một nguyên mẫu Hệ thống Quản lý Pin (BMS) phân tán, mô phỏng kiến trúc của các dòng xe điện thực tế nhằm giám sát điện áp, nhiệt độ và đảm bảo an toàn cho một cell pin.

## Kiến trúc hệ thống:
Hệ thống sử dụng 2 board ESP32 giao tiếp với nhau qua mạng CAN Bus (giao thức TWAI, tốc độ 500 kbps, chuẩn 11-bit ID):

Node Đo (Sensor Node): Đọc điện áp cell qua mạch chia áp (ADC) và nhiệt độ qua cảm biến DS18B20. Dữ liệu được đóng gói và gửi định kỳ qua CAN.

Node Giám sát (Monitor Node): Nhận dữ liệu, thực hiện các thuật toán chẩn đoán lỗi và xuất tín hiệu cảnh báo (OLED, LED, còi) đồng thời điều khiển rơ-le ngắt tải để bảo vệ hệ thống.

## Tính năng kỹ thuật nổi bật:

Logic bảo vệ nghiêm ngặt: Phát hiện Quá áp, Thấp áp, Quá nhiệt và Mất tín hiệu CAN. Áp dụng cơ chế chống nhiễu (Debounce) - chỉ kích hoạt lỗi khi vượt ngưỡng 2 khung liên tiếp (chu kỳ gửi 20ms nên thời gian đáp ứng ~40ms với điện áp; nhiệt độ bị giới hạn bởi thời gian chuyển đổi 750ms của DS18B20) và tự động phục hồi sau 100 khung an toàn liên tiếp.

Cơ chế Fail-safe: Rơ-le (GPIO26/27) luôn ở trạng thái nhả (ngắt tải) khi khởi động hoặc khi mất nguồn, chỉ đóng khi không còn lỗi nào và tự đóng lại sau 100 khung an toàn liên tiếp, đảm bảo an toàn tuyệt đối. Tích hợp Watchdog 1s chống treo phần mềm.

Chất lượng phần mềm: Mã nguồn viết bằng C++ theo các nguyên tắc lập trình nhúng an toàn lấy cảm hứng từ tiêu chuẩn MISRA (không cấp phát động heap trong vòng lặp chẩn đoán, dùng kiểu nguyên cố định bề rộng, ép kiểu tường minh, tách module rõ ràng). Hệ thống có sẵn bộ Unit Test tự động (CI/CD qua GitHub Actions) với 39 test case (gồm các kịch bản giả lập CAN cho Monitor Node) đều đạt (Pass). Chạy trên máy tính bằng `pio test -e native`.

## Trạng thái hiện tại:
Phần mềm (firmware logic, giao thức CAN, test case) đã hoàn thiện. Nhóm đang tiến hành lắp ráp phần cứng thực tế với nguồn điện áp thấp mô phỏng để hiệu chuẩn và đo đạc thời gian đáp ứng.