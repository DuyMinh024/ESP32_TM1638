#include <Arduino.h>
#include <TM1638plus.h>
#include "pinout.h"
#include "page_manager.h"
#include "ota_manager.h"
#include "cmd_parser.h"
#include "motion_controller.h"

// ==========================================
// 1. KHỞI TẠO ĐỐI TƯỢNG VÀ BIẾN TOÀN CỤC
// ==========================================
TM1638plus tm(TM_STB_PIN, TM_CLK_PIN, TM_DIO_PIN, true);
ServoChannel servos[4];

int motorAngles[4] = {135, 135, 135, 135}; // Góc mặc định Home 135 độ cho 4 Motor 270 độ
SystemMode currentMode = MODE_MAN;     // Mặc định chế độ Manual
uint8_t selectedMotor = 1;             // Động cơ chính chọn mặc định 1
uint8_t selectedMotorMask = 0b00000001; // Mặt nạ bit chọn động cơ (Mặc định chọn Motor 1)
bool isEStopLatched = false;            // SW-01: Trạng thái chốt Dừng Khẩn Cấp (E-Stop Latched)

// F2 + F4 + F10: Bộ lọc khử rung trạng thái ổn định & Bắt cạnh tích cực khi nhấn
static uint8_t stableButtonState = 0;
static uint8_t lastDebounceState = 0;
static unsigned long lastDebounceTime = 0;
static unsigned long lastScanTime = 0;
static const unsigned long SCAN_INTERVAL_MS = 15;     // Quét phím định kỳ 15ms (F10)
static const unsigned long DEBOUNCE_STABLE_MS = 30;   // Trạng thái tiếp điểm phải ổn định >= 30ms (F2)

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n========================================================");
  Serial.println("   ESP32-S3 + TM1638 + 74HC245 + 4x RDS51150 (270 Deg)");
  Serial.println("========================================================");

  // 1. Khởi tạo TM1638
  tm.displayBegin();
  tm.brightness(3);
  tm.reset();

  // 2. Khởi tạo 4 Servo RDS51150 qua 4 kênh LEDC Hardware độc lập (Channels 0-3)
  const uint8_t servoPins[4] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN};
  for (uint8_t i = 0; i < 4; i++) {
    servos[i].attach(servoPins[i], 500, 2500, i);
    setMotorAngle(i + 1, 135);
  }

  // 3. Khởi tạo bộ nội suy quỹ đạo chuyển động S-Curve
  motion_init();

  // 4. Khởi tạo dịch vụ OTA & Wi-Fi SoftAP
  otaManager_init();
  otaManager_start();

  // 5. Khởi tạo hệ thống quản lý Page (Page 1 -> Page 8)
  pageManager_init();

  // 6. Khởi tạo bộ nhận lệnh Command Parser (Serial COM & Wi-Fi TCP Socket)
  cmdParser_init();

  // Hiển thị chào mừng ban đầu
  tm.displayText("PAGE-SYS");
  delay(1200);
  updateDisplay("M1  ", motorAngles[0]);
  tm.setLED(0, 1); // Bật LED 1 chỉ thị Motor 1 đang chọn mặc định
}

void loop() {
  // 0. Chạy vòng lặp dịch vụ nạp OTA
  otaManager_loop();

  // 1. F2 + F4 + F10: Đọc và khử rung phím định kỳ 15ms
  unsigned long now = millis();
  if (!otaManager_isUploading() && (now - lastScanTime >= SCAN_INTERVAL_MS)) {
    lastScanTime = now;
    uint8_t rawButtons = tm.readButtons();

    // Reset bộ đếm ổn định nếu phát hiện thay đổi trạng thái chân phím
    if (rawButtons != lastDebounceState) {
      lastDebounceState = rawButtons;
      lastDebounceTime = now;
    }

    // Xác nhận trạng thái ổn định khi duy trì liên tục >= DEBOUNCE_STABLE_MS
    if ((now - lastDebounceTime) >= DEBOUNCE_STABLE_MS) {
      if (rawButtons != stableButtonState) {
        // F4: Bắt cạnh tích cực khi nhấn mới (Rising Edge Detection)
        uint8_t newlyPressed = rawButtons & ~stableButtonState;
        stableButtonState = rawButtons;

        if (newlyPressed != 0) {
          for (uint8_t i = 0; i < 8; i++) {
            if (newlyPressed & (1 << i)) {
              // Tắt các LED đơn cũ trước khi bật LED mới
              for (uint8_t k = 0; k < 8; k++) tm.setLED(k, 0);

              // Kích hoạt Page tương ứng (1 -> 8)
              pageManager_handleButton(i + 1);
              break; // Chỉ xử lý phím đầu tiên phát hiện được
            }
          }
        }
      }
    }
  }

  // 2. Phân tích và phản hồi lệnh từ PC (USB Serial & Wi-Fi TCP Socket)
  if (!otaManager_isUploading()) {
    cmdParser_loop();
  }

  // 3. Chạy vòng lặp nền cho Page đang hoạt động
  if (!otaManager_isUploading()) {
    pageManager_loop();
  }

  // 4. Chạy vòng lặp nội suy quỹ đạo chuyển động S-Curve (50Hz Tick)
  if (!otaManager_isUploading()) {
    motion_loop();
  }
}

