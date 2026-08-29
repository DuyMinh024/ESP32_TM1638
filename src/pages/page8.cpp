#include "pages/page8.h"
#include "pages/page7.h"
#include "page_manager.h"
#include "ota_manager.h"

enum MenuState {
    MENU_STATE_NONE = 0,
    MENU_STATE_ROOT,          // 8-x: Menu Root
    MENU_STATE_MODE_SELECT,   // 8-1: Chọn chế độ (MAN/AUTO)
    MENU_STATE_MOTOR_SELECT,  // 8-2: Chọn động cơ (1->4)
    MENU_STATE_ANGLE_KEYPAD,  // 8-3: Bàn phím số ảo nhập góc 15-255°
    MENU_STATE_OTA_SERVICE,   // 8-4: Dịch vụ Nạp Code OTA
    MENU_STATE_FEEDBACK       // Phản hồi tạm thời (non-blocking 1s)
};

enum KeypadBank {
    KEYPAD_BANK_1 = 1,
    KEYPAD_BANK_2 = 2
};

static MenuState menuState = MENU_STATE_NONE;
static KeypadBank keypadBank = KEYPAD_BANK_1;
static char angleBuffer[4] = "";
static uint8_t angleBufferLen = 0;

static uint8_t pendingMenuKey = 0;
static unsigned long pendingMenuKeyTime = 0;
static bool menuBlinkOn = true;

static char feedbackText[9] = "";
static unsigned long feedbackStartTime = 0;
static unsigned long subMenuStartTime = 0;
static MenuState prevMenuState = MENU_STATE_ROOT;

static const char* menuBlinkTexts[9] = {
    "",
    "SEL MODE", // Phím 1: Select Mode
    "SEL MOTR", // Phím 2: Select Motor
    "SET  ANG", // Phím 3: Set Angle 0-270°
    "OTA-SERV", // Phím 4: OTA Service Mode
    "", "", "",
    "EXIT-MNU"  // Phím 8: Exit Menu
};

static void showFeedback(const char* text) {
    snprintf(feedbackText, sizeof(feedbackText), "%-8s", text);
    tm.displayText(feedbackText);
    feedbackStartTime = millis();
    prevMenuState = menuState; // NR4-02: Ghi nhớ trạng thái trước khi hiển thị FEEDBACK
    menuState = MENU_STATE_FEEDBACK;
}

static void renderKeypadDisplay() {
    char buf[9];
    const char* bankPrefix = (keypadBank == KEYPAD_BANK_1) ? "A1" : "A2";
    if (angleBufferLen == 0) {
        snprintf(buf, sizeof(buf), "%-2s      ", bankPrefix);
    } else {
        snprintf(buf, sizeof(buf), "%-2s%6s", bankPrefix, angleBuffer);
    }
    tm.displayText(buf);
}

void page8_init() {
    menuState = MENU_STATE_NONE;
    keypadBank = KEYPAD_BANK_1;
    angleBuffer[0] = '\0';
    angleBufferLen = 0;
    pendingMenuKey = 0;
    subMenuStartTime = 0;
    prevMenuState = MENU_STATE_ROOT;
}

bool page8_isMenuMode() {
    return (menuState != MENU_STATE_NONE);
}

void page8_execute() {
    menuState = MENU_STATE_ROOT;
    pendingMenuKey = 0;
    subMenuStartTime = millis();
    Serial.println("[PAGE 8] Vao Menu Root -> Hien thi SEL  1-8");

    // Hiển thị Menu Root tĩnh SEL  1-8
    tm.displayText("SEL  1-8");

    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, 0);
    }
}

static void renderMotorSelectDisplay() {
    char buf[9] = "MTR     ";
    if (selectedMotorMask == 0x0F) {
        snprintf(buf, sizeof(buf), "MTR  ALL");
    } else {
        char list[6] = "";
        for (uint8_t i = 0; i < 4; i++) {
            if (selectedMotorMask & (1 << i)) {
                if (strlen(list) > 0 && strlen(list) < 4) {
                    strcat(list, "-");
                }
                char digit[2] = { (char)('1' + i), '\0' };
                strncat(list, digit, sizeof(list) - strlen(list) - 1);
            }
        }
        snprintf(buf, sizeof(buf), "MTR %-4s", list);
    }
    tm.displayText(buf);
    setMotorLED(0);
}

