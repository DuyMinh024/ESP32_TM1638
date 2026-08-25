#ifndef PAGE_COMMON_H
#define PAGE_COMMON_H

#include <Arduino.h>
#include <TM1638plus.h>
#include <ESP32Servo.h>
#include "pinout.h"

// Định nghĩa Chế độ hệ thống
enum SystemMode {
    MODE_MAN = 0,   // Manual - Thủ công
    MODE_AUTO = 1   // Automatic - Tự động
};

// Khai báo các đối tượng và biến toàn cục dùng chung cho các Page
extern TM1638plus tm;
extern Servo servos[4];
extern int motorAngles[4];
extern uint8_t currentPage;
extern int currentSpeed; // Tốc độ toàn cục (Mặc định 50%, dải 0% - 100%)

extern SystemMode currentMode;    // Chế độ hoạt động hiện tại (MODE_MAN / MODE_AUTO)
extern uint8_t selectedMotor;    // Động cơ được chọn (1 -> 4)
extern uint16_t customPulseUs;   // Thông số xung cài đặt (us)

// Các hàm tiện ích dùng chung
void setMotorAngle(uint8_t motorIndex, int angle);
void updateDisplay(const char* prefix, int value = -1);

#endif // PAGE_COMMON_H

