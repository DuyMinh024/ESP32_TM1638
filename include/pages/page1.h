#ifndef PAGE1_H
#define PAGE1_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 1
void page1_init();

// Hàm xử lý kích hoạt khi nhấn Nút S1 (hoặc chuyển vào Page 1)
void page1_execute();

// Vòng lặp chạy nền nếu Page 1 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page1_loop();

#endif // PAGE1_H
