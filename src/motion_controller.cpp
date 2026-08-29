#include "motion_controller.h"
#include "cmd_parser.h"

// Bảng cấu hình giới hạn an toàn cơ khí riêng cho 4 khớp cánh tay robot (Section 20.3)
const JointConfig ROBOT_JOINTS[4] = {
    { 15.0f, 255.0f, 500.0f, 2500.0f, 180.0f, 360.0f }, // Khớp 1: Đế xoay (Base)
    { 30.0f, 240.0f, 500.0f, 2500.0f, 120.0f, 240.0f }, // Khớp 2: Cánh tay chính (Shoulder)
    { 20.0f, 250.0f, 500.0f, 2500.0f, 150.0f, 300.0f }, // Khớp 3: Cánh tay phụ (Elbow)
    { 15.0f, 255.0f, 500.0f, 2500.0f, 200.0f, 400.0f }  // Khớp 4: Khâu gắp / Cổ tay (Wrist/Gripper)
};

struct JointTrajectory {
    bool active;
    float startAngle;
    float targetAngle;
    float currentFilteredAngle;
    unsigned long startTime;
    unsigned long durationMs;
    uint32_t motionId;
};

static JointTrajectory joints[4];
static int currentSpeed = SPEED_MED; // 60 độ/s
static unsigned long lastTickTime = 0;
static const unsigned long TICK_INTERVAL_MS = 10; // 100Hz (10ms / tick) - Section 19 & 20

// Quản lý trạng thái Tạm dừng (Pause / Resume) thời gian thực
static bool motionPaused = false;
static unsigned long pauseStartTime = 0;

void motion_init() {
    motionPaused = false;
    pauseStartTime = 0;
    for (uint8_t i = 0; i < 4; i++) {
        joints[i].active = false;
        joints[i].startAngle = (float)motorAngles[i];
        joints[i].targetAngle = (float)motorAngles[i];
        joints[i].currentFilteredAngle = (float)motorAngles[i];
        joints[i].startTime = 0;
        joints[i].durationMs = 0;
        joints[i].motionId = 0;
    }
}

void motion_setSpeed(int degPerSec) {
    if (degPerSec < 5) degPerSec = 5;
    if (degPerSec > 300) degPerSec = 300;
    currentSpeed = degPerSec;
}

int motion_getSpeed() {
    return currentSpeed;
}

const char* motion_cycleSpeedPreset() {
    if (currentSpeed <= SPEED_SLOW) {
        currentSpeed = SPEED_MED;
    } else if (currentSpeed <= SPEED_MED) {
        currentSpeed = SPEED_FAST;
    } else {
        currentSpeed = SPEED_SLOW;
    }
    return motion_getSpeedPresetName();
}

const char* motion_getSpeedPresetName() {
    if (currentSpeed <= SPEED_SLOW) return "SPD SLOW";
    if (currentSpeed <= SPEED_MED)  return "SPD MED ";
    return "SPD FAST";
}

void motion_startMove(uint8_t motorIdx, float targetAngle, unsigned long durationMs, uint32_t motionId) {
    if (motorIdx < 1 || motorIdx > 4 || isEStopLatched) return;
    uint8_t i = motorIdx - 1;

    // Giới hạn theo JointConfig riêng của từng khớp
    if (targetAngle < ROBOT_JOINTS[i].minAngle) targetAngle = ROBOT_JOINTS[i].minAngle;
    if (targetAngle > ROBOT_JOINTS[i].maxAngle) targetAngle = ROBOT_JOINTS[i].maxAngle;

    float startA = joints[i].active ? joints[i].currentFilteredAngle : (float)motorAngles[i];

    if (durationMs == 0) {
        float delta = fabsf(targetAngle - startA);
        durationMs = (unsigned long)((delta * 1000.0f) / (float)currentSpeed);
        if (durationMs < 50) durationMs = 50; // Tối thiểu 50ms
    }

    joints[i].active = true;
    joints[i].startAngle = startA;
    joints[i].targetAngle = targetAngle;
    joints[i].currentFilteredAngle = startA;
    joints[i].startTime = millis();
    joints[i].durationMs = durationMs;
    joints[i].motionId = motionId;

    Serial.printf("[MOTION] Start M%d (ID:%lu): %.2f -> %.2f deg in %lu ms\n",
                  motorIdx, motionId, startA, targetAngle, durationMs);
}

