#ifndef MOTION_CONTROLLER_H
#define MOTION_CONTROLLER_H

#include <Arduino.h>
#include "pages/page_common.h"

// Cấu hình an toàn cơ khí riêng biệt cho từng khớp (Section 20.3)
struct JointConfig {
    float minAngle;         // Góc giới hạn cơ khí nhỏ nhất (độ)
    float maxAngle;         // Góc giới hạn cơ khí lớn nhất (độ)
    float minPulseUs;       // Độ rộng xung nhỏ nhất (mặc định 500.0us)
    float maxPulseUs;       // Độ rộng xung lớn nhất (mặc định 2500.0us)
    float maxVelocity;      // Vận tốc góc cực đại cho phép (độ/giây)
    float maxAcceleration;  // Gia tốc góc cực đại cho phép (độ/giây^2)
};

extern const JointConfig ROBOT_JOINTS[4];

enum SpeedPreset {
    SPEED_SLOW = 30,    // 30 độ/s (Rất êm, tải nặng)
    SPEED_MED  = 60,    // 60 độ/s (Tiêu chuẩn cân bằng)
    SPEED_FAST = 120    // 120 độ/s (Không tải, chuyển động nhanh)
};

// Khởi tạo bộ nội suy chuyển động
void motion_init();

// Khởi động chuyển động 1 motor theo thời gian kèm Motion ID (Handshake)
void motion_startMove(uint8_t motorIdx, float targetAngle, unsigned long durationMs = 0, uint32_t motionId = 0);

// Khởi động chuyển động đồng bộ 4 motor theo thời gian kèm Motion ID
void motion_startMulti(float a1, float a2, float a3, float a4, unsigned long durationMs = 0, uint32_t motionId = 0);

// Khởi động chuyển động cho nhóm motor đang chọn
void motion_startGroup(float targetAngle, unsigned long durationMs = 0, uint32_t motionId = 0);

// Các lệnh can thiệp thời gian thực (Realtime Interrupts)
void motion_pause();
void motion_resume();
void motion_stop();
bool motion_isPaused();

// Kiểm tra xem có motor nào đang trong quá trình chuyển động nội suy không
bool motion_isMoving();

// Cài đặt / Đọc tốc độ góc mặc định (°/s)
void motion_setSpeed(int degPerSec);
int motion_getSpeed();

// Chuyển đổi vòng quanh 3 cấp tốc độ (SLOW -> MED -> FAST -> SLOW)
const char* motion_cycleSpeedPreset();
const char* motion_getSpeedPresetName();

// Vòng lặp tính toán vi bước 100Hz (10ms) chạy trong loop()
void motion_loop();

#endif // MOTION_CONTROLLER_H
