#include "cmd_parser.h"
#include "pages/page7.h"
#include "pages/page8.h"
#include "page_manager.h"
#include "motion_controller.h"
#include <string.h>
#include <ctype.h>

static WiFiServer tcpServer(8080);
static WiFiClient tcpClient;
static bool tcpServerStarted = false;

// REV8-01: Bộ đệm ký tự tĩnh không phân mảnh Heap
static char serialBuffer[129];
static uint8_t serialLen = 0;

static char tcpBuffer[129];
static uint8_t tcpLen = 0;

static int lastBroadcastAngles[4] = {-1, -1, -1, -1};
static uint8_t lastBroadcastMask = 0;
static SystemMode lastBroadcastMode = MODE_MAN;
static unsigned long lastHeartbeatTime = 0;

// REV8-03: Rate Limiting cho Telemetry broadcast (tối đa 10 bản tin/giây)
static unsigned long lastTeleChangeTime = 0;
static const unsigned long TELE_MIN_INTERVAL_MS = 100;

void cmdParser_init() {
    serialBuffer[0] = '\0';
    serialLen = 0;
    tcpBuffer[0] = '\0';
    tcpLen = 0;
    tcpServerStarted = false;
    lastHeartbeatTime = millis();
    lastTeleChangeTime = millis();
}

void cmdParser_sendTelemetry() {
    char teleBuf[64];
    snprintf(teleBuf, sizeof(teleBuf), "TELE:%d,%d,%d,%d,%d,%s\n",
             motorAngles[0], motorAngles[1], motorAngles[2], motorAngles[3],
             selectedMotorMask,
             (currentMode == MODE_AUTO ? "AUTO" : "MAN"));

    Serial.print(teleBuf);

    if (tcpClient && tcpClient.connected()) {
        tcpClient.print(teleBuf);
    }

    for (uint8_t i = 0; i < 4; i++) {
        lastBroadcastAngles[i] = motorAngles[i];
    }
    lastBroadcastMask = selectedMotorMask;
    lastBroadcastMode = currentMode;
    lastHeartbeatTime = millis();
}

// REV8-01: Gửi phản hồi ACK/ERR bằng bộ đệm tĩnh, zero heap allocation
static void sendAck(const char* msg, bool fromWifi) {
    char ackBuf[64];
    snprintf(ackBuf, sizeof(ackBuf), "%s\n", msg);
    Serial.print(ackBuf);
    if (fromWifi && tcpClient && tcpClient.connected()) {
        tcpClient.print(ackBuf);
    }
}

void cmdParser_broadcast(const char* msg) {
    if (!msg) return;
    Serial.print(msg);
    if (tcpClient && tcpClient.connected()) {
        tcpClient.print(msg);
    }
}

