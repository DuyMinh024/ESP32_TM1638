# Review firmware ESP32_TM1638 — Duy Minh (25-08-2026)

- **Repo/nhánh:** `DuyMinh024/ESP32_TM1638` · `ESP32_TM1638_Minh` · commit `61eaa6b`
- **Phần cứng:** ESP32-S3 N16R8 + TM1638 LED&KEY + 4× servo SG90
- **Phương pháp:** đọc 100% mã nguồn (23 file, ~1.050 dòng C++) + đối chiếu 4 file tài liệu + build xác minh `pio run` + kiểm chứng hành vi thư viện (ArduinoOTA.cpp, TM1638plus.cpp, ESP32Servo.cpp)
- **Bản đầy đủ (artifact):** https://claude.ai/code/artifact/6749ba80-261f-4211-96e2-d3b417d5ca00

## Điểm số

| Tiêu chí | Điểm |
|---|---|
| 1. Tính năng & thư viện | 8.0/10 |
| 2. Cấu trúc & quy tắc code | 7.5/10 |
| 3. Bẫy lỗi & chống xung đột | 6.5/10 |
| 4. Tối ưu & tài nguyên | 8.0/10 |
| **Tổng thể** | **7.5/10** |

**Kết luận:** nền tảng tốt hơn mặt bằng chung rõ rệt (kiến trúc module sạch, non-blocking triệt để, tài liệu kỷ luật, build 0W/0E, RAM 15.1% / Flash 11.7%), nhưng có 1 lỗi CRITICAL + 2 HIGH cần sửa trước khi coi là hoàn thiện.

## 11 phát hiện (đã kiểm chứng)

| ID | Mức | Vị trí | Tóm tắt | Cách sửa |
|---|---|---|---|---|
| F1 | 🔴 CRITICAL | `ota_manager.cpp:52-123` | Hiệu ứng kết thúc OTA (nháy LED 900ms + tự restart) là **dead code**: ArduinoOTA mặc định `_rebootOnSuccess=true` nên tự `delay(100); ESP.restart()` ngay sau `onEnd` (xác minh ArduinoOTA.cpp:345-352). Đây chính là fix NR3-01/NR4-05 từng ghi "ĐÃ SỬA" nhưng chưa từng chạy | Thêm `ArduinoOTA.setRebootOnSuccess(false);` trước `ArduinoOTA.begin();` |
| F2 | 🟠 HIGH | `main.cpp:66-87` | Debounce chỉ khóa 150ms sau lần nhấn được chấp nhận → **dội tiếp điểm lúc nhả phím** (khi giữ >150ms) tạo lần nhấn ma, rơi đúng vào `pendingButton == buttonIndex` → CONFIRM tức thì, **vô hiệu hóa cơ chế 2 bước** (VD: S7 vào Standby ngay khi nhả phím) | Debounce theo trạng thái ổn định ≥20-30ms + quét chu kỳ 10-20ms |
| F3 | 🟠 HIGH | `main.cpp:64` · `page7.cpp` | Standby "tắt nguồn" nhưng **WiFi AP + OTA vẫn chạy** — nạp được firmware khi máy "đã tắt", màn hình tự sáng khi có OTA; WiFi tốn điện hơn nhiều dòng giữ servo đã cắt | `page7_execute()` gọi `otaManager_stop()` (hoặc chốt chính sách khác và ghi spec) |
| F4 | 🟡 MEDIUM | `main.cpp:72-84` | Giữ phím này nhấn thêm/nhả bớt phím kia → kích hoạt sai phím (so sánh cả mask, lấy bit thấp nhất) | Bắt cạnh theo bit: `newlyPressed = buttons & ~lastButtonState` |
| F5 | 🟡 MEDIUM | `ota_manager.cpp:79-89` | Sau lỗi OTA màn hình kẹt "OTA ERR", không tự phục hồi | Feedback 1-2s rồi khôi phục màn hình chính, giữ service để thử lại |
| F6 | 🟡 MEDIUM | `page_manager.cpp:60-63` | `"M%d   90"` 7 ký tự — `displayText()` không xóa ô thừa → có thể hiển thị "M1   900" (repro: confirm S3 → nhấn S4 → timeout 5s pha sáng) | Bỏ nhánh `currentPage == 3`, dùng chung `updateDisplay()` |
| F7 | 🟡 MEDIUM | `page8.cpp:111` · `main.cpp:15-18` | MODE_AUTO nửa vời: chỉ khóa menu 8-2, S1-S5 + keypad vẫn tự do, không có logic auto; biến chết `currentSpeed`, `customPulseUs`; `page7_stop()` no-op được 4 nơi gọi | Gỡ tạm AUTO + biến chết, hoặc khóa nhất quán |
| F8 | 🟢 LOW | `page8.cpp:11-39` | Tên `PULSE_KEYPAD`/`pulseBuffer`/"INPUT-P" lệch chức năng thật (nhập góc 0-180°); workflow.md còn ghi constrain 500-2400 không tồn tại trong code | Đổi tên ANGLE_*, cập nhật tài liệu |
| F9 | 🟢 LOW | `page8.cpp:193-269` · page1-5 | Trùng lặp: 2 bank keypad ~40 dòng ×2 (chỉ khác offset '0'/'5'), khối hiển thị motor lặp 6 lần, guard `selectedMotor` lặp 7 lần; 4 cast `(char*)` thừa (displayText đã nhận `const char*`) | Helper `showMotorStatus()`, gộp keypad 2 bank |
| F10 | 🟢 LOW | `main.cpp:69` · `ota_manager.cpp:62` | `readButtons()` bit-bang gọi mỗi vòng loop (hàng nghìn lần/s); `onProgress` ghi display mỗi packet kể cả % không đổi | Quét 10-20ms; chỉ update khi percent đổi |
| F11 | ℹ️ INFO | `platformio.ini` · docs | `espota` làm upload mặc định (nạp USB phải sửa file → tách env usb/ota); secrets hardcode (đã nhận CR-13); docs ghi "Octal Flash" chưa đúng (N16R8 = Quad flash + Octal PSRAM; nếu bật PSRAM cần `memory_type = qio_opi`); chưa check kết quả `WiFi.softAP()`/`attach()` | Xem chi tiết artifact |

