#ifndef PAGE_COMMON_H
#define PAGE_COMMON_H

#include <Arduino.h>
#include <TM1638plus.h>
#include "pinout.h"

// Giới hạn hành trình góc an toàn của động cơ Servo RDS51150
#define MIN_SERVO_ANGLE   15    // Góc cực tiểu an toàn (độ)
#define MAX_SERVO_ANGLE   255   // Góc cực đại an toàn (độ)

// Bộ phát xung PWM LEDC phần cứng cho Servo (Độ phân giải siêu mịn 16-bit, 65,536 nấc phân giải)
class ServoChannel {
private:
    int8_t _pin = -1;
    int8_t _channel = -1;
    int _minUs = 500;
    int _maxUs = 2500;
    bool _attached = false;

public:
    ServoChannel() : _pin(-1), _channel(-1), _minUs(500), _maxUs(2500), _attached(false) {}

    void setPeriodHertz(int hertz) {
        // Tần số tiêu chuẩn 50Hz (chu kỳ 20ms = 20,000us)
    }

    bool attach(int pin, int minUs = 500, int maxUs = 2500, int channel = 0) {
        _pin = pin;
        _minUs = minUs;
        _maxUs = maxUs;
        _channel = channel;

        // Tần số 50Hz, độ phân giải 14-bit phần cứng ESP32-S3 (0..16383). 1 tick = 20,000us / 16384 ≈ 1.22us
        double res = ledcSetup(_channel, 50, 14);
        if (res == 0) {
            log_e("ledcSetup failed on channel %d", _channel);
            return false;
        }
        ledcAttachPin(_pin, _channel);
        _attached = true;
        return true;
    }

    void detach() {
        if (_attached && _pin >= 0) {
            ledcDetachPin(_pin);
            _attached = false;
        }
    }

    void writeMicroseconds(float pulseUs) {
        if (!_attached || _channel < 0) return;
        if (pulseUs < (float)_minUs) pulseUs = (float)_minUs;
        if (pulseUs > (float)_maxUs) pulseUs = (float)_maxUs;
        // Tính toán duty 14-bit: duty = round((pulseUs / 20000.0) * 16383.0)
        uint32_t duty = (uint32_t)roundf((pulseUs / 20000.0f) * 16383.0f);
        ledcWrite(_channel, duty);
    }

    void write(float angle) {
        if (angle < (float)MIN_SERVO_ANGLE) angle = (float)MIN_SERVO_ANGLE;
        if (angle > (float)MAX_SERVO_ANGLE) angle = (float)MAX_SERVO_ANGLE;
        float pulseUs = 500.0f + angle * (2000.0f / 270.0f);
        writeMicroseconds(pulseUs);
    }

    bool attached() const {
        return _attached;
    }
};

// Định nghĩa Chế độ hệ thống
enum SystemMode {
    MODE_MAN = 0,   // Manual - Thủ công
    MODE_AUTO = 1   // Automatic - Tự động
};

// Khai báo các đối tượng và biến toàn cục dùng chung cho các Page
extern TM1638plus tm;
extern ServoChannel servos[4];
extern int motorAngles[4];
extern uint8_t currentPage;
extern SystemMode currentMode;    // Chế độ hoạt động hiện tại (MODE_MAN / MODE_AUTO)
extern uint8_t selectedMotor;    // Động cơ chính được chọn (1 -> 4)
extern uint8_t selectedMotorMask; // Mặt nạ bit các động cơ được chọn (Bit 0..3: Motor 1..4)
extern bool isEStopLatched;       // SW-01: Trạng thái chốt Dừng Khẩn Cấp (E-Stop Latched)

// Các hàm tiện ích dùng chung
void setMotorAngle(uint8_t motorIndex, int angle, bool silent = false);
void setMotorLED(uint8_t motorIdx = 0);
void updateDisplay(const char* prefix, int value = -1);

// Các hàm hỗ trợ quản lý nhóm động cơ (Multi-Motor)
bool isMotorSelected(uint8_t motorIdx);
void setSelectedMotorMask(uint8_t mask);
uint8_t getFirstSelectedMotor();
uint8_t countSelectedMotors();

// SW-01: Các hàm quản lý an toàn E-Stop
void triggerEStop();
void resetEStop();

#endif // PAGE_COMMON_H

