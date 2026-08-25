#ifndef PAGE7_H
#define PAGE7_H

#include "pages/page_common.h"

// Khởi tạo tài nguyên / cấu hình ban đầu cho Page 7
void page7_init();

// Hàm xử lý kích hoạt khi nhấn Nút S7 (hoặc chuyển vào Page 7)
void page7_execute();

// Vòng lặp chạy nền nếu Page 7 có tác vụ tuần hoàn (ví dụ: quét góc, chớp LED)
void page7_loop();

// Dừng tác vụ nền (Power Standby)
void page7_stop();

// Kiểm tra trạng thái Standby (Tắt nguồn mềm)
bool page7_isStandby();

// Thức dậy từ trạng thái Standby (Bật nguồn lại)
void page7_wakeup();

#endif // PAGE7_H
