# Quy ước làm việc của nhóm

## Nhánh
- `main`: bản chạy được, chỉ cập nhật qua Pull Request.
- Mỗi việc một nhánh, đặt tên theo loại việc:
  - `feature/<ten-ngan>`: tính năng mới, ví dụ `feature/ina219-soc`
  - `fix/<ten-ngan>`: sửa lỗi, ví dụ `fix/can-timeout`
  - `docs/<ten-ngan>`: tài liệu, báo cáo
  - `hw/<ten-ngan>`: sơ đồ mạch, phần cứng

## Commit
- Mỗi commit một thay đổi rõ ràng, tiêu đề ngắn (≤ 72 ký tự), bắt đầu bằng loại việc:
  `feat:`, `fix:`, `docs:`, `refactor:`, `test:`, `hw:`
- Ví dụ: `fix: khong dung nhiet do cu khi mat CAN`

## Pull Request
1. Tạo nhánh từ `main` mới nhất.
2. Code xong: chạy `pio test -e native` và build cả 2 môi trường `pio run -e sensor_node` và `pio run -e monitor_node`, không lỗi.
3. Mở Pull Request vào `main`, điền đủ mẫu (tự hiện ra).
4. Ít nhất 1 thành viên khác xem và bấm Approve rồi mới Merge.

## Việc cần làm
Ghi mỗi việc thành một **Issue** (tab Issues → New issue), giao cho người phụ trách (Assignees), gắn nhãn. Pull Request ghi `Closes #<số issue>` để issue tự đóng khi merge.

## Chuẩn code
- MISRA C:2012 (phần áp dụng cho C++), xem [docs/MISRA_NOTES.md](docs/MISRA_NOTES.md).
- Hằng số đặt trong `include/config.h`, không viết số trực tiếp trong code.
- Không dùng `delay()` trong `loop()`; dùng `millis()`.
- Không cấp phát động (`new`, `malloc`).