void motion_startMulti(float a1, float a2, float a3, float a4, unsigned long durationMs, uint32_t motionId) {
    if (isEStopLatched) return;
    float targets[4] = {a1, a2, a3, a4};

    unsigned long maxAutoDur = 0;
    for (uint8_t i = 0; i < 4; i++) {
        if (targets[i] < 0.0f) continue;
        if (targets[i] < ROBOT_JOINTS[i].minAngle) targets[i] = ROBOT_JOINTS[i].minAngle;
        if (targets[i] > ROBOT_JOINTS[i].maxAngle) targets[i] = ROBOT_JOINTS[i].maxAngle;

        float startA = joints[i].active ? joints[i].currentFilteredAngle : (float)motorAngles[i];
        float delta = fabsf(targets[i] - startA);
        unsigned long d = (unsigned long)((delta * 1000.0f) / (float)currentSpeed);
        if (d > maxAutoDur) maxAutoDur = d;
    }

    if (durationMs == 0) {
        durationMs = (maxAutoDur < 50) ? 50 : maxAutoDur;
    }

    unsigned long now = millis();
    for (uint8_t i = 0; i < 4; i++) {
        if (targets[i] < 0.0f) continue;
        float startA = joints[i].active ? joints[i].currentFilteredAngle : (float)motorAngles[i];
        joints[i].active = true;
        joints[i].startAngle = startA;
        joints[i].targetAngle = targets[i];
        joints[i].currentFilteredAngle = startA;
        joints[i].startTime = now;
        joints[i].durationMs = durationMs;
        joints[i].motionId = motionId;
    }

    Serial.printf("[MOTION] Start Multi (ID:%lu): [%.1f, %.1f, %.1f, %.1f] in %lu ms\n",
                  motionId, targets[0], targets[1], targets[2], targets[3], durationMs);
}

void motion_startGroup(float targetAngle, unsigned long durationMs, uint32_t motionId) {
    if (isEStopLatched) return;

    unsigned long maxAutoDur = 0;
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            float tA = targetAngle;
            if (tA < ROBOT_JOINTS[i].minAngle) tA = ROBOT_JOINTS[i].minAngle;
            if (tA > ROBOT_JOINTS[i].maxAngle) tA = ROBOT_JOINTS[i].maxAngle;

            float startA = joints[i].active ? joints[i].currentFilteredAngle : (float)motorAngles[i];
            float delta = fabsf(tA - startA);
            unsigned long d = (unsigned long)((delta * 1000.0f) / (float)currentSpeed);
            if (d > maxAutoDur) maxAutoDur = d;
        }
    }

    if (durationMs == 0) {
        durationMs = (maxAutoDur < 50) ? 50 : maxAutoDur;
    }

    unsigned long now = millis();
    for (uint8_t i = 0; i < 4; i++) {
        if (isMotorSelected(i + 1)) {
            float tA = targetAngle;
            if (tA < ROBOT_JOINTS[i].minAngle) tA = ROBOT_JOINTS[i].minAngle;
            if (tA > ROBOT_JOINTS[i].maxAngle) tA = ROBOT_JOINTS[i].maxAngle;

            float startA = joints[i].active ? joints[i].currentFilteredAngle : (float)motorAngles[i];
            joints[i].active = true;
            joints[i].startAngle = startA;
            joints[i].targetAngle = tA;
            joints[i].currentFilteredAngle = startA;
            joints[i].startTime = now;
            joints[i].durationMs = durationMs;
            joints[i].motionId = motionId;
        }
    }
}

