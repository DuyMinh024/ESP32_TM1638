#include "pages/page1.h"

void page1_init() {
    // Khởi tạo tài nguyên ban đầu cho Page 1 nếu cần
}

void page1_execute() {
    // Tăng tốc độ thêm 10%, giới hạn tối đa 100%
    if (currentSpeed < 100) {
        currentSpeed += 10;
        if (currentSpeed > 100) {
            currentSpeed = 100;
        }
    }

    // In log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 1] Nhan nut S1 -> Tang toc do: %d%%\n", currentSpeed);

    // Hiển thị LED 7 đoạn: SPD  xxx
    updateDisplay("SPD ", currentSpeed);

    // 8 LED đơn hiển thị dạng thanh đo Bar Graph theo % tốc độ
    uint8_t activeLeds = (currentSpeed * 8) / 100;
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, k < activeLeds ? 1 : 0);
    }
}

void page1_loop() {
    // Vòng lặp chạy nền nếu cần
}