// ==========================================
// CÁC HÀM TIỆN ÍCH DÙNG CHUNG
// ==========================================
void setMotorAngle(uint8_t motorIndex, int angle, bool silent) {
  if (isEStopLatched) return; // SW-01: Chặn tuyệt đối phát xung khi E-Stop đang Latched
  if (motorIndex < 1 || motorIndex > 4) return;
  angle = constrain(angle, MIN_SERVO_ANGLE, MAX_SERVO_ANGLE);
  motorAngles[motorIndex - 1] = angle;
  // Xuất xung trực tiếp qua phương thức write() độ phân giải 16-bit
  servos[motorIndex - 1].write((float)angle);
  if (!silent) {
    float pulseUs = 500.0f + (float)angle * (2000.0f / 270.0f);
    Serial.printf("[SERVO] Motor %d dat goc: %d do (Xung: %.1f us - LEDC 14-Bit)\n", motorIndex, angle, pulseUs);
  }
}

void triggerEStop() {
  isEStopLatched = true;
  currentMode = MODE_MAN;
  motion_stop();
  for (uint8_t i = 0; i < 4; i++) {
    servos[i].detach();
  }
  tm.displayText("E-STOP  ");
  for (uint8_t k = 0; k < 8; k++) {
    tm.setLED(k, 1);
  }
  Serial.println("[SAFETY] !!! EMERGENCY STOP LATCHED !!! Detached all servos.");
}

void resetEStop() {
  isEStopLatched = false;
  const uint8_t servoPins[4] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN};
  for (uint8_t i = 0; i < 4; i++) {
    servos[i].attach(servoPins[i], 500, 2500, i);
    servos[i].write((float)motorAngles[i]);
  }
  uint8_t mIdx = getFirstSelectedMotor();
  char prefix[5];
  snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
  updateDisplay(prefix, motorAngles[mIdx - 1]);
  setMotorLED(0);
  Serial.println("[SAFETY] Emergency Stop cleared. Resumed Normal Operation.");
}

void setMotorLED(uint8_t motorIdx) {
  for (uint8_t k = 0; k < 8; k++) {
    if (motorIdx > 0) {
      tm.setLED(k, (motorIdx <= 4 && k == motorIdx - 1) ? 1 : 0);
    } else {
      bool on = (k < 4) && ((selectedMotorMask & (1 << k)) != 0);
      tm.setLED(k, on ? 1 : 0);
    }
  }
}

bool isMotorSelected(uint8_t motorIdx) {
  if (motorIdx < 1 || motorIdx > 4) return false;
  return (selectedMotorMask & (1 << (motorIdx - 1))) != 0;
}

void setSelectedMotorMask(uint8_t mask) {
  mask &= 0x0F; // Chỉ lấy 4 bit thấp (Motor 1..4)
  if (mask == 0) mask = 0b00000001; // Guard: Luôn có ít nhất 1 motor
  selectedMotorMask = mask;
  selectedMotor = getFirstSelectedMotor();
}

uint8_t getFirstSelectedMotor() {
  for (uint8_t i = 0; i < 4; i++) {
    if (selectedMotorMask & (1 << i)) {
      return i + 1;
    }
  }
  return 1;
}

uint8_t countSelectedMotors() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (selectedMotorMask & (1 << i)) count++;
  }
  return count;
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

