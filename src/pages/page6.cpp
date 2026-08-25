#include "pages/page6.h"

static bool isSweeping = false;

void page6_init() {
    isSweeping = false;
}

void page6_stop() {
    isSweeping = false;
}

void page6_execute() {
    page6_stop();

    // Log xác nhận ra Serial Monitor
    Serial.println("[PAGE 6] Nut S6 chua gan chuc nang (Reserved)");

    // Hiển thị 7 đoạn: RES    6
    updateDisplay("RES ", 6);

    // Tắt toàn bộ 8 LED đơn
    for (uint8_t k = 0; k < 8; k++) {
        tm.setLED(k, 0);
    }
}

void page6_loop() {
    // Vòng lặp chạy nền trống cho trang dự phòng
}