// REV8-01 + SW-09: Parse lệnh an toàn bằng C-string, strtol strict validation
static void executeCommand(const char* rawCmd, bool fromWifi) {
    if (rawCmd == nullptr || rawCmd[0] == '\0') return;

    // Loại bỏ khoảng trắng đầu/cuối
    while (*rawCmd == ' ' || *rawCmd == '\t') rawCmd++;
    if (*rawCmd == '\0') return;

    // SW-01: Nếu E-Stop đang Latched, chỉ cho phép RESET_ESTOP, GET hoặc lặp lại ESTOP
    if (isEStopLatched) {
        if (strcasecmp(rawCmd, "RESET_ESTOP") == 0) {
            resetEStop();
            sendAck("ACK:RESET_ESTOP:OK", fromWifi);
            cmdParser_sendTelemetry();
            return;
        } else if (strcasecmp(rawCmd, "GET") == 0) {
            cmdParser_sendTelemetry();
            return;
        } else if (strcasecmp(rawCmd, "ESTOP") == 0) {
            sendAck("ACK:ESTOP:LATCHED", fromWifi);
            return;
        } else {
            sendAck("ERR:ESTOP_LATCHED", fromWifi);
            return;
        }
    }

    // SW-01: Lệnh Dừng Khẩn Cấp (E-Stop Latching)
    if (strcasecmp(rawCmd, "ESTOP") == 0) {
        triggerEStop();
        sendAck("ACK:ESTOP:LATCHED", fromWifi);
        cmdParser_sendTelemetry();
        return;
    }

    // SW-01: Lệnh Reset E-Stop khi đang bình thường
    if (strcasecmp(rawCmd, "RESET_ESTOP") == 0) {
        resetEStop();
        sendAck("ACK:RESET_ESTOP:OK", fromWifi);
        cmdParser_sendTelemetry();
        return;
    }

    // SW-05: Khóa các lệnh can thiệp góc thủ công khi đang ở chế độ AUTO (AUTO Interlock)
    if (currentMode == MODE_AUTO) {
        if (strncmp(rawCmd, "SET:", 4) == 0 ||
            strncmp(rawCmd, "ALL:", 4) == 0 ||
            strncmp(rawCmd, "SEL:", 4) == 0 ||
            strncmp(rawCmd, "STEP:", 5) == 0 ||
            strncmp(rawCmd, "SETGROUP:", 9) == 0 ||
            strncmp(rawCmd, "MOVE:", 5) == 0 ||
            strncmp(rawCmd, "MOVEMULTI:", 10) == 0) {
            sendAck("ERR:AUTO_LOCKED", fromWifi);
            return;
        }
    }

    if (strncmp(rawCmd, "SET:", 4) == 0) {
        // Cú pháp: SET:<motor>:<angle> với kiểm tra kiểu số strict (SW-09, SW-10)
        const char* p1 = rawCmd + 4;
        char* endM;
        long motorIdx = strtol(p1, &endM, 10);
        if (p1 == endM || *endM != ':') {
            sendAck("ERR:INVALID_SET_PARAMS", fromWifi);
            return;
        }
        char* endA;
        long angle = strtol(endM + 1, &endA, 10);
        if (endM + 1 == endA || (*endA != '\0' && *endA != '\r' && *endA != '\n' && *endA != ' ')) {
            sendAck("ERR:INVALID_NUMBER", fromWifi);
            return;
        }

        if (motorIdx < 1 || motorIdx > 4) {
            sendAck("ERR:INVALID_MOTOR", fromWifi);
            return;
        }
        if (angle < MIN_SERVO_ANGLE || angle > MAX_SERVO_ANGLE) {
            sendAck("ERR:ANGLE_RANGE", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }
        setMotorAngle((uint8_t)motorIdx, (int)angle);

        if (!page8_isMenuMode()) {
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
            setMotorLED(0);
        }

        char ackText[32];
        snprintf(ackText, sizeof(ackText), "ACK:SET:%ld:%ld", motorIdx, angle);
        sendAck(ackText, fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "ALL:", 4) == 0) {
        // Cú pháp: ALL:<a1>,<a2>,<a3>,<a4> với kiểm tra strict
        const char* p = rawCmd + 4;
        char* c1;
        long a1 = strtol(p, &c1, 10);
        if (p == c1 || *c1 != ',') { sendAck("ERR:INVALID_ALL_PARAMS", fromWifi); return; }
        
        char* c2;
        long a2 = strtol(c1 + 1, &c2, 10);
        if (c1 + 1 == c2 || *c2 != ',') { sendAck("ERR:INVALID_ALL_PARAMS", fromWifi); return; }

        char* c3;
        long a3 = strtol(c2 + 1, &c3, 10);
        if (c2 + 1 == c3 || *c3 != ',') { sendAck("ERR:INVALID_ALL_PARAMS", fromWifi); return; }

        char* c4;
        long a4 = strtol(c3 + 1, &c4, 10);
        if (c3 + 1 == c4 || (*c4 != '\0' && *c4 != '\r' && *c4 != '\n' && *c4 != ' ')) { 
            sendAck("ERR:INVALID_ALL_PARAMS", fromWifi); return; 
        }

        if (a1 < MIN_SERVO_ANGLE || a1 > MAX_SERVO_ANGLE || 
            a2 < MIN_SERVO_ANGLE || a2 > MAX_SERVO_ANGLE || 
            a3 < MIN_SERVO_ANGLE || a3 > MAX_SERVO_ANGLE || 
            a4 < MIN_SERVO_ANGLE || a4 > MAX_SERVO_ANGLE) {
            sendAck("ERR:ANGLE_RANGE", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }

        setMotorAngle(1, (int)a1);
        setMotorAngle(2, (int)a2);
        setMotorAngle(3, (int)a3);
        setMotorAngle(4, (int)a4);

        if (!page8_isMenuMode()) {
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
            setMotorLED(0);
        }

        sendAck("ACK:ALL:OK", fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "SETGROUP:", 9) == 0) {
        // SW-19: Đặt góc tuyệt đối đồng thời cho toàn bộ motor trong nhóm được chọn
        const char* p = rawCmd + 9;
        char* endG;
        long val = strtol(p, &endG, 10);
        if (p == endG || (*endG != '\0' && *endG != '\r' && *endG != '\n' && *endG != ' ')) {
            sendAck("ERR:INVALID_NUMBER", fromWifi);
            return;
        }
        if (val < MIN_SERVO_ANGLE || val > MAX_SERVO_ANGLE) {
            sendAck("ERR:ANGLE_RANGE", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }

        for (uint8_t i = 0; i < 4; i++) {
            if (isMotorSelected(i + 1)) {
                setMotorAngle(i + 1, (int)val);
            }
        }

        if (!page8_isMenuMode()) {
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
            setMotorLED(0);
        }

        char ackText[32];
        sendAck("ACK:SETGROUP:OK", fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "SEL:", 4) == 0) {
        // Cú pháp: SEL:<m1>,<m2>,<m3>,<m4> (ví dụ: SEL:1,0,1,0)
        const char* p = rawCmd + 4;
        int m1 = atoi(p);
        const char* c1 = strchr(p, ',');
        if (c1 != nullptr) {
            int m2 = atoi(c1 + 1);
            const char* c2 = strchr(c1 + 1, ',');
            if (c2 != nullptr) {
                int m3 = atoi(c2 + 1);
                const char* c3 = strchr(c2 + 1, ',');
                if (c3 != nullptr) {
                    int m4 = atoi(c3 + 1);
                    uint8_t newMask = (m1 ? 1 : 0) | (m2 ? 2 : 0) | (m3 ? 4 : 0) | (m4 ? 8 : 0);
                    setSelectedMotorMask(newMask);

                    if (!page8_isMenuMode()) {
                        uint8_t mIdx = getFirstSelectedMotor();
                        char prefix[5];
                        snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
                        updateDisplay(prefix, motorAngles[mIdx - 1]);
                        setMotorLED(0);
                    }

                    sendAck("ACK:SEL:OK", fromWifi);
                    cmdParser_sendTelemetry();
                    return;
                }
            }
        }
        sendAck("ERR:INVALID_SEL_PARAMS", fromWifi);
    } else if (strncmp(rawCmd, "STEP:", 5) == 0) {
        // Lệnh bước góc tương đối STEP:<+5|-5>
        int delta = atoi(rawCmd + 5);
        if (delta == 0 && rawCmd[5] != '0') {
            sendAck("ERR:INVALID_NUMBER", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }

        for (uint8_t i = 0; i < 4; i++) {
            if (isMotorSelected(i + 1)) {
                setMotorAngle(i + 1, motorAngles[i] + delta);
            }
        }

        if (!page8_isMenuMode()) {
            uint8_t mIdx = getFirstSelectedMotor();
            char prefix[5];
            snprintf(prefix, sizeof(prefix), "M%d  ", mIdx);
            updateDisplay(prefix, motorAngles[mIdx - 1]);
            setMotorLED(0);
        }

        sendAck("ACK:STEP:OK", fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "MODE:", 5) == 0) {
        // SW-11: Kiểm tra chế độ nghiêm ngặt (Strict validation)
        if (page7_isStandby()) {
            sendAck("ERR:STANDBY", fromWifi);
            return;
        }

        const char* modeStr = rawCmd + 5;
        while (*modeStr == ' ') modeStr++;

        if (strcasecmp(modeStr, "AUTO") == 0) {
            currentMode = MODE_AUTO;
            resetAutoSweep();
            sendAck("ACK:MODE:AUTO", fromWifi);
            cmdParser_sendTelemetry();
        } else if (strcasecmp(modeStr, "MAN") == 0) {
            currentMode = MODE_MAN;
            sendAck("ACK:MODE:MAN", fromWifi);
            cmdParser_sendTelemetry();
        } else {
            sendAck("ERR:INVALID_MODE", fromWifi);
        }
    } else if (strcasecmp(rawCmd, "MOTION_PAUSE") == 0) {
        motion_pause();
        sendAck("ACK:MOTION_PAUSED", fromWifi);
    } else if (strcasecmp(rawCmd, "MOTION_RESUME") == 0) {
        motion_resume();
        sendAck("ACK:MOTION_RESUMED", fromWifi);
    } else if (strcasecmp(rawCmd, "MOTION_STOP") == 0) {
        motion_stop();
        sendAck("ACK:MOTION_STOPPED", fromWifi);
    } else if (strncmp(rawCmd, "MOVE:", 5) == 0) {
        // Cú pháp hỗ trợ 2 dạng:
        // Dạng 1: MOVE:<id>:<motor>:<angle>:<duration_ms>
        // Dạng 2: MOVE:<motor>:<angle>:<duration_ms>
        const char* p1 = rawCmd + 5;
        char* end1;
        long token1 = strtol(p1, &end1, 10);
        if (p1 == end1 || *end1 != ':') {
            sendAck("ERR:INVALID_MOVE_PARAMS", fromWifi);
            return;
        }

        uint32_t motionId = 0;
        long motorIdx = 0;
        long angle = 0;
        long dur = 0;

        char* end2;
        long token2 = strtol(end1 + 1, &end2, 10);
        if (end1 + 1 == end2 || *end2 != ':') {
            sendAck("ERR:INVALID_MOVE_PARAMS", fromWifi);
            return;
        }

        char* end3;
        long token3 = strtol(end2 + 1, &end3, 10);

        if (*end3 == ':') {
            // Có 4 token -> MOVE:<id>:<motor>:<angle>:<duration_ms>
            char* end4;
            long token4 = strtol(end3 + 1, &end4, 10);
            motionId = (uint32_t)token1;
            motorIdx = token2;
            angle = token3;
            dur = token4;
        } else {
            // Có 3 token -> MOVE:<motor>:<angle>:<duration_ms>
            motionId = 0;
            motorIdx = token1;
            angle = token2;
            dur = token3;
        }

        if (motorIdx < 1 || motorIdx > 4) {
            sendAck("ERR:INVALID_MOTOR", fromWifi);
            return;
        }
        if (dur < 0 || dur > 120000) {
            sendAck("ERR:DURATION_RANGE", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }

        motion_startMove((uint8_t)motorIdx, (float)angle, (unsigned long)dur, motionId);

        char ackText[48];
        if (motionId > 0) {
            snprintf(ackText, sizeof(ackText), "ACK:%lu:OK", (unsigned long)motionId);
        } else {
            snprintf(ackText, sizeof(ackText), "ACK:MOVE:%ld:%ld:%ld", motorIdx, angle, dur);
        }
        sendAck(ackText, fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "MOVEMULTI:", 10) == 0) {
        // Cú pháp hỗ trợ 2 dạng:
        // Dạng 1: MOVEMULTI:<id>:<a1>,<a2>,<a3>,<a4>:<duration_ms>
        // Dạng 2: MOVEMULTI:<a1>,<a2>,<a3>,<a4>:<duration_ms>
        const char* p = rawCmd + 10;
        uint32_t motionId = 0;

        const char* colonPos = strchr(p, ':');
        const char* commaPos = strchr(p, ',');

        if (colonPos != nullptr && commaPos != nullptr && colonPos < commaPos) {
            // Có ID ở đầu: MOVEMULTI:<id>:<a1>,<a2>,<a3>,<a4>:<dur>
            char* endId;
            motionId = (uint32_t)strtoul(p, &endId, 10);
            p = colonPos + 1;
        }

        char* c1;
        float a1 = (float)strtod(p, &c1);
        if (p == c1 || *c1 != ',') { sendAck("ERR:INVALID_MOVEMULTI_PARAMS", fromWifi); return; }
        
        char* c2;
        float a2 = (float)strtod(c1 + 1, &c2);
        if (c1 + 1 == c2 || *c2 != ',') { sendAck("ERR:INVALID_MOVEMULTI_PARAMS", fromWifi); return; }

        char* c3;
        float a3 = (float)strtod(c2 + 1, &c3);
        if (c2 + 1 == c3 || *c3 != ',') { sendAck("ERR:INVALID_MOVEMULTI_PARAMS", fromWifi); return; }

        char* c4;
        float a4 = (float)strtod(c3 + 1, &c4);
        if (c3 + 1 == c4 || *c4 != ':') { sendAck("ERR:INVALID_MOVEMULTI_PARAMS", fromWifi); return; }

        char* endD;
        long dur = strtol(c4 + 1, &endD, 10);
        if (c4 + 1 == endD || (*endD != '\0' && *endD != '\r' && *endD != '\n' && *endD != ' ')) {
            sendAck("ERR:INVALID_NUMBER", fromWifi);
            return;
        }

        if (dur < 0 || dur > 120000) {
            sendAck("ERR:DURATION_RANGE", fromWifi);
            return;
        }

        if (page7_isStandby()) {
            page7_wakeup();
        }

        motion_startMulti(a1, a2, a3, a4, (unsigned long)dur, motionId);

        char ackText[48];
        if (motionId > 0) {
            snprintf(ackText, sizeof(ackText), "ACK:%lu:OK", (unsigned long)motionId);
        } else {
            snprintf(ackText, sizeof(ackText), "ACK:MOVEMULTI:OK:%ld", dur);
        }
        sendAck(ackText, fromWifi);
        cmdParser_sendTelemetry();
    } else if (strncmp(rawCmd, "SETSPEED:", 9) == 0) {
        long spd = strtol(rawCmd + 9, nullptr, 10);
        if (spd < 5 || spd > 300) {
            sendAck("ERR:SPEED_RANGE", fromWifi);
            return;
        }
        motion_setSpeed((int)spd);
        char ackText[32];
        snprintf(ackText, sizeof(ackText), "ACK:SETSPEED:%ld", spd);
        sendAck(ackText, fromWifi);
    } else if (strcasecmp(rawCmd, "GETSPEED") == 0) {
        char ackText[32];
        snprintf(ackText, sizeof(ackText), "ACK:GETSPEED:%d", motion_getSpeed());
        sendAck(ackText, fromWifi);
    } else if (strcasecmp(rawCmd, "STOPMOVE") == 0) {
        motion_stop();
        sendAck("ACK:STOPMOVE:OK", fromWifi);
        cmdParser_sendTelemetry();
    } else if (strcasecmp(rawCmd, "GET") == 0) {
        cmdParser_sendTelemetry();
    } else {
        sendAck("ERR:UNKNOWN_COMMAND", fromWifi);
    }
}

static bool serialOverflow = false;
static bool tcpOverflow = false;

void cmdParser_loop() {
    // 1. Quản lý TCP Server cho Wi-Fi Socket
    if (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_STA || WiFi.getMode() == WIFI_AP_STA) {
        if (!tcpServerStarted) {
            tcpServer.begin();
            tcpServerStarted = true;
            Serial.println("[CMD] TCP Server port 8080 da khoi chay san sang ket noi Wi-Fi GUI.");
        }

        if (tcpServer.hasClient()) {
            if (tcpClient && tcpClient.connected()) {
                WiFiClient rejectClient = tcpServer.available();
                rejectClient.println("ERR:BUSY");
                rejectClient.stop();
                Serial.println("[CMD] Tu choi ket noi TCP moi: Da co Client dang ket noi.");
            } else {
                if (tcpClient) tcpClient.stop();
                tcpClient = tcpServer.available();
                Serial.println("[CMD] Client Wi-Fi Python GUI da ket noi TCP Socket!");
                cmdParser_sendTelemetry();
            }
        }
    } else {
        if (tcpServerStarted) {
            if (tcpClient) tcpClient.stop();
            tcpServer.end();
            tcpServerStarted = false;
        }
    }

    // 2. Đọc lệnh từ cổng USB Serial (SW-12: Có cờ overflow protection)
    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (serialOverflow) {
                sendAck("ERR:COMMAND_TOO_LONG", false);
                serialOverflow = false;
                serialLen = 0;
            } else if (serialLen > 0) {
                serialBuffer[serialLen] = '\0';
                executeCommand(serialBuffer, false);
                serialLen = 0;
            }
        } else {
            if (serialLen < sizeof(serialBuffer) - 1) {
                serialBuffer[serialLen++] = c;
            } else {
                serialOverflow = true;
            }
        }
    }

    // 3. Đọc lệnh từ Wi-Fi TCP Socket (SW-12: Có cờ overflow protection)
    if (tcpClient && tcpClient.connected()) {
        while (tcpClient.available() > 0) {
            char c = (char)tcpClient.read();
            if (c == '\n' || c == '\r') {
                if (tcpOverflow) {
                    sendAck("ERR:COMMAND_TOO_LONG", true);
                    tcpOverflow = false;
                    tcpLen = 0;
                } else if (tcpLen > 0) {
                    tcpBuffer[tcpLen] = '\0';
                    executeCommand(tcpBuffer, true);
                    tcpLen = 0;
                }
            } else {
                if (tcpLen < sizeof(tcpBuffer) - 1) {
                    tcpBuffer[tcpLen++] = c;
                } else {
                    tcpOverflow = true;
                }
            }
        }
    }

    // 4. REV8-03: Tự động phát hiện thay đổi góc với Rate Limiting (10 bản tin/s)
    bool stateChanged = false;
    for (uint8_t i = 0; i < 4; i++) {
        if (motorAngles[i] != lastBroadcastAngles[i]) {
            stateChanged = true;
            break;
        }
    }
    if (selectedMotorMask != lastBroadcastMask || currentMode != lastBroadcastMode) {
        stateChanged = true;
    }

    unsigned long now = millis();
    if (stateChanged && (now - lastTeleChangeTime >= TELE_MIN_INTERVAL_MS)) {
        cmdParser_sendTelemetry();
        lastTeleChangeTime = now;
    } else if (now - lastHeartbeatTime >= 2000) {
        cmdParser_sendTelemetry();
    }
}
