# Kiểm tra và giới hạn

| Hạng mục | Kết quả |
|---|---|
| Django system check | PASS |
| Model/migrations | PASS |
| Unit/API tests | 13/13 PASS |
| TCP/HTTP integration tests | 2/2 PASS |
| Tổng | 15/15 PASS |
| Firmware build/nạp và bơm thật | Chưa kiểm thử |

Integration test chạy Django live server, Farmserver TCP trên loopback và controller mô phỏng. Kiểm tra handshake, gói tin phân mảnh/dính, chuyển JSON số qua HTTP vào SQLite, API đọc dữ liệu, chuyển lệnh bật/tắt, từ chối controller bận hoặc mất kết nối. Đây không phải phép đo hoặc xác nhận trên phần cứng thật.

Farmserver kế thừa giao thức từ bộ source Farm_Server_For_STM32_SmartFarm_IoT do nhóm cung cấp. Cấu hình IP/URL qua biến môi trường; không sinh dữ liệu giả khi thiếu thiết bị. API cấu hình ngưỡng/auto trả 501 do firmware chưa hỗ trợ.

Không đưa database cũ hoặc thông tin đăng nhập vào gói source công khai. Báo cáo PDF được lưu trong docs/; cần sự đồng ý của nhóm trước khi công khai thông tin thành viên. Giữ nguyên firmware và chú thích bản quyền thư viện. Chưa cấp giấy phép mới cho toàn bộ dự án.
