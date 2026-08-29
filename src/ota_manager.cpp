#include "ota_manager.h"

static bool otaServiceActive = false;
static bool otaUploading = false;

static bool otaEndBlinkActive = false;
static unsigned long otaEndBlinkStart = 0;

static bool otaErrorActive = false;
static unsigned long otaErrorStart = 0;
static uint8_t lastProgressPercent = 255;

void otaManager_init() {
    otaServiceActive = false;
    otaUploading = false;
    otaEndBlinkActive = false;
    otaErrorActive = false;
    otaErrorStart = 0;
    lastProgressPercent = 255;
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

    // F11: Phát Wi-Fi SoftAP và kiểm tra kết quả khởi tạo
    WiFi.mode(WIFI_AP);
    bool apSuccess = WiFi.softAP("ESP32S3_TM1638_OTA", "12345678");
    if (!apSuccess) {
        Serial.println("[OTA] LOI: Khoi tao Wi-Fi SoftAP that bai!");
        return;
    }

    IPAddress apIP = WiFi.softAPIP();
    Serial.print("[OTA] SoftAP IP Address: ");
    Serial.println(apIP);

    // Cấu hình ArduinoOTA
    ArduinoOTA.setHostname("esp32s3-tm1638");
    ArduinoOTA.setPassword("admin123");

    // F1: Tắt tự động reboot mặc định để hiệu ứng nhấp nháy 8 LED 900ms chạy được
    ArduinoOTA.setRebootOnSuccess(false);

    ArduinoOTA.onStart([]() {
        otaUploading = true;
        lastProgressPercent = 255;
        const char* type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
        Serial.printf("[OTA] Bat dau nap firmware: %s\n", type);

        // SW-04: Đảm bảo an toàn phần cứng khi nạp OTA: Ngắt xung Servo (detach) chống quay ngoài ý muốn
        for (uint8_t i = 0; i < 4; i++) {
            servos[i].detach();
        }
        tm.displayText("OTA-STRT");
    });

    ArduinoOTA.onEnd([]() {
        otaUploading = false;
        Serial.println("\n[OTA] Nap Firmware thanh cong!");
        tm.displayText("OTA   OK");

        // F1 / NR3-01: Kích hoạt nhấp nháy 8 LED non-blocking 900ms trước khi restart
        otaEndBlinkActive = true;
        otaEndBlinkStart = millis();
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        otaUploading = true;
        uint8_t percent = (progress * 100) / total;

        // F10: Chỉ cập nhật màn hình khi % thay đổi (tránh nghẽn I/O khi nhận hàng trăm packet/s)
        if (percent != lastProgressPercent) {
            lastProgressPercent = percent;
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

        // F5: Hiển thị lỗi và kích hoạt timer tự khôi phục sau 2 giây
        tm.displayText("OTA ERR ");
        otaErrorActive = true;
        otaErrorStart = millis();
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
    otaErrorActive = false;
    Serial.println("[OTA] Da tat dich vu OTA va ngat Wi-Fi.");
}

void otaManager_loop() {
    // 1. F1: Hiệu ứng nhấp nháy LED khi nạp xong thành công trước khi restart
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

    // 2. F5: Tự động khôi phục hiển thị sau khi gặp lỗi OTA (sau 2 giây)
    if (otaErrorActive) {
        if (millis() - otaErrorStart >= 2000) {
            otaErrorActive = false;
            if (otaServiceActive) {
                tm.displayText("OTA-REDY");
            } else {
                tm.displayText("OTA-OFF ");
            }
        }
    }

    // 3. Xử lý gói tin OTA
    if (otaServiceActive) {
        ArduinoOTA.handle();
    }
}

