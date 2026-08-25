#include "pages/page5.h"
#include "pages/page6.h"
#include "pages/page7.h"

void page5_init() {
}

void page5_execute() {
    // Dừng các chế độ chuyển động tự động (nếu có)
    page6_stop();
    page7_stop();

    // Đưa Servo về vị trí cực phải 180 độ
    currentServoAngle = 180;
    setServoAngle(currentServoAngle);

    // Log xác nhận ra Serial Monitor
    Serial.println("[PAGE 5] Nhan nut S5 -> Set goc: 180 do");

    // Hiển thị 7 đoạn: POS  180
    updateDisplay("POS ", 180);

    // Bật duy nhất LED 8 (ngoài cùng bên phải)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == 7) ? 1 : 0);
    }
}

void page5_loop() {
}


