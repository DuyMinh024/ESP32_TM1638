#ifndef PAGE5_H
#define PAGE5_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 5
void page5_init();

// Hàm xử lý kích hoạt khi nhấn Nút S5 (hoặc chuyển vào Page 5)
void page5_execute();

// Vòng lặp chạy nền nếu Page 5 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page5_loop();

#endif // PAGE5_H
