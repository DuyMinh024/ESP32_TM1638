#ifndef PAGE4_H
#define PAGE4_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 4
void page4_init();

// Hàm xử lý kích hoạt khi nhấn Nút S4 (hoặc chuyển vào Page 4)
void page4_execute();

// Vòng lặp chạy nền nếu Page 4 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page4_loop();

#endif // PAGE4_H
