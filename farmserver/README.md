# Farmserver TCP Gateway

Dịch vụ trung gian giữa STM32 Master và Django. Giao thức kế thừa từ source `Farm_Server_For_STM32_SmartFarm_IoT` do nhóm cung cấp.

- `farmserver.py`: TCP gateway, gói tin 17 byte, chuyển dữ liệu cảm biến qua HTTP.
- `testclient.py`: CLI gửi lệnh thử. SET_THRESH không được phiên bản firmware hiện tại hỗ trợ.

Chạy từ thư mục gốc: `python farmserver/farmserver.py`. Python standard library, không cần dependency bổ sung. Xem [cấu hình](../docs/setup.md), [giao thức](../docs/architecture.md) và [kiểm thử](../docs/verification.md).