## Điểm mạnh cần ghi nhận

- Kiến trúc module page1-8 + page_manager + ota_manager rõ ràng; include guard đủ; pinout tập trung đúng rule tự đặt.
- Non-blocking triệt để bằng `millis()` (viết đúng dạng chống tràn `now - start >= X`); không `String` runtime; 100% `snprintf` + `sizeof`.
- Nhiều lớp phòng vệ chủ đích: HMI 2 bước, timeout 5s/30s, guard feedback, interlock LOCK-AUT, khóa phím khi OTA/Standby, servo về 90° trước OTA, `constrain(0,180)`.
- Chọn lib đúng và đủ (TM1638plus 2.2.0 với `high_freq=true` đúng khuyến cáo 240MHz; ESP32Servo LEDC; ArduinoOTA built-in).
- Kỷ luật tài liệu hiếm thấy: audit log từng thay đổi + 5 vòng tự review.

## Thứ tự xử lý khuyến nghị

1. **Ngay:** F1 (1 dòng), F2 (gộp với chu kỳ quét của F10)
2. **Trong tuần:** F3, F4, F5, F6
3. **Đợt refactor:** F7, F8, F9, F11
4. **Nâng cấp đề xuất:** lưu góc motor vào NVS (khôi phục sau reboot); kiểm tra kết quả `softAP()`/`attach()`

## Ghi chú quy trình

Kỷ luật tài liệu là điểm cộng lớn đáng nhân rộng. Bài học: các kết luận "TUYỆT ĐỐI / 100% sạch lỗi" trong workflow.md vênh với thực tế ở đúng mục đã tự đánh giá (F1 nằm trong fix "ĐÃ SỬA", F2 nằm trong trụ cột "Khử rung TUYỆT ĐỐI"). Nguyên nhân: review chỉ đọc code ứng dụng, chưa kiểm chứng tầng thư viện. Khi dùng AI hỗ trợ review cần yêu cầu xác minh xuống mã nguồn thư viện và tránh khẳng định tuyệt đối khi chưa test phần cứng.
