#include "pages/page3.h"

void page3_init() {
}

void page3_execute() {
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            setMotorAngle(i + 1, 135);
        }
    }

    uint8_t mIdx = getFirstSelectedMotor();
    Serial.printf("[PAGE 3] Xac nhan Set Home 135 do cho Group (Mask: 0x%02X)\n", selectedMotorMask);

    // Hiển thị 7 đoạn: Mx  135
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, 135);

    // Sáng toàn bộ LED chỉ thị các Motor trong nhóm
    setMotorLED(0);
}

void page3_loop() {
}

