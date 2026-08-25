#ifndef PAGE8_H
#define PAGE8_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 8
void page8_init();

// Hàm xử lý kích hoạt khi nhấn Nút S8 (hoặc chuyển vào Page 8)
void page8_execute();

// Vòng lặp chạy nền nếu Page 8 có tác vụ tuần hoàn
void page8_loop();

// Kiểm tra hệ thống có đang ở chế độ Menu hay không
bool page8_isMenuMode();

// Xử lý phím (1 -> 8) khi đang ở trong Menu
void page8_handleKey(uint8_t keyIndex);

#endif // PAGE8_H

