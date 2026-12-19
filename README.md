# AgriSmart – Smart Irrigation & Monitoring

Hệ thống IoT giám sát điều kiện môi trường và hỗ trợ tưới cây tự động trên nền tảng STM32. Dự án kết hợp cảm biến, truyền thông không dây, điều khiển bơm và Web Server để theo dõi dữ liệu từ trình duyệt.

**Đồ án nhóm Bready** · CE224.Q13 · Trường Đại học Công nghệ Thông tin, ĐHQG-HCM · GVPT: TS. Đoàn Duy.

## Chức năng

- Thu thập nhiệt độ và độ ẩm không khí bằng AHT20; đọc độ ẩm đất qua ADC.
- Trao đổi dữ liệu giữa STM32 Master và Slave thông qua NRF24L01.
- Hiển thị thông số và trạng thái trên LCD1602 trong phiên bản firmware hiện có.
- Cấu hình Wi-Fi và kết nối TCP bằng ESP8266 (ESP-01).
- Lưu dữ liệu cảm biến và hiển thị giá trị mới nhất trên Django Dashboard.
- Cung cấp API gửi yêu cầu bật/tắt bơm và đọc cảm biến qua Farmserver; cấu hình ngưỡng và chế độ tự động chưa được firmware hỗ trợ.

## Công nghệ

| Thành phần | Công nghệ |
|---|---|
| Embedded firmware | STM32F103, Embedded C, STM32 HAL, CubeMX |
| Cảm biến và ngoại vi | AHT20, cảm biến độ ẩm đất SMS, ADC (polling), LCD1602 |
| Truyền thông | I²C, SPI, UART, NRF24L01, ESP8266, TCP/IP |
| Farmserver | Python, TCP socket, gói nhị phân 17 byte, HTTP/JSON |
| Web Server | Python, Django 5.2, HTTP API, JSON, TCP socket |
| Web Dashboard | HTML, JavaScript, Tailwind CSS, Chart.js |
| Database | SQLite, Django ORM |
| Build | CMake, Ninja, ARM GNU Toolchain |

## Kiến trúc hệ thống

```mermaid
flowchart LR
    subgraph Edge["Embedded system"]
        S["AHT20 / Soil sensor"] --> SL["STM32 Slave"]
        SL --> P["Pump control"]
        SL <-->|NRF24L01| M["STM32 Master"]
        M --> L["LCD1602"]
        M <-->|UART| E["ESP8266"]
    end
    E <-->|"TCP 8888"| G["Farmserver / TCP gateway"]
    W -->|"TCP: commands"| G
    G -->|"HTTP: sensor data"| W
    W <-->|ORM| D[("SQLite")]
    B["Web Dashboard"] <-->|HTTP / JSON| W
```

Farmserver lắng nghe TCP port 8888, nhận gói tin từ Master và chuyển dữ liệu dạng JSON vào Django. Django gửi lệnh qua Farmserver. Chuỗi kết nối đã được kiểm thử trên loopback với STM32 mô phỏng, chưa xác minh phần cứng thật.

## Cấu trúc repository

| Thư mục | Nội dung |
|---|---|
| [firmware/master](firmware/master/) | Firmware Master, NRF24L01, LCD và ESP8266 |
| [firmware/slave](firmware/slave/) | Firmware Slave, cảm biến và điều khiển bơm |
| [firmware/drivers](firmware/drivers/) | Thư viện cảm biến và radio |
| [farmserver](farmserver/) | TCP gateway, nhận gói tin STM32 và chuyển tiếp HTTP |
| [webserver](webserver/) | Django, API, Dashboard, ORM và kiểm thử |
| [docs](docs/) | Kiến trúc, hướng dẫn thiết lập, kết quả kiểm tra và báo cáo PDF |

## Web Server

Server sử dụng Django để xử lý HTTP request, lưu trữ dữ liệu cảm biến qua ORM và gửi lệnh ASCII đến Farmserver qua TCP. Lớp kết nối TCP có timeout; API kiểm tra kiểu dữ liệu, ngưỡng độ ẩm và phản hồi lỗi kết nối.

| Phương thức | Endpoint | Chức năng |
|---|---|---|
| GET | `/` | Dashboard |
| POST | `/api/update/sensors` | Nhận và lưu dữ liệu cảm biến |
| GET | `/api/sensor/latest` | Đọc bản ghi mới nhất |
| POST | `/api/pump/start` | Gửi `START PUMP` |
| POST | `/api/pump/stop` | Gửi `STOP PUMP` |
| GET | `/api/fetch` | Gửi `FETCH` |
| POST | `/api/threshold` | Kiểm tra ngưỡng; trả 501 vì firmware chưa hỗ trợ |
| POST | `/api/auto-mode` | Kiểm tra boolean; trả 501 vì firmware chưa hỗ trợ |

