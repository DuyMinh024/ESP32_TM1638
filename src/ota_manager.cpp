#include "ota_manager.h"

static bool otaServiceActive = false;
static bool otaUploading = false;

static bool otaEndBlinkActive = false;
static unsigned long otaEndBlinkStart = 0;

void otaManager_init() {
    otaServiceActive = false;
    otaUploading = false;
    otaEndBlinkActive = false;
}

bool otaManager_isServiceActive() {
    return otaServiceActive;
}

bool otaManager_isUploading() {
    return otaUploading;
}

void otaManager_start() {
    if (otaServiceActive) return;

    Serial.println("[OTA] Dang khoi tao Wi-Fi SoftAP...");

    // Phát Wi-Fi SoftAP để nạp code không dây tiện lợi
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32S3_TM1638_OTA", "12345678");

    IPAddress apIP = WiFi.softAPIP();
    Serial.print("[OTA] SoftAP IP Address: ");
    Serial.println(apIP);

    // Cấu hình ArduinoOTA
    ArduinoOTA.setHostname("esp32s3-tm1638");
    ArduinoOTA.setPassword("admin123");

    ArduinoOTA.onStart([]() {
        otaUploading = true;
        const char* type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
        Serial.printf("[OTA] Bat dau nap firmware: %s\n", type);

        // Đảm bảo an toàn phần cứng: Đưa cả 4 Servo về góc cân bằng 90 độ
        for (uint8_t i = 1; i <= 4; i++) {
            setMotorAngle(i, 90);
        }
        tm.displayText("OTA-STRT");
    });

    ArduinoOTA.onEnd([]() {
        otaUploading = false;
        Serial.println("\n[OTA] Nap Firmware thanh cong!");
        tm.displayText("OTA   OK");

        // NR3-01: Kích hoạt nhấp nháy 8 LED non-blocking 900ms trước khi restart
        otaEndBlinkActive = true;
        otaEndBlinkStart = millis();
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        otaUploading = true;
        uint8_t percent = (progress * 100) / total;
        Serial.printf("[OTA] Tien trinh nap: %u%%\r", percent);

        // Hiển thị % trên LED 7 đoạn: OTA 045%
        char buf[9];
        snprintf(buf, sizeof(buf), "OTA %3u%%", percent);
        tm.displayText(buf);

        // Hiển thị Bar Graph trên 8 LED đơn
        uint8_t activeLeds = (percent * 8) / 100;
        for (uint8_t k = 0; k < 8; k++) {
            tm.setLED(k, k < activeLeds ? 1 : 0);
        }
    });

    ArduinoOTA.onError([](ota_error_t error) {
        otaUploading = false;
        Serial.printf("[OTA] Lỗi (%u): ", error);
        if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
        else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
        else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
        else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
        else if (error == OTA_END_ERROR) Serial.println("End Failed");

        tm.displayText("OTA ERR ");
    });

    ArduinoOTA.begin();
    otaServiceActive = true;
    Serial.println("[OTA] Dich vu ArduinoOTA da khoi tao thanh cong!");
}

void otaManager_stop() {
    if (!otaServiceActive) return;

    ArduinoOTA.end();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);

    otaServiceActive = false;
    otaUploading = false;
    otaEndBlinkActive = false;
    Serial.println("[OTA] Da tat dich vu OTA va ngat Wi-Fi.");
}

void otaManager_loop() {
    // NR4-05: Đặt kiểm tra nhấp nháy LED khi nạp xong lên đầu
    if (otaEndBlinkActive) {
        unsigned long elapsed = millis() - otaEndBlinkStart;
        if (elapsed < 900) {
            bool on = ((elapsed % 300) < 150);
            for (uint8_t k = 0; k < 8; k++) tm.setLED(k, on ? 1 : 0);
        } else {
            otaEndBlinkActive = false;
            for (uint8_t k = 0; k < 8; k++) tm.setLED(k, 0);
            Serial.println("[OTA] Tu dong khoi dong lai ESP32-S3...");
            ESP.restart();
        }
        return;
    }

    if (otaServiceActive) {
        ArduinoOTA.handle();
    }
}