void motion_pause() {
    if (!motionPaused) {
        motionPaused = true;
        pauseStartTime = millis();
        Serial.println("[MOTION] Paused.");
        cmdParser_broadcast("ACK:MOTION_PAUSED\n");
    }
}

void motion_resume() {
    if (motionPaused) {
        unsigned long pauseDuration = millis() - pauseStartTime;
        for (uint8_t i = 0; i < 4; i++) {
            if (joints[i].active) {
                joints[i].startTime += pauseDuration;
            }
        }
        motionPaused = false;
        Serial.println("[MOTION] Resumed.");
        cmdParser_broadcast("ACK:MOTION_RESUMED\n");
    }
}

void motion_stop() {
    motionPaused = false;
    for (uint8_t i = 0; i < 4; i++) {
        if (joints[i].active) {
            joints[i].active = false;
            joints[i].targetAngle = joints[i].currentFilteredAngle;
            motorAngles[i] = (int)roundf(joints[i].currentFilteredAngle);
            servos[i].write(joints[i].currentFilteredAngle);
        }
    }
    Serial.println("[MOTION] Stopped immediately.");
    cmdParser_broadcast("ACK:MOTION_STOPPED\n");
}

bool motion_isPaused() {
    return motionPaused;
}

bool motion_isMoving() {
    for (uint8_t i = 0; i < 4; i++) {
        if (joints[i].active) return true;
    }
    return false;
}

void motion_loop() {
    if (motionPaused) return;

    unsigned long now = millis();
    if (now - lastTickTime < TICK_INTERVAL_MS) return;
    lastTickTime = now;

    bool anyActive = false;
    bool stateChanged = false;
    uint32_t completedMotionId = 0;

    for (uint8_t i = 0; i < 4; i++) {
        if (!joints[i].active) continue;

        anyActive = true;
        unsigned long elapsed = now - joints[i].startTime;

        if (elapsed >= joints[i].durationMs || joints[i].durationMs == 0) {
            // Khớp này đã hoàn thành
            joints[i].active = false;
            joints[i].currentFilteredAngle = joints[i].targetAngle;
            motorAngles[i] = (int)roundf(joints[i].targetAngle);
            servos[i].write(joints[i].targetAngle);
            stateChanged = true;
            if (joints[i].motionId > 0) {
                completedMotionId = joints[i].motionId;
                joints[i].motionId = 0;
            }
        } else {
            // Tầng 1: Đa thức Bậc 5 (Quintic Polynomial s(t) = 6t^5 - 15t^4 + 10t^3)
            float tau = (float)elapsed / (float)joints[i].durationMs;
            if (tau < 0.0f) tau = 0.0f;
            if (tau > 1.0f) tau = 1.0f;

            float tau2 = tau * tau;
            float tau3 = tau2 * tau;
            float s = tau3 * (6.0f * tau2 - 15.0f * tau + 10.0f);

            float rawAngle = joints[i].startAngle + s * (joints[i].targetAngle - joints[i].startAngle);

            // Tầng 2: Bộ lọc làm mềm động học EMA (α = 0.85)
            joints[i].currentFilteredAngle = 0.85f * rawAngle + 0.15f * joints[i].currentFilteredAngle;
            motorAngles[i] = (int)roundf(joints[i].currentFilteredAngle);

            // Tầng 3: Xuất trực tiếp số thực ra LEDC Hardware 14-Bit
            servos[i].write(joints[i].currentFilteredAngle);
        }
    }

    // Khi có Motion ID hoàn thành và không còn khớp nào trong lệnh đó đang chạy -> Báo DONE:<id>
    if (completedMotionId > 0 && !motion_isMoving()) {
        char doneMsg[32];
        snprintf(doneMsg, sizeof(doneMsg), "DONE:%lu\n", completedMotionId);
        cmdParser_broadcast(doneMsg);
        Serial.printf("[HANDSHAKE] Emitted: %s", doneMsg);
    }

    if (stateChanged && !anyActive) {
        if (currentPage <= 5) {
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
        }
    }
}