Xem [đặc tả kiến trúc và giao diện tích hợp](docs/architecture.md). Phản hồi SUCCESS từ Farmserver chỉ xác nhận đã chuyển tiếp lệnh qua TCP; không xác nhận trạng thái vật lý của thiết bị.

## Khởi chạy Web Server

Yêu cầu Python 3.10 trở lên. Trên Windows PowerShell, từ thư mục gốc repository:

```powershell
cd webserver
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe manage.py migrate
.\.venv\Scripts\python.exe manage.py runserver 127.0.0.1:8000
```

Mở PowerShell thứ hai từ thư mục gốc repository để chạy gateway:

```powershell
.\webserver\.venv\Scripts\python.exe farmserver\farmserver.py
```

Farmserver mặc định lắng nghe 127.0.0.1:8888. Để STM32 kết nối trên LAN tin cậy, xem [cấu hình tích hợp](docs/setup.md).

Truy cập `http://127.0.0.1:8000/`. Database được tạo tại máy chạy Django. Xem [hướng dẫn cấu hình và dữ liệu thử](docs/setup.md). Dashboard tải một số tài nguyên giao diện từ CDN.

### Kiểm thử

```powershell
.\.venv\Scripts\python.exe manage.py check
.\.venv\Scripts\python.exe manage.py makemigrations --check --dry-run
.\.venv\Scripts\python.exe manage.py test
```

Kiểm tra Django, đối chiếu migrations và 15 bài kiểm thử (13 API và 2 tích hợp TCP/HTTP) đã thành công trên Python 3.12/Django 5.2.20. Test sử dụng SQLite in-memory, mock TCP và kết nối loopback với controller mô phỏng; không điều khiển máy bơm thật.

## Firmware

Mỗi dự án Master/Slave giữ nguyên file CubeMX `.ioc`, linker script, CMake presets và thư viện HAL/CMSIS. Có thể cấu hình bằng STM32CubeMX và build bằng ARM GNU Toolchain, CMake 3.22+ và Ninja.

Từ thư mục `firmware/master` hoặc `firmware/slave`:

```bash
cmake --preset Debug
cmake --build --preset Debug
```

Chưa xác minh quá trình biên dịch và nạp firmware trong lần chuẩn hóa này. Báo cáo gốc mô tả biến thể TFT ST7735; source Master hiện có sử dụng LCD1602.

## Báo cáo kỹ thuật

[Xem báo cáo đồ án AgriSmart (PDF)](docs/AgriSmart_Report.pdf) — thiết kế hệ thống, phần cứng, Web Server, Farmserver và kết quả kiểm thử.

## Thành viên và phân công

| Thành viên | MSSV | Vai trò | Nhiệm vụ |
|---|---|---|---|
| **Trịnh Minh Duy** · [GitHub](https://github.com/minhduy13426) | 23520393 | Thành viên | Web Server (Django), HTTP API, Dashboard, SQLite, tích hợp TCP với Farmserver, xử lý lỗi và kiểm thử API |
| Trần Gia Huy | 23520646 | Thành viên | Thư viện cảm biến AHT20, SMS-V2 và đóng gói dữ liệu; slide, báo cáo |
| Nguyễn Quang Khải | 23520676 | Thành viên | Thư viện TFT LCD, hiển thị thông số và trạng thái; slide, báo cáo, video demo |
| Trần Minh Khải | 23520679 | Cố vấn | NRF24L01, ESP-01, protocol, Webserver, logic điều khiển và tích hợp; slide, báo cáo, demo |
| Huỳnh Vỹ Khang | 23520688 | Nhóm trưởng | Protocol, Farmserver, giao tiếp Farmcontroller, logic điều khiển và tích hợp; slide, báo cáo, demo |
| Lê Đăng Khôi | 23520765 | Thành viên | Điều khiển động cơ bơm, nghiên cứu YF-S20 và bất thường dòng nước; slide, báo cáo |

## Phạm vi sử dụng

Đây là nguyên mẫu học tập chạy trong môi trường tin cậy. Các endpoint điều khiển chưa có xác thực thiết bị/người dùng và một số được miễn CSRF; không triển khai công khai hoặc kết nối bơm thật trên mạng không tin cậy. Firmware hiện có chưa xử lý các lệnh ngưỡng/chế độ tự động; giao diện vô hiệu hóa các chức năng này. Giao thức TCP chưa xác thực, không có mã tương quan lệnh–phản hồi; tránh vận hành bơm thật khi chưa nghiệm thu.

Các giá trị cấu hình nhạy cảm được đọc từ biến môi trường; không lưu database thực tế hoặc thông tin đăng nhập trong Git. Xem [kết quả kiểm tra và giới hạn](docs/verification.md).

Giữ nguyên thông báo bản quyền của thư viện bên thứ ba. Repository là sản phẩm của cả nhóm; quyền công khai mã nguồn cần được thống nhất với các thành viên.
