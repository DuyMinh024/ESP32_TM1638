#include "pages/page1.h"

void page1_init() {
    // Khởi tạo tài nguyên ban đầu cho Page 1 nếu cần
}

void page1_execute() {
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            setMotorAngle(i + 1, motorAngles[i] - 5);
        }
    }

    uint8_t mIdx = getFirstSelectedMotor();
    Serial.printf("[PAGE 1] Nhan S1 -> Group Quay Trai -5 do (Mask: 0x%02X) | Motor %d Goc: %d do\n",
                  selectedMotorMask, mIdx, motorAngles[mIdx - 1]);

    // Hiển thị LED 7 đoạn: Mx  xxx
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, motorAngles[mIdx - 1]);

    // Sáng toàn bộ LED chỉ thị các Motor trong nhóm
    setMotorLED(0);
}

void page1_loop() {
    // Vòng lặp chạy nền nếu cần
}


