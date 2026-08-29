#include "page_manager.h"

// Biến lưu trữ trang hiện tại đang kích hoạt (1 -> 8, 0: Chưa chọn)
uint8_t currentPage = 0;

static uint8_t pendingButton = 0;
static unsigned long pendingStartTime = 0;
static bool blinkOn = true;
static unsigned long lockAutDisplayTime = 0; // REV7-01: Bộ đếm giữ thông báo LOCK-AUT 1 giây

// Các chuỗi hiển thị nhấp nháy khi Chọn phím (Lần 1)
static const char* blinkTexts[9] = {
    "",
    "STEP -5 ",  // S1: Quay Trái -5° (Trực tiếp 1 bước)
    "STEP +5 ",  // S2: Quay Phải +5° (Trực tiếp 1 bước)
    "SET  HOM",  // S3: Set Home 135°
    "SET   15",  // S4: Set Góc Min 15°
    "SET  255",  // S5: Set Góc Max 255°
    "SPD-SET",  // S6: Chọn Tốc Độ (Speed Preset)
    "PWR  OFF",  // S7: Bật / Tắt Nguồn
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
    uint8_t mIdx = getFirstSelectedMotor();
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, motorAngles[mIdx - 1]);
    setMotorLED(0);
}

void pageManager_handleButton(uint8_t buttonIndex) {
    // SW-01: Nếu hệ thống đang ở trạng thái E-Stop Latched, bấm S7 để Reset E-Stop
    if (isEStopLatched) {
        if (buttonIndex == 7) {
            resetEStop();
        }
        return;
    }

    // 0. Nếu hệ thống đang ở chế độ STANDBY (Tắt nguồn mềm)
    if (page7_isStandby()) {
        if (buttonIndex == 7) {
            // Nút S7: Bật nguồn lại tức thì (Wakeup 1 bước)
            page7_wakeup();
        }
        // Các nút S1 -> S6, S8 bị khóa khi ở Standby -> Bỏ qua
        return;
    }

    if (page8_isMenuMode()) {
        // Đang trong chế độ Menu -> Hủy nhấp nháy Màn hình chính và chuyển hướng phím sang Menu
        pendingButton = 0;
        page8_handleKey(buttonIndex);
    } else {
        // F7 + REV7-01: Khóa các phím điều khiển thủ công S1-S5 khi đang ở chế độ AUTO và giữ cảnh báo 1 giây
        if (currentMode == MODE_AUTO && buttonIndex >= 1 && buttonIndex <= 5) {
            Serial.println("[SYSTEM] He thong dang o che do AUTO -> Khoa cac phim S1-S5 (LOCK-AUT)");
            tm.displayText("LOCK-AUT");
            pendingButton = 0;
            lockAutDisplayTime = millis(); // Kích hoạt mốc 1 giây hiển thị cảnh báo
            return;
        }

        if (buttonIndex == 1 || buttonIndex == 2) {
            // TÁC VỤ 1 BƯỚC TỨC THÌ (DIRECT ACTION cho S1 & S2: Quay Trái -5° / Quay Phải +5°)
            pendingButton = 0;
            currentPage = buttonIndex;
            if (buttonIndex == 1) page1_execute();
            else page2_execute();
        } else if (pendingButton == buttonIndex) {
            // LẦN NHẤN 2 (CONFIRM cho S3->S8): Xác nhận thực thi chức năng!
            pendingButton = 0;
            currentPage = buttonIndex;

            switch (buttonIndex) {
                case 3: page3_execute(); break;
                case 4: page4_execute(); break;
                case 5: page5_execute(); break;
                case 6: page6_execute(); break;
                case 7: page7_execute(); break;
                case 8: page8_execute(); break;
                default: break;
            }
        } else {
            // LẦN NHẤN 1 (SELECT cho S3->S8): Kích hoạt nhấp nháy 2 bước!
            pendingButton = buttonIndex;
            pendingStartTime = millis();
            blinkOn = true;

            Serial.printf("[SYSTEM] Chon Phim S%d (%s) -> Nhan lai S%d trong 5s de Xac nhan\n", 
                          buttonIndex, blinkTexts[buttonIndex], buttonIndex);

            // Bật nhấp nháy LED đơn chỉ thị
            setBlinkLEDs(buttonIndex, true);
            tm.displayText(blinkTexts[buttonIndex]);
        }
    }
}

