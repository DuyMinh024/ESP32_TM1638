#ifndef PINOUT_H
#define PINOUT_H

#include <Arduino.h>

/**
 * ============================================================================
 *                    BẢNG ĐỊNH NGHĨA CHÂN KẾT NỐI (PINOUT)
 *                   Vi điều khiển: ESP32-S3 DevKitC-1 N16R8
 * ============================================================================
 * LƯU Ý QUAN TRỌNG:
 * - Vùng cấm: GPIO 26 -> GPIO 37 (Dùng cho Octal Flash & PSRAM N16R8).
 * - Bất kỳ thay đổi nào tại file này phải được cập nhật đồng bộ vào pinout.md.
 * ============================================================================
 */

// ==========================================
// 1. MODULE HIỂN THỊ VÀ PHÍM BẤM TM1638 (LED & KEY)
// ==========================================
#define TM_STB_PIN        4   // Strobe (Chip Select) - Xuất tín hiệu chọn chip
#define TM_CLK_PIN        5   // Clock - Xung nhịp đồng bộ
#define TM_DIO_PIN        6   // Data I/O - Dữ liệu 2 chiều (Đọc phím / Ghi LED)

// ==========================================
// 2. ĐỘNG CƠ SERVO TẢI NẶNG RDS51150 (QUA IC ĐỆM 74HC245)
// ==========================================
#define SERVO1_PIN        7   // PWM Output -> 74HC245 (A1 -> B1) -> RDS51150 Motor 1
#define SERVO2_PIN        15  // PWM Output -> 74HC245 (A2 -> B2) -> RDS51150 Motor 2
#define SERVO3_PIN        16  // PWM Output -> 74HC245 (A3 -> B3) -> RDS51150 Motor 3
#define SERVO4_PIN        17  // PWM Output -> 74HC245 (A4 -> B4) -> RDS51150 Motor 4

// ==========================================
// 3. CÁC CHÂN DỰ PHÒNG MỞ RỘNG (GỢI Ý AN TOÀN)
// ==========================================
#define AUX_GPIO_1        1   // Chân ADC / GPIO tự do 1
#define AUX_GPIO_2        2   // Chân ADC / GPIO tự do 2
#define AUX_GPIO_11       11  // Chân GPIO tự do 11
#define AUX_GPIO_12       12  // Chân GPIO tự do 12

#endif // PINOUT_H
