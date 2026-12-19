# Kiến trúc và giao diện tích hợp

## Firmware
Master dùng LCD1602 qua I2C, NRF24L01 qua SPI và ESP8266 qua UART/AT. Slave dùng AHT20, ADC polling, hai GPIO điều khiển bơm và đếm xung lưu lượng. Hai node trao đổi gói riêng qua NRF24L01. Báo cáo có nội dung tham khảo TFT ST7735; source Master thực tế dùng LCD1602. Cần xác minh phần cứng công suất thực tế.

## Farmserver
- TCP port 8888. Master kết nối và gửi chuỗi ASCII `FARM CONNECT`.
- Gói cảm biến 17 byte little-endian, struct `<IfffB`: trạng thái (uint32), nhiệt độ, độ ẩm không khí, độ ẩm đất (float32), trạng thái bơm (uint8).
- Ghép lại các gói tin TCP bị phân mảnh hoặc dính gói; kiểm tra trạng thái và giá trị số hữu hạn.
- Gateway chuyển gói hợp lệ thành JSON số và HTTP POST đến Django; không tự sinh dữ liệu khi mất kết nối. Hàng đợi giới hạn, lỗi HTTP được ghi log.
- Gateway yêu cầu FETCH định kỳ 5 giây nếu controller rảnh. Mỗi lệnh chỉ chuyển tiếp khi không có lệnh đang chờ, timeout trạng thái chờ 15 giây. Phản hồi SUCCESS nghĩa là đã chuyển tiếp, không phải xác nhận bơm chạy.
- Lệnh START PUMP, STOP PUMP, FETCH có trong firmware. SET_THRESH, ENABLE_AUTO, DISABLE_AUTO chưa được firmware hỗ trợ; gateway từ chối.

## Web Server
Django lưu nhiệt độ, độ ẩm đất, độ ẩm không khí và thời gian ghi nhận trong SQLite qua SensorData. Trạng thái bơm trong gói gateway không được lưu trong model hiện tại.

| Method | Path | Request / response |
|---|---|---|
| GET | `/` | HTML Dashboard |
| POST | `/api/update/sensors` | JSON chứa temperature, moisture, humidity là số hữu hạn; lưu bản ghi |
| GET | `/api/sensor/latest` | JSON bản ghi mới nhất |
| POST | `/api/pump/start` | TCP START PUMP; JSON op_status |
| POST | `/api/pump/stop` | TCP STOP PUMP; JSON op_status |
| GET | `/api/fetch` | TCP FETCH; JSON op_status; dữ liệu cập nhật qua POST |
| POST | `/api/threshold` | Kiểm tra low/high số nguyên 0 ≤ low < high ≤ 100; 501 nếu hợp lệ |
| POST | `/api/auto-mode` | Kiểm tra auto_mode boolean; 501 nếu hợp lệ |

Gateway FAIL/UNKNOWN/UNSUPPORTED, phản hồi rỗng hoặc lỗi kết nối trả HTTP 502; timeout trả 504. Payload không hợp lệ trả 400, sai phương thức trả 405. Dashboard hiển thị trạng thái lệnh, không xác nhận trạng thái vật lý.

Chỉ dùng trên LAN tin cậy. Giao thức chưa xác thực hoặc có mã tương quan lệnh–phản hồi; không dùng điều khiển bơm thật trước khi nghiệm thu.
