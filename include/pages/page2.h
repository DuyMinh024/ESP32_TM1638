#ifndef PAGE2_H
#define PAGE2_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 2
void page2_init();

// Hàm xử lý kích hoạt khi nhấn Nút S2 (hoặc chuyển vào Page 2)
void page2_execute();

// Vòng lặp chạy nền nếu Page 2 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page2_loop();

#endif // PAGE2_H
