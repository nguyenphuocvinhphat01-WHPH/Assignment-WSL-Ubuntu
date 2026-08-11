#!/bin/bash
EXEC_FILE="store_manager"

echo "Đang biên dịch chương trình..."
gcc -Wall -o $EXEC_FILE main.c

if [ $? -eq 0 ]; then
    echo "Biên dịch thành công! Đang khởi động chương trình..."
    echo "---------------------------------------------------"
    ./$EXEC_FILE
else
    echo "Biên dịch thất bại. Vui lòng kiểm tra lại lỗi code C."
fi