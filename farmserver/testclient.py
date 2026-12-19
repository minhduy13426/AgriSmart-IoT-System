import os
import socket

# --- CẤU HÌNH ---
# Nếu chạy chung máy tính với Farm Server thì dùng '127.0.0.1'
# Nếu chạy máy khác thì nhập IP của máy chạy Server (ví dụ: 26.96.104.76 hoặc IP LAN)
SERVER_HOST = os.getenv("FARM_SERVER_IP", "127.0.0.1")  
SERVER_PORT = int(os.getenv("FARM_SERVER_PORT", "8888"))

def send_command(cmd):
    try:
        # Tạo kết nối mới đến Farm Server
        client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client.settimeout(5) # Timeout 5s nếu server treo
        client.connect((SERVER_HOST, SERVER_PORT))
        
        # Gửi lệnh
        print(f"--------------------------------")
        print(f">> Gửi lệnh: {cmd}")
        client.sendall(cmd.encode('utf-8'))
        
        # Nhận phản hồi từ Farm Server
        response = client.recv(1024).decode('utf-8')
        print(f"<< Server phản hồi: {response}")
        
    except ConnectionRefusedError:
        print("!! LỖI: Không tìm thấy Farm Server. Hãy chắc chắn Server đang chạy.")
    except Exception as e:
        print(f"!! LỖI: {e}")
    finally:
        client.close()

def main():
    print("=== BẢNG ĐIỀU KHIỂN FARM SERVER ===")
    print("Các lệnh hỗ trợ: START PUMP, STOP PUMP, FETCH")
    print("SET_THRESH chưa được firmware hỗ trợ.")
    print("Gõ 'exit' để thoát.\n")

    while True:
        # Nhập lệnh từ bàn phím
        user_input = input("Nhập lệnh > ").strip().upper()
        
        if user_input == 'EXIT':
            break
        
        if user_input == '':
            continue

        # --- [NEW] XỬ LÝ NHẬP LỆNH SET THRESHOLD ---
        if user_input == 'SET':
            try:
                print("--- CÀI ĐẶT NGƯỠNG ĐỘ ẨM TỰ ĐỘNG ---")
                min_val = float(input("Nhập ngưỡng độ ẩm THẤP (Bắt đầu bơm) %: "))
                max_val = float(input("Nhập ngưỡng độ ẩm CAO (Dừng bơm)     %: "))
                
                # Format lệnh gửi đi: SET_THRESH <min> <max>
                # Ví dụ: SET_THRESH 40.0 80.0
                user_input = f"SET_THRESH {min_val} {max_val}"
                
            except ValueError:
                print("!! LỖI: Vui lòng nhập số hợp lệ.")
                continue

        # Gửi lệnh đi
        send_command(user_input)

if __name__ == "__main__":
    main()