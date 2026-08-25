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
// 2. ĐỘNG CƠ SERVO SG90
// ==========================================
#define SERVO_PIN         7   // PWM Output - Tín hiệu điều khiển góc quay Servo

// ==========================================
// 3. CÁC CHÂN DỰ PHÒNG MỞ RỘNG (GỢI Ý AN TOÀN)
// ==========================================
#define AUX_GPIO_1        1   // Chân ADC / GPIO tự do 1
#define AUX_GPIO_2        2   // Chân ADC / GPIO tự do 2
#define AUX_GPIO_8        8   // Chân GPIO tự do 8
#define AUX_GPIO_9        9   // Chân GPIO tự do 9
#define AUX_GPIO_10       10  // Chân GPIO tự do 10

#endif // PINOUT_H
