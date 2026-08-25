#include "page_manager.h"

// Biến lưu trữ trang hiện tại đang kích hoạt (1 -> 8, 0: Chưa chọn)
uint8_t currentPage = 0;

static uint8_t pendingButton = 0;
static unsigned long pendingStartTime = 0;
static bool blinkOn = true;

// Các chuỗi hiển thị nhấp nháy khi Chọn phím (Lần 1)
static const char* blinkTexts[9] = {
    "",
    "SPD  UP ",  // S1: Tăng tốc
    "SPD DOWN",  // S2: Giảm tốc
    "SET  HOM",  // S3: Set Home 90°
    "SET    0",  // S4: Set Góc 0°
    "SET  180",  // S5: Set Góc 180°
    "RES    6",  // S6: Dự phòng
    "RES    7",  // S7: Dự phòng
    "MENU-ROT"   // S8: Menu System
};

static void setBlinkLEDs(uint8_t buttonIndex, bool enable) {
    if (!enable) {
        for (uint8_t k = 0; k < 8; k++) tm.setLED(k, 0);
        return;
    }
    for (uint8_t k = 0; k < 8; k++) {
        if (buttonIndex == 3) {
            tm.setLED(k, (k == 3 || k == 4) ? 1 : 0);
        } else if (buttonIndex == 4) {
            tm.setLED(k, (k == 0) ? 1 : 0);
        } else if (buttonIndex == 5) {
            tm.setLED(k, (k == 7) ? 1 : 0);
        } else {
            tm.setLED(k, (k == buttonIndex - 1) ? 1 : 0);
        }
    }
}

void pageManager_init() {
    pendingButton = 0;
    pendingStartTime = 0;
    blinkOn = true;

    page1_init();
    page2_init();
    page3_init();
    page4_init();
    page5_init();
    page6_init();
    page7_init();
    page8_init();
}

static void restoreStaticDisplay() {
    pendingButton = 0;
    setBlinkLEDs(0, false);
    if (currentPage == 1 || currentPage == 2) {
        updateDisplay("SPD ", currentSpeed);
    } else if (currentPage == 3) {
        tm.displayText("HOME  90");
    } else {
        updateDisplay("POS ", currentServoAngle);
    }
}

void pageManager_handleButton(uint8_t buttonIndex) {
    if (page8_isMenuMode()) {
        // Đang trong chế độ Menu -> Hủy nhấp nháy Màn hình chính và chuyển hướng phím sang Menu
        pendingButton = 0;
        page8_handleKey(buttonIndex);
    } else {
        if (pendingButton == buttonIndex) {
            // LẦN NHẤN 2 (CONFIRM): Xác nhận thực thi chức năng!
            pendingButton = 0;
            currentPage = buttonIndex;

            switch (buttonIndex) {
                case 1: page1_execute(); break;
                case 2: page2_execute(); break;
                case 3: page3_execute(); break;
                case 4: page4_execute(); break;
                case 5: page5_execute(); break;
                case 6: page6_execute(); break;
                case 7: page7_execute(); break;
                case 8: page8_execute(); break;
                default: break;
            }
        } else {
            // LẦN NHẤN 1 (SELECT) HOẶC ĐỔI NÚT KHÁC: Kích hoạt nhấp nháy 2 bước!
            pendingButton = buttonIndex;
            pendingStartTime = millis();
            blinkOn = true;

            Serial.printf("[SYSTEM] Chon Phim S%d (%s) -> Nhan lai S%d trong 5s de Xac nhan\n", 
                          buttonIndex, blinkTexts[buttonIndex], buttonIndex);

            // Bật nhấp nháy LED đơn chỉ thị
            setBlinkLEDs(buttonIndex, true);
            tm.displayText((char*)blinkTexts[buttonIndex]);
        }
    }
}

void pageManager_loop() {
    // 1. Quản lý nhấp nháy 2 bước ở Màn hình chính (Chống bấm nhầm)
    if (!page8_isMenuMode() && pendingButton > 0) {
        unsigned long now = millis();

        // Kiểm tra Timeout 5 giây
        if (now - pendingStartTime >= 5000) {
            Serial.printf("[SYSTEM] Timeout 5s -> Huy lua chon S%d\n", pendingButton);
            restoreStaticDisplay();
        } else {
            // Chu kỳ nhấp nháy 300ms Sáng / 200ms Tắt (Tổng 500ms)
            unsigned long cycle = (now - pendingStartTime) % 500;
            bool currentBlinkState = (cycle < 300);

            if (currentBlinkState != blinkOn) {
                blinkOn = currentBlinkState;
                if (blinkOn) {
                    tm.displayText((char*)blinkTexts[pendingButton]);
                    setBlinkLEDs(pendingButton, true);
                } else {
                    tm.displayText("        ");
                    setBlinkLEDs(pendingButton, false);
                }
            }
        }
    }

    // 2. Chạy vòng lặp cho Page đang kích hoạt
    switch (currentPage) {
        case 1: page1_loop(); break;
        case 2: page2_loop(); break;
        case 3: page3_loop(); break;
        case 4: page4_loop(); break;
        case 5: page5_loop(); break;
        case 6: page6_loop(); break;
        case 7: page7_loop(); break;
        default: break;
    }
    page8_loop(); // Luôn chạy page8_loop() để xử lý phản hồi menu và timeout 2 bước
}


