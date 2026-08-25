#include "pages/page2.h"

void page2_init() {
    // Khởi tạo tài nguyên ban đầu cho Page 2 nếu cần
}

void page2_execute() {
    // Giảm tốc độ 10%, giới hạn tối thiểu 0%
    if (currentSpeed > 0) {
        currentSpeed -= 10;
        if (currentSpeed < 0) {
            currentSpeed = 0;
        }
    }

    // In log xác nhận ra Serial Monitor
    Serial.printf("[PAGE 2] Nhan nut S2 -> Giam toc do: %d%%\n", currentSpeed);

    // Hiển thị LED 7 đoạn: SPD  xxx
    updateDisplay("SPD ", currentSpeed);

    // 8 LED đơn hiển thị dạng thanh đo Bar Graph theo % tốc độ
    uint8_t activeLeds = (currentSpeed * 8) / 100;
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, k < activeLeds ? 1 : 0);
    }
}

void page2_loop() {
    // Vòng lặp chạy nền nếu cần
}