void page8_handleKey(uint8_t keyIndex) {
    // NR-02: Bỏ qua phím trong 1s đang hiển thị phản hồi
    if (menuState == MENU_STATE_FEEDBACK) return;

    if (menuState == MENU_STATE_ROOT) {
        if (keyIndex == 1 || keyIndex == 2 || keyIndex == 3 || keyIndex == 4 || keyIndex == 8) {
            if (pendingMenuKey == keyIndex) {
                // LẦN 2 (CONFIRM MENU ITEM): Xác nhận vào sub-menu!
                pendingMenuKey = 0;
                subMenuStartTime = millis();

                if (keyIndex == 1) {
                    menuState = MENU_STATE_MODE_SELECT;
                    Serial.println("[PAGE 8-1] Xac nhan vao Mode Select (Nhan 1: MAN, 2: AUTO, 8: Back)");
                    tm.displayText("SEL MODE");
                } else if (keyIndex == 2) {
                    if (currentMode == MODE_AUTO) {
                        Serial.println("[PAGE 8-2] DANG CHAY AUTO -> KHONG CHO CHON DONG CO (LOCKED)");
                        showFeedback("LOCK-AUT");
                    } else {
                        menuState = MENU_STATE_MOTOR_SELECT;
                        Serial.printf("[PAGE 8-2] Xac nhan vao Multi-Motor Select (Mask: 0x%02X)\n", selectedMotorMask);
                        renderMotorSelectDisplay();
                    }
                } else if (keyIndex == 3) {
                    menuState = MENU_STATE_ANGLE_KEYPAD;
                    keypadBank = KEYPAD_BANK_1;
                    angleBuffer[0] = '\0';
                    angleBufferLen = 0;
                    Serial.println("[PAGE 8-3] Xac nhan vao Ban phim nhap goc 15-255 (Bank 1: 0-4)");
                    renderKeypadDisplay();
                } else if (keyIndex == 4) {
                    // 8-4: Vào Dịch vụ Nạp Code OTA
                    menuState = MENU_STATE_OTA_SERVICE;
                    Serial.println("[PAGE 8-4] Xac nhan vao Dich vu OTA (Nhan 1: BAT, 2: TAT, 8: Back)");
                    if (otaManager_isServiceActive()) {
                        tm.displayText("OTA-REDY");
                    } else {
                        tm.displayText("OTA-OFF ");
                    }
                } else if (keyIndex == 8) {
                    menuState = MENU_STATE_NONE;
                    Serial.println("[PAGE 8] Xac nhan Thoat Menu -> Tro ve Màn hình chính");
                    uint8_t mIdx = getFirstSelectedMotor();
                    char prefix[5];
                    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
                    updateDisplay(prefix, motorAngles[mIdx - 1]);
                    setMotorLED(0);
                }
            } else {
                // LẦN 1 (SELECT MENU ITEM): Kích hoạt nhấp nháy tên sub-menu!
                pendingMenuKey = keyIndex;
                pendingMenuKeyTime = millis();
                menuBlinkOn = true;

                Serial.printf("[PAGE 8] Chon Sub-menu %d (%s) -> Nhan lai phim %d trong 5s de Xac nhan\n",
                              keyIndex, menuBlinkTexts[keyIndex], keyIndex);
                tm.displayText(menuBlinkTexts[keyIndex]);
            }
        }
    } else if (menuState == MENU_STATE_MODE_SELECT) {
        subMenuStartTime = millis();
        if (keyIndex == 1) {
            currentMode = MODE_MAN;
            Serial.println("[PAGE 8-1] Da chon Che do: MAN (Manual)");
            showFeedback("MOD-MANU");
        } else if (keyIndex == 2) {
            currentMode = MODE_AUTO;
            resetAutoSweep();
            Serial.println("[PAGE 8-1] Da chon Che do: AUTO (Automatic)");
            showFeedback("MOD-AUTO");
        } else if (keyIndex == 8) {
            menuState = MENU_STATE_ROOT;
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");
        }
    } else if (menuState == MENU_STATE_MOTOR_SELECT) {
        // Section 14.1: Toggle Motor Engine (S1->M1, S2->M2, S3->M3, S4->M4, S8->Exit)
        subMenuStartTime = millis();
        if (keyIndex >= 1 && keyIndex <= 4) {
            uint8_t toggleMask = (1 << (keyIndex - 1));
            uint8_t newMask = selectedMotorMask ^ toggleMask;
            if (newMask == 0) {
                // Safety Guard: Luôn giữ ít nhất 1 motor được chọn
                newMask = toggleMask;
            }
            setSelectedMotorMask(newMask);
            Serial.printf("[PAGE 8-2] Toggle Motor %d -> New Mask: 0x%02X\n", keyIndex, selectedMotorMask);
            renderMotorSelectDisplay();
        } else if (keyIndex == 8) {
            menuState = MENU_STATE_ROOT;
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");
            setMotorLED(0);
        }
    } else if (menuState == MENU_STATE_ANGLE_KEYPAD) {
        // F8 + F9: Gộp logic xử lý Bàn phím số ảo 2 Bank gọn gàng và tránh lặp code
        subMenuStartTime = millis();
        if (keyIndex >= 1 && keyIndex <= 5) {
            char digit = (keypadBank == KEYPAD_BANK_1 ? '0' : '5') + (keyIndex - 1);
            if (angleBufferLen < 3) {
                angleBuffer[angleBufferLen++] = digit;
                angleBuffer[angleBufferLen] = '\0';
            }
            renderKeypadDisplay();
        } else if (keyIndex == 6) {
            keypadBank = (keypadBank == KEYPAD_BANK_1) ? KEYPAD_BANK_2 : KEYPAD_BANK_1;
            Serial.printf("[PAGE 8-3] Chuyen sang Trang phim %d (Bank %d)\n", keypadBank, keypadBank);
            renderKeypadDisplay();
        } else if (keyIndex == 7) {
            if (angleBufferLen > 0) {
                angleBufferLen--;
                angleBuffer[angleBufferLen] = '\0';
            }
            renderKeypadDisplay();
        } else if (keyIndex == 8) {
            if (angleBufferLen > 0) {
                long val = atol(angleBuffer);
                if (val >= MIN_SERVO_ANGLE && val <= MAX_SERVO_ANGLE) {
                    for (uint8_t i = 0; i < 4; i++) {
                        if (isMotorSelected(i + 1)) {
                            setMotorAngle(i + 1, (int)val);
                        }
                    }
                    Serial.printf("[PAGE 8-3] Xac nhan goc quay Group (Mask 0x%02X): %ld do\n", selectedMotorMask, val);
                    char setBuf[9];
                    snprintf(setBuf, sizeof(setBuf), "SET  %3ld", val);
                    angleBuffer[0] = '\0';
                    angleBufferLen = 0;
                    showFeedback(setBuf);
                } else {
                    Serial.printf("[PAGE 8-3] Goc nhap khong hop le (%ld ngoai khoang %d-%d) -> Canh bao ERR 255\n", 
                                  val, MIN_SERVO_ANGLE, MAX_SERVO_ANGLE);
                    angleBuffer[0] = '\0';
                    angleBufferLen = 0;
                    showFeedback("ERR  255");
                }
            }
        }
    } else if (menuState == MENU_STATE_OTA_SERVICE) {
        subMenuStartTime = millis();
        if (keyIndex == 1) {
            // Phím 1: Bật Dịch vụ OTA
            Serial.println("[PAGE 8-4] Nhan Phim 1 -> BAT Dich vu OTA & WiFi SoftAP");
            otaManager_start();
            showFeedback("OTA-REDY");
        } else if (keyIndex == 2) {
            // Phím 2: Tắt Dịch vụ OTA
            Serial.println("[PAGE 8-4] Nhan Phim 2 -> TAT Dich vu OTA & WiFi");
            otaManager_stop();
            showFeedback("OTA-OFF ");
        } else if (keyIndex == 8) {
            // Phím 8: Quay về Menu Root
            menuState = MENU_STATE_ROOT;
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");
        }
    }
}

