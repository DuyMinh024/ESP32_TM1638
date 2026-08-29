#include "pages/page4.h"

void page4_init() {
}

void page4_execute() {
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            setMotorAngle(i + 1, MIN_SERVO_ANGLE);
        }
    }

    uint8_t mIdx = getFirstSelectedMotor();
    Serial.printf("[PAGE 4] Xac nhan Set Min %d do cho Group (Mask: 0x%02X)\n", MIN_SERVO_ANGLE, selectedMotorMask);

    // Hiển thị 7 đoạn: Mx   15
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, MIN_SERVO_ANGLE);

    // Sáng toàn bộ LED chỉ thị các Motor trong nhóm
    setMotorLED(0);
}

void page4_loop() {
}


