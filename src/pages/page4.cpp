#include "pages/page4.h"
#include "pages/page6.h"
#include "pages/page7.h"

void page4_init() {
}

void page4_execute() {
    // Dừng các chế độ chuyển động tự động (nếu có)
    page6_stop();
    page7_stop();

    uint8_t mIdx = (selectedMotor >= 1 && selectedMotor <= 4) ? selectedMotor : 1;
    setMotorAngle(mIdx, 0);

    // Log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 4] Xac nhan Set goc -> Motor %d: 0 do\n", mIdx);

    // Hiển thị 7 đoạn: Mx    0
    char prefix[5];
    snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
    updateDisplay(prefix, 0);

    // Sáng LED đơn chỉ thị Motor đang chọn (LED 1..4)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == mIdx - 1) ? 1 : 0);
    }
}

void page4_loop() {
}


