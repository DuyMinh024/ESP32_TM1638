#include "pages/page6.h"
#include "motion_controller.h"

void page6_init() {
    // Khởi tạo trang quản lý tốc độ S6
}

void page6_stop() {
}

void page6_execute() {
    page6_stop();

    const char* presetName = motion_cycleSpeedPreset();
    Serial.printf("[PAGE 6] Nhan S6 -> Chuyen cap toc do: %s (%d deg/s)\n", presetName, motion_getSpeed());

    // Hiển thị 7 đoạn: SPD SLOW / SPD MED  / SPD FAST
    tm.displayText(presetName);

    // Bật LED chỉ thị cấp tốc độ: LED 1 (Slow), LED 2 (Med), LED 3 (Fast)
    int spd = motion_getSpeed();
    for (uint8_t k = 0; k < 8; k++) {
        if (spd <= SPEED_SLOW) {
            tm.setLED(k, (k == 0) ? 1 : 0);
        } else if (spd <= SPEED_MED) {
            tm.setLED(k, (k == 1) ? 1 : 0);
        } else {
            tm.setLED(k, (k == 2) ? 1 : 0);
        }
    }
}

void page6_loop() {
}


