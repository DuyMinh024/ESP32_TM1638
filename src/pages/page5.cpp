#include "pages/page5.h"

void page5_init() {
}

void page5_execute() {
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            setMotorAngle(i + 1, MAX_SERVO_ANGLE);
        }
    }

    uint8_t mIdx = getFirstSelectedMotor();
    Serial.printf("[PAGE 5] Xac nhan Set Max %d do cho Group (Mask: 0x%02X)\n", MAX_SERVO_ANGLE, selectedMotorMask);

    // Hiển thị 7 đoạn: Mx  255
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, MAX_SERVO_ANGLE);

    // Sáng toàn bộ LED chỉ thị các Motor trong nhóm
    setMotorLED(0);
}

void page5_loop() {
}


