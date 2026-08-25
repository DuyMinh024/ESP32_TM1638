#include "pages/page1.h"

void page1_init() {
    // Khởi tạo tài nguyên ban đầu cho Page 1 nếu cần
}

void page1_execute() {
    uint8_t mIdx = (selectedMotor >= 1 && selectedMotor <= 4) ? selectedMotor : 1;
    setMotorAngle(mIdx, motorAngles[mIdx - 1] - 5);

    // In log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 1] Nhan S1 -> Motor %d Quay Trai -5 do | Goc: %d do\n", mIdx, motorAngles[mIdx - 1]);

    // Hiển thị LED 7 đoạn: Mx  xxx
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, motorAngles[mIdx - 1]);

    // Sáng LED đơn chỉ thị Motor đang chọn (LED 1..4)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == mIdx - 1) ? 1 : 0);
    }
}

void page1_loop() {
    // Vòng lặp chạy nền nếu cần
}


