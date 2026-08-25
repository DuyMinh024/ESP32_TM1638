#ifndef OTA_MANAGER_H
#define OTA_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "pages/page_common.h"

// Khởi tạo các biến và cấu hình ban đầu cho OTA
void otaManager_init();

// Bật dịch vụ Wi-Fi SoftAP và ArduinoOTA Server
void otaManager_start();

// Tắt dịch vụ OTA và ngắt Wi-Fi
void otaManager_stop();

// Vòng lặp lắng nghe dữ liệu nạp firmware qua OTA (Non-blocking)
void otaManager_loop();

// Kiểm tra dịch vụ OTA có đang hoạt động hay không
bool otaManager_isServiceActive();

// Kiểm tra xem ESP32 có đang trong quá trình nạp firmware hay không
bool otaManager_isUploading();

#endif // OTA_MANAGER_H
