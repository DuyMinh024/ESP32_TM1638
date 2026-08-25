#include <Arduino.h>
#include <TM1638plus.h>
#include <ESP32Servo.h>
#include "pinout.h"
#include "page_manager.h"
#include "ota_manager.h"

// ==========================================
// 1. KHỞI TẠO ĐỐI TƯỢNG VÀ BIẾN TOÀN CỤC
// ==========================================
TM1638plus tm(TM_STB_PIN, TM_CLK_PIN, TM_DIO_PIN, true);
Servo servos[4];

int motorAngles[4] = {90, 90, 90, 90}; // Góc mặc định 90 độ cho 4 Motor
int currentSpeed = 50;                  // Tốc độ mặc định ban đầu 50%
SystemMode currentMode = MODE_MAN;     // Mặc định chế độ Manual
uint8_t selectedMotor = 1;             // Động cơ chọn mặc định 1
uint16_t customPulseUs = 1500;         // Thông số xung mặc định 1500us

static uint8_t lastButtonState = 0;
static unsigned long lastButtonReadTime = 0;
static const unsigned long DEBOUNCE_MS = 150;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n========================================================");
  Serial.println("   ESP32-S3 + TM1638 + 4x SG90 Servos Multi-Motor System");
  Serial.println("========================================================");

  // 1. Khởi tạo TM1638
  tm.displayBegin();
  tm.brightness(3);
  tm.reset();

  // 2. Khởi tạo 4 Servo SG90 (Channels 0-3)
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  const uint8_t servoPins[4] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN};
  for (uint8_t i = 0; i < 4; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(servoPins[i], 500, 2400);
    setMotorAngle(i + 1, 90);
  }

  // 3. Khởi tạo dịch vụ OTA
  otaManager_init();

  // 4. Khởi tạo hệ thống quản lý Page (Page 1 -> Page 8)
  pageManager_init();

  // Hiển thị chào mừng ban đầu
  tm.displayText("PAGE-SYS");
  delay(1200);
  updateDisplay("M1  ", motorAngles[0]);
  tm.setLED(0, 1); // Bật LED 1 chỉ thị Motor 1 đang chọn mặc định
}

void loop() {
  // 0. Chạy vòng lặp dịch vụ nạp OTA
  otaManager_loop();

  // 1. Đọc trạng thái 8 nút bấm (Non-blocking debounce 150ms)
  unsigned long now = millis();
  if (!otaManager_isUploading() && (now - lastButtonReadTime >= DEBOUNCE_MS)) {
    uint8_t buttons = tm.readButtons();

    // 2. Bắt sự kiện khi nhấn nút mới
    if (buttons != 0 && buttons != lastButtonState) {
      lastButtonReadTime = now;

      for (uint8_t i = 0; i < 8; i++) {
        if (buttons & (1 << i)) {
          // Tắt các LED đơn cũ trước khi bật LED mới
          for (uint8_t k = 0; k < 8; k++) tm.setLED(k, 0);

          // Kích hoạt Page tương ứng (1 -> 8)
          pageManager_handleButton(i + 1);
          break; // Chỉ xử lý phím đầu tiên phát hiện được
        }
      }
    }
    lastButtonState = buttons;
  }

  // 3. Chạy vòng lặp nền cho Page đang hoạt động (Nội dung hiển thị sẽ không đè lên khi đang nạp OTA)
  if (!otaManager_isUploading()) {
    pageManager_loop();
  }
}

// ==========================================
// CÁC HÀM TIỆN ÍCH DÙNG CHUNG
// ==========================================
void setMotorAngle(uint8_t motorIndex, int angle) {
  if (motorIndex < 1 || motorIndex > 4) return;
  angle = constrain(angle, 0, 180);
  motorAngles[motorIndex - 1] = angle;
  servos[motorIndex - 1].write(angle);
  Serial.printf("[SERVO] Motor %d dat goc: %d do\n", motorIndex, angle);
}

void updateDisplay(const char* prefix, int value) {
  char buffer[9];
  if (value >= 0) {
    snprintf(buffer, sizeof(buffer), "%-4s%4d", prefix, value);
  } else {
    snprintf(buffer, sizeof(buffer), "%-8s", prefix);
  }
  tm.displayText(buffer);
}

