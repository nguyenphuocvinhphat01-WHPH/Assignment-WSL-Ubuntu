# Cửa hàng quản lý Stock (Sử dụng POSIX API C)

Đây là một chương trình CLI viết bằng C chạy trên Linux (WSL), sử dụng POSIX API (`open`, `read`, `write`, `opendir`, `mkdir`...) để quản lý hàng hoá trong thư mục `stock`.

## Yêu cầu hệ thống
- Linux / WSL (Ubuntu)
- Trình biên dịch `gcc` (cài đặt bằng: `sudo apt update && sudo apt install build-essential`)

## Cấu trúc thư mục
Khi chạy, chương trình sẽ tự động tạo:
- Thư mục `stock/`: Chứa các file `*.txt` đại diện cho sản phẩm. (Ví dụ: `apple.txt` chứa số `10`).
- File `history_buy.txt`: Lưu lịch sử khách mua hàng.
- File `history_restock.txt`: Lưu lịch sử nhập kho.

## Cách chạy chương trình

**Bước 1:** Mở terminal trong thư mục chứa project (Trong VSCode, nhấn `Ctrl + ~`).

**Bước 2:** Cấp quyền thực thi cho file shell script:
```bash
chmod +x run.sh