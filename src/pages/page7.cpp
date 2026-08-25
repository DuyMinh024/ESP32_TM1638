#include "pages/page7.h"

static bool isPlayback = false;

void page7_init() {
    isPlayback = false;
}

void page7_stop() {
    isPlayback = false;
}

void page7_execute() {
    page7_stop();

    // Log xác nhận ra Serial Monitor
    Serial.println("[PAGE 7] Nut S7 chua gan chuc nang (Reserved)");

    // Hiển thị 7 đoạn: RES    7
    updateDisplay("RES ", 7);

    // Tắt toàn bộ 8 LED đơn
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, 0);
    }
}

void page7_loop() {
    // Vòng lặp chạy nền trống cho trang dự phòng
}


