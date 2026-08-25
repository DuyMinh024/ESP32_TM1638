#ifndef PAGE3_H
#define PAGE3_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 3
void page3_init();

// Hàm xử lý kích hoạt khi nhấn Nút S3 (hoặc chuyển vào Page 3)
void page3_execute();

// Vòng lặp chạy nền nếu Page 3 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page3_loop();

#endif // PAGE3_H
