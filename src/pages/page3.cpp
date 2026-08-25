#include "pages/page3.h"
#include "pages/page6.h"
#include "pages/page7.h"

void page3_init() {
}

void page3_execute() {
    // Dừng các chế độ chuyển động tự động (nếu có)
    page6_stop();
    page7_stop();

    uint8_t mIdx = (selectedMotor >= 1 && selectedMotor <= 4) ? selectedMotor : 1;
    setMotorAngle(mIdx, 90);

    // Log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 3] Xac nhan Set Home -> Motor %d: 90 do\n", mIdx);

    // Hiển thị 7 đoạn: Mx   90
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, 90);

    // Sáng LED đơn chỉ thị Motor đang chọn (LED 1..4)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == mIdx - 1) ? 1 : 0);
    }
}

void page3_loop() {
}

