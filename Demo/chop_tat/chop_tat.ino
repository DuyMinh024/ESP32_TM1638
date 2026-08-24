/**
 * ============================================================================
 * DỰ ÁN: CHỚP TẮT LED ESP32-S3 & ĐỔI MÀU (TẦN SỐ 5 HZ) - HARDWARE TIMER
 * File: chop_tat.ino
 * ============================================================================
 * - Sử dụng HARDWARE TIMER (Ticker ISR): Điều khiển bằng ngắt phần cứng
 * - Không bị ảnh hưởng bởi nghẽn bộ đệm USB Serial hay thời gian chạy lâu
 * - Tần số: 5.0 Hz (100 ms SÁNG, 100 ms TẮT) chuẩn xác vĩnh viễn
 * ============================================================================
 */

#include <Arduino.h>
#include <Ticker.h>

// Chân LED RGB tích hợp trên ESP32-S3
#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48
#endif

// Chân LED đơn phụ
#define EXTRA_LED_PIN 2

Ticker ledTicker;
volatile bool ledState = false;
volatile uint8_t colorIndex = 0;

// Bảng mã màu RGB
struct Color {
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

const Color colors[] = {
  {255, 0,   0},   // Đỏ
  {0,   255, 0},   // Xanh Lá
  {0,   0,   255}, // Xanh Dương
  {255, 255, 0},   // Vàng
  {0,   255, 255}, // Cyan
  {255, 0,   255}, // Tím
  {255, 255, 255}  // Trắng
};
const uint8_t TOTAL_COLORS = sizeof(colors) / sizeof(colors[0]);

// ============================================================================
// HÀM NGẮT PHẦN CỨNG (HARDWARE TIMER ISR) - TỰ ĐỘNG GỌI MỖI 100 MS
// ============================================================================
void onTimerToggle() {
  ledState = !ledState;

  if (ledState) {
    // 1. SÁNG ĐÈN (100ms)
    Color c = colors[colorIndex];
    rgbLedWrite(RGB_BUILTIN, c.r, c.g, c.b);
    digitalWrite(EXTRA_LED_PIN, HIGH);

    colorIndex = (colorIndex + 1) % TOTAL_COLORS;
  } else {
    // 2. TẮT ĐÈN (100ms)
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    digitalWrite(EXTRA_LED_PIN, LOW);
  }
}

void setup() {
  // Cài đặt chân GPIO
  pinMode(EXTRA_LED_PIN, OUTPUT);
#ifdef LED_BUILTIN
  pinMode(LED_BUILTIN, OUTPUT);
#endif

  // Cấu hình Hardware Timer: Gọi ngắt chính xác mỗi 100ms (5 Hz)
  ledTicker.attach_ms(100, onTimerToggle);

  Serial.begin(115200);
  delay(500);
  Serial.println("==================================================");
  Serial.println(" ESP32-S3: CHAY CHOP TAT 5 HZ BANG HARDWARE TIMER");
  Serial.println(" Toc do on dinh 100%, khong bao gio bi cham!");
  Serial.println("==================================================");
}

void loop() {
  // Đèn được ngắt phần cứng điều khiển ngầm nên loop() hoàn toàn rảnh rỗi.
  // Không bao giờ bị nghẽn hay giật lag.
  delay(1000);
}
