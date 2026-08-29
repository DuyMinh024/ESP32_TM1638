#ifndef CMD_PARSER_H
#define CMD_PARSER_H

#include <Arduino.h>
#include <WiFi.h>
#include "pages/page_common.h"

// Khởi tạo bộ lắng nghe lệnh Serial và TCP Server
void cmdParser_init();

// Vòng lặp phân tích lệnh nhận được từ Serial / Wi-Fi Socket
void cmdParser_loop();

// Gửi bản tin Telemetry trạng thái đến PC (Serial và Wi-Fi Client nếu có)
void cmdParser_sendTelemetry();

// Phát sóng thông điệp (ACK/DONE/LOG) tới cả Serial và TCP Client
void cmdParser_broadcast(const char* msg);

#endif // CMD_PARSER_H
