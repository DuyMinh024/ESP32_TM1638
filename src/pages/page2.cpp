#include "pages/page2.h"

void page2_init() {
    // Khởi tạo tài nguyên ban đầu cho Page 2 nếu cần
}

void page2_execute() {
    uint8_t mIdx = (selectedMotor >= 1 && selectedMotor <= 4) ? selectedMotor : 1;
    setMotorAngle(mIdx, motorAngles[mIdx - 1] + 5);

    // In log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 2] Nhan S2 -> Motor %d Quay Phai +5 do | Goc: %d do\n", mIdx, motorAngles[mIdx - 1]);

    // Hiển thị LED 7 đoạn: Mx  xxx
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, motorAngles[mIdx - 1]);

    // Sáng LED đơn chỉ thị Motor đang chọn (LED 1..4)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == mIdx - 1) ? 1 : 0);
    }
}

void page2_loop() {
    // Vòng lặp chạy nền nếu cần
}


