# Thiết lập và chạy thử Web Server

Cài dependencies, migrate SQLite và chạy Django theo [README](../README.md).

## Cấu hình

Thiết lập biến môi trường trước khi chạy Django. File `webserver/.env.example` chỉ là mẫu tham khảo, không được nạp tự động.

| Biến | Mặc định | Mục đích |
|---|---|---|
| DJANGO_SECRET_KEY | Tạo ngẫu nhiên khi khởi động | Khóa Django; cần giá trị ổn định khi dùng phiên |
| DJANGO_DEBUG | 0 | Chế độ debug |
| DJANGO_ALLOWED_HOSTS | localhost,127.0.0.1 | Host hợp lệ |
| FARM_SERVER_IP | localhost | Địa chỉ Farmserver |
| FARM_SERVER_PORT | 8888 | Cổng TCP |
| FARM_SERVER_TIMEOUT | 3 | Timeout TCP (giây, số dương) |

## Thử API dữ liệu cảm biến

Trong PowerShell thứ hai khi Django đang chạy:

```powershell
Invoke-RestMethod -Method Post -Uri http://127.0.0.1:8000/api/update/sensors -ContentType application/json -Body '{"temperature":27,"moisture":45,"humidity":65}'
Invoke-RestMethod -Uri http://127.0.0.1:8000/api/sensor/latest
```

Đây là dữ liệu mô phỏng nhập thủ công, không phải kết quả đo thực tế. Kiểm tra Dashboard trên trình duyệt.

## Tích hợp thiết bị

Mở PowerShell thứ hai trong thư mục gốc, chạy `.\webserver\.venv\Scripts\python.exe farmserver\farmserver.py`. Cấu hình trước khi chạy nếu cần:

| Biến Farmserver | Mặc định |
|---|---|
| FARM_BIND_HOST | 127.0.0.1 |
| FARM_SERVER_PORT | 8888 |
| WEB_API_URL | http://127.0.0.1:8000/api/update/sensors |

Để STM32 truy cập trong LAN, đặt `$env:FARM_BIND_HOST = "0.0.0.0"` và giới hạn firewall cho thiết bị tin cậy. Cấu hình ESP8266 tới IP LAN máy chạy Farmserver, port 8888. Django và gateway mặc định cùng máy. Kiểm tra pinout, ngắt bơm trong thử nghiệm và xác minh dữ liệu trước khi vận hành. Không công khai API hoặc TCP gateway ra Internet.

Kiểm thử tự động: `cd webserver` rồi `.\.venv\Scripts\python.exe manage.py test`. Các bài tích hợp dùng controller mô phỏng; không cần phần cứng. Xem [kiến trúc](architecture.md).