void page8_loop() {
    // 1. Quản lý hiển thị phản hồi tạm thời (non-blocking 1s)
    if (menuState == MENU_STATE_FEEDBACK) {
        if (millis() - feedbackStartTime >= 1000) {
            menuState = MENU_STATE_ROOT;
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");

            // NR4-02: Chỉ khôi phục LED chỉ thị motor nếu phản hồi xuất phát từ trang Motor Select
            for (uint8_t k = 0; k < 8; k++) {
                tm.setLED(k, (prevMenuState == MENU_STATE_MOTOR_SELECT && selectedMotor >= 1 && selectedMotor <= 4 && k == selectedMotor - 1) ? 1 : 0);
            }
        }
        return;
    }

    // 2. NR-04: Quản lý Timeout 30s cho các Sub-menu con
    if (menuState != MENU_STATE_NONE && menuState != MENU_STATE_ROOT) {
        if (millis() - subMenuStartTime >= 30000) {
            Serial.println("[PAGE 8] Timeout 30s Sub-menu -> Tro ve Menu Root");
            menuState = MENU_STATE_ROOT;
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");
            for (uint8_t k = 0; k < 8; k++) tm.setLED(k, 0);
            return;
        }
    }

    // 3. Quản lý nhấp nháy 2 bước cho các lựa chọn trong Menu Root (8-x)
    if (menuState == MENU_STATE_ROOT && pendingMenuKey > 0) {
        unsigned long now = millis();

        // Kiểm tra Timeout 5s
        if (now - pendingMenuKeyTime >= 5000) {
            Serial.printf("[PAGE 8] Timeout 5s -> Huy chon Sub-menu %d\n", pendingMenuKey);
            pendingMenuKey = 0;
            tm.displayText("SEL  1-8");
        } else {
            // Nhấp nháy 300ms Sáng / 200ms Tắt
            unsigned long cycle = (now - pendingMenuKeyTime) % 500;
            bool currentBlinkState = (cycle < 300);

            if (currentBlinkState != menuBlinkOn) {
                menuBlinkOn = currentBlinkState;
                if (menuBlinkOn) {
                    tm.displayText(menuBlinkTexts[pendingMenuKey]);
                } else {
                    tm.displayText("        ");
                }
            }
        }
    }
}






