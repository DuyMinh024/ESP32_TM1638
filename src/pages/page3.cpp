#include "pages/page3.h"
#include "pages/page6.h"
#include "pages/page7.h"

void page3_init() {
}

void page3_execute() {
    // Dừng các chế độ chuyển động tự động (nếu có)
    page6_stop();
    page7_stop();

    // Đưa Servo về góc trung tâm 90 độ
    currentServoAngle = 90;
    setServoAngle(currentServoAngle);

    // Log xác nhận ra Serial Monitor
    Serial.println("[PAGE 3] Nhan nut S3 -> Set Home: 90 do");

    // Hiển thị 7 đoạn: HOME  90
    updateDisplay("HOME", 90);

    // Bật 2 LED đơn ở chính giữa (LED 4 và LED 5, chỉ số 3 và 4)
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, (k == 3 || k == 4) ? 1 : 0);
    }
}

void page3_loop() {
}

