#ifndef PAGE_MANAGER_H
#define PAGE_MANAGER_H

#include "pages/page_common.h"
#include "pages/page1.h"
#include "pages/page2.h"
#include "pages/page3.h"
#include "pages/page4.h"
#include "pages/page5.h"
#include "pages/page6.h"
#include "pages/page7.h"
#include "pages/page8.h"

// Khởi tạo toàn bộ các Page
void pageManager_init();

// Điều phối xử lý sự kiện khi nhấn nút (1 -> 8)
void pageManager_handleButton(uint8_t buttonIndex);

// Chạy vòng lặp nền cho Page đang kích hoạt
void pageManager_loop();

// Reset trạng thái quét góc tự động (hướng quét và mốc thời gian)
void resetAutoSweep();

#endif // PAGE_MANAGER_H