static unsigned long lastAutoStepTime = 0;
static int autoSweepDir = 1;
static unsigned long lastRotationTime = 0;
static uint8_t rotatingMotorIndex = 1;

void resetAutoSweep() {
    autoSweepDir = 1;
    lastAutoStepTime = 0;
}

void pageManager_loop() {
    // SW-01: Nếu đang E-Stop Latched, không chạy vòng lặp UI hay sweep
    if (isEStopLatched) {
        return;
    }

    // 0. Nếu đang ở Standby, chỉ xử lý vòng lặp của Page 7 (xử lý wakeup timer)
    if (page7_isStandby()) {
        page7_loop();
        return;
    }

    unsigned long now = millis();

    // 1. Quản lý nhấp nháy 2 bước ở Màn hình chính (Chống bấm nhầm)
    if (!page8_isMenuMode() && pendingButton > 0) {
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
                    tm.displayText(blinkTexts[pendingButton]);
                    setBlinkLEDs(pendingButton, true);
                } else {
                    tm.displayText("        ");
                    setBlinkLEDs(pendingButton, false);
                }
            }
        }
    }

    // 2. F7 + REV7-01 + REV8-07 + D11: Chế độ Tự Động (MODE_AUTO) — Quét góc tuần hoàn trên Motor nhỏ nhất trong nhóm
    if (currentMode == MODE_AUTO && !page8_isMenuMode() && pendingButton == 0) {
        // Nếu đang trong thời gian hiển thị cảnh báo LOCK-AUT (1s) thì không ghi đè màn hình góc quét
        if (now - lockAutDisplayTime >= 1000) {
            if (now - lastAutoStepTime >= 35) { // Cập nhật bước góc mỗi 35ms
                lastAutoStepTime = now;
                uint8_t mIdx = getFirstSelectedMotor();
                int nextAngle = motorAngles[mIdx - 1] + (autoSweepDir * 2);
                if (nextAngle >= MAX_SERVO_ANGLE) {
                    nextAngle = MAX_SERVO_ANGLE;
                    autoSweepDir = -1;
                } else if (nextAngle <= MIN_SERVO_ANGLE) {
                    nextAngle = MIN_SERVO_ANGLE;
                    autoSweepDir = 1;
                }
                setMotorAngle(mIdx, nextAngle, /*silent=*/true);
                char prefix[5];
                snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
                updateDisplay(prefix, nextAngle);
                setMotorLED(0);
            }
        }
    }

    // 3. Section 14.3: Display Rotation Engine — Tự động xoay vòng hiển thị các motor trong nhóm mỗi 3 giây
    if (currentMode == MODE_MAN && !page8_isMenuMode() && pendingButton == 0) {
        if (countSelectedMotors() > 1) {
            if (now - lastRotationTime >= 3000) {
                lastRotationTime = now;
                uint8_t nextM = rotatingMotorIndex;
                for (uint8_t step = 1; step <= 4; step++) {
                    uint8_t candidate = ((nextM - 1 + step) % 4) + 1;
                    if (isMotorSelected(candidate)) {
                        rotatingMotorIndex = candidate;
                        break;
                    }
                }
                char prefix[5];
                snprintf(prefix, sizeof(prefix), "M%d  ", rotatingMotorIndex);
                updateDisplay(prefix, motorAngles[rotatingMotorIndex - 1]);
                setMotorLED(0);
            }
        }
    }

    // 3. Chạy vòng lặp cho Page đang kích hoạt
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


