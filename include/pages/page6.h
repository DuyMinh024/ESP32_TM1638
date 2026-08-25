#ifndef PAGE6_H
#define PAGE6_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 6
void page6_init();

// Hàm xử lý kích hoạt khi nhấn Nút S6 (hoặc chuyển vào Page 6)
void page6_execute();

// Vòng lặp chạy nền nếu Page 6 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page6_loop();

// Dừng tác vụ nền (Reserved)
void page6_stop();

#endif // PAGE6_H
