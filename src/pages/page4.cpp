#include "pages/page4.h"
#include "pages/page6.h"
#include "pages/page7.h"

void page4_init() {
}

void page4_execute() {
    // Dừng các chế độ chuyển động tự động (nếu có)
    page6_stop();
    page7_stop();

    // Đưa Servo về vị trí cực trái 0 độ
    currentServoAngle = 0;
    setServoAngle(currentServoAngle);

    // Log xác nhận ra Serial Monitor
    Serial.println("[PAGE 4] Nhan nut S4 -> Set goc: 0 do");

    // Hiển thị 7 đoạn: POS    0
    updateDisplay("POS ", 0);

    // Bật duy nhất LED 1 (ngoài cùng bên trái)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == 0) ? 1 : 0);
    }
}

void page4_loop() {
}


