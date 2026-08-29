#include "pages/page7.h"
#include "page_manager.h"
#include "ota_manager.h"

static bool isStandby = false;
static bool isWakingUp = false;
static unsigned long wakeupTime = 0;

void page7_init() {
    isStandby = false;
    isWakingUp = false;
    wakeupTime = 0;
}

void page7_stop() {
    // Không can thiệp nếu đang ở Standby
}

bool page7_isStandby() {
    return isStandby;
}

void page7_execute() {
    isStandby = true;
    isWakingUp = false;

    Serial.println("[PAGE 7] Xac nhan Tat nguon -> He thong vao che do STANDBY");

    // 1. Ngắt xung 4 Servo (giải phóng động cơ thả lỏng, tiết kiệm điện)
    for (uint8_t i = 0; i < 4; i++) {
        servos[i].detach();
    }

    // 2. F3: Tắt dịch vụ Wi-Fi AP và OTA khi vào Standby để tiết kiệm năng lượng tối đa
    if (otaManager_isServiceActive()) {
        otaManager_stop();
    }

    // 3. Tắt toàn bộ 8 LED 7 đoạn (màn hình tối đen hoàn toàn)
    tm.displayText("        ");

    // 4. Tắt toàn bộ 8 LED đơn
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, 0);
    }
}

void page7_wakeup() {
    if (!isStandby) return;

    isStandby = false;
    isWakingUp = true;
    wakeupTime = millis();

    Serial.println("[PAGE 7] Nhan nut S7 -> He thong DA BAT NGUON (Wakeup)");

    // 1. REV8-06: Thiết lập tần số 50Hz trước khi gắn lại xung 4 Servo và khôi phục góc quay cũ
    const uint8_t servoPins[4] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN};
    for (uint8_t i = 0; i < 4; i++) {
        servos[i].attach(servoPins[i], 500, 2500, i);
        setMotorAngle(i + 1, motorAngles[i]);
    }

    // 2. Khôi phục dịch vụ Wi-Fi AP & OTA
    if (!otaManager_isServiceActive()) {
        otaManager_start();
    }

    // 3. REV8-10: Reset biến Auto Sweep khi thức dậy
    resetAutoSweep();

    // 3. Tắt 8 LED đơn
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, 0);
    }

    // 4. Hiển thị thông báo PWR   ON trong 1 giây
    tm.displayText("PWR   ON");
}

void page7_loop() {
    if (isStandby) {
        return;
    }

    if (isWakingUp) {
        if (millis() - wakeupTime >= 1000) {
            isWakingUp = false;
            // Khôi phục màn hình trạng thái cũ cho Motor đang chọn
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
            setMotorLED(0);
        }
    }
}


