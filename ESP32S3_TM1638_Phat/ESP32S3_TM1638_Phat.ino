/**
 * ============================================================================
 * DỰ ÁN: ESP32-S3 ĐIỀU KHIỂN TM1638 & ĐỒNG BỘ HIỂN THỊ VỚI LCD 20x4 I2C
 * File: ESP32S3_TM1638_Phat.ino
 * ============================================================================
 * SƠ ĐỒ KẾT NỐI:
 * 1. MODULE TM1638:
 *    - STB_PIN -> GPIO 6
 *    - CLK_PIN -> GPIO 7
 *    - DIO_PIN -> GPIO 5
 *    - VCC     -> 5V (hoặc 3.3V)
 *    - GND     -> GND
 *
 * 2. MÀN HÌNH LCD 20x4 (I2C):
 *    - SDA_PIN -> GPIO 1
 *    - SCL_PIN -> GPIO 2
 *    - VCC     -> 5V
 *    - GND     -> GND
 *
 * TÍNH NĂNG ĐỒNG BỘ:
 *   1. Nhấn SW1: LED đơn dịch phải + LED 7 đoạn đếm (1, 2, 3...) + LCD hiển thị số đếm.
 *   2. Nhấn SW2: LED đơn dịch phải + LED 7 đoạn hiện "HELOCC"   + LCD hiển thị "HELOCC".
 *   3. Nhấn SW3: LED 7 đoạn đếm số chẵn (0, 2, 4, 6...) + LED đơn chớp tắt chu kỳ 2s (1s ON / 1s OFF) + LCD hiển thị số chẵn.
 *   4. Nhấn SW4: Reset (RST) - Xóa màn hình TM1638 & LCD, tắt toàn bộ LED, reset biến đếm.
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// CẤU HÌNH CHÂN GIAO TIẾP
// ==========================================
// Chân TM1638
#define STB_PIN 6   // GPIO 6
#define CLK_PIN 7   // GPIO 7
#define DIO_PIN 5   // GPIO 5

// Chân I2C LCD 20x4
#define I2C_SDA_PIN 1 // GPIO 1
#define I2C_SCL_PIN 2 // GPIO 2

#define DELAY_US 5

// Khởi tạo LCD 20x4 với địa chỉ I2C 0x27 (hoặc đổi 0x3F nếu dùng chip khác)
LiquidCrystal_I2C lcd(0x27, 20, 4);

// Bảng mã LED 7 đoạn (Common Cathode) cho các số từ 0 đến 9
const uint8_t digitFont[10] = {
  0x3F, // 0
  0x06, // 1
  0x5B, // 2
  0x4F, // 3
  0x66, // 4
  0x6D, // 5
  0x7D, // 6
  0x07, // 7
  0x7F, // 8
  0x6F  // 9
};

// Bảng mã hiển thị chữ "HELOCC" trên 8 LED 7 đoạn
const uint8_t textHelocc[8] = {
  0x76, // H
  0x79, // E
  0x38, // L
  0x3F, // O
  0x39, // C
  0x39, // C
  0x00, // (trống)
  0x00  // (trống)
};

// Định nghĩa các chế độ hoạt động
enum Mode {
  MODE_IDLE = 0,        // Trạng thái chờ / Đã reset
  MODE_SW1_COUNT,       // SW1: Dịch LED + Đếm số 1, 2, 3...
  MODE_SW2_HELOCC,      // SW2: Dịch LED + Hiển thị HELOCC
  MODE_SW3_EVEN_COUNT   // SW3: Đếm chẵn 0, 2, 4, 6... + LED chớp tắt chu kỳ 2s
};

Mode currentMode = MODE_IDLE;
uint32_t counter = 0;
uint8_t ledShiftPos = 0;
bool ledBlinkState = false;

unsigned long lastLedShiftTime = 0;
unsigned long lastLedBlinkTime = 0;
unsigned long lastCountTime = 0;

/**
 * Gửi 1 byte ra TM1638 (LSB First)
 */
void tm1638_sendByte(uint8_t data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_PIN, LOW);
    delayMicroseconds(DELAY_US);

    digitalWrite(DIO_PIN, (data & 0x01) ? HIGH : LOW);
    delayMicroseconds(DELAY_US);

    digitalWrite(CLK_PIN, HIGH);
    delayMicroseconds(DELAY_US);

    data >>= 1;
  }
}

/**
 * Gửi lệnh điều khiển đơn tới TM1638
 */
void tm1638_sendCommand(uint8_t cmd) {
  digitalWrite(STB_PIN, LOW);
  delayMicroseconds(DELAY_US);
  tm1638_sendByte(cmd);
  digitalWrite(STB_PIN, HIGH);
  delayMicroseconds(DELAY_US);
}

/**
 * Đọc trạng thái 8 nút bấm trên TM1638
 */
uint8_t tm1638_readButtons() {
  uint8_t buttons = 0;

  digitalWrite(STB_PIN, LOW);
  delayMicroseconds(DELAY_US);
  tm1638_sendByte(0x42); // Lệnh đọc phím

  pinMode(DIO_PIN, INPUT);
  delayMicroseconds(DELAY_US);

  for (int i = 0; i < 4; i++) {
    uint8_t v = 0;
    for (int b = 0; b < 8; b++) {
      digitalWrite(CLK_PIN, LOW);
      delayMicroseconds(DELAY_US);
      digitalWrite(CLK_PIN, HIGH);
      delayMicroseconds(DELAY_US);
      if (digitalRead(DIO_PIN)) {
        v |= (1 << b);
      }
    }
    if (v & 0x01) buttons |= (1 << i);
    if (v & 0x10) buttons |= (1 << (i + 4));
  }

  pinMode(DIO_PIN, OUTPUT);
  digitalWrite(STB_PIN, HIGH);
  delayMicroseconds(DELAY_US);

  return buttons;
}

/**
 * Xuất dữ liệu ra 8 LED 7 đoạn và 8 LED đơn trên TM1638
 */
void tm1638_updateDisplay(const uint8_t segments[8], uint8_t ledsByte) {
  tm1638_sendCommand(0x40);

  digitalWrite(STB_PIN, LOW);
  delayMicroseconds(DELAY_US);
  tm1638_sendByte(0xC0);

  for (int i = 0; i < 8; i++) {
    tm1638_sendByte(segments[i]);
    tm1638_sendByte((ledsByte & (1 << i)) ? 0x01 : 0x00);
  }

  digitalWrite(STB_PIN, HIGH);
  delayMicroseconds(DELAY_US);

  tm1638_sendCommand(0x8F);
}

/**
 * Chuyển số nguyên thành mã LED 7 đoạn (căn phải)
 */
void getSegmentsForNumber(uint32_t num, uint8_t outSegs[8]) {
  for (int i = 0; i < 8; i++) {
    outSegs[i] = 0x00;
  }

  if (num == 0) {
    outSegs[7] = digitFont[0];
    return;
  }

  int pos = 7;
  while (num > 0 && pos >= 0) {
    outSegs[pos] = digitFont[num % 10];
    num /= 10;
    pos--;
  }
}

/**
 * Cập nhật giao diện màn hình LCD 20x4
 */
void lcd_refresh() {
  if (currentMode == MODE_IDLE) {
    lcd.setCursor(0, 0);
    lcd.print("=== HE THONG SAN SANG ===");
    lcd.setCursor(0, 1);
    lcd.print("Status : DA RESET/CHO ");
    lcd.setCursor(0, 2);
    lcd.print("LED 7D : [ TRONG ]    ");
    lcd.setCursor(0, 3);
    lcd.print("SW1-3:Chay | SW4:RST ");
  } 
  else if (currentMode == MODE_SW1_COUNT) {
    lcd.setCursor(0, 0);
    lcd.print("=== CHE DO: DEM SO ===");
    lcd.setCursor(0, 1);
    lcd.printf("So dem : %-11u", counter);
    lcd.setCursor(0, 2);
    lcd.printf("LED 7D : %-11u", counter);
    lcd.setCursor(0, 3);
    lcd.printf("LED Don: Vi tri %d   ", ledShiftPos + 1);
  } 
  else if (currentMode == MODE_SW2_HELOCC) {
    lcd.setCursor(0, 0);
    lcd.print("=== CHE DO: CHU ===   ");
    lcd.setCursor(0, 1);
    lcd.print("Text   : HELOCC       ");
    lcd.setCursor(0, 2);
    lcd.print("LED 7D : HELOCC       ");
    lcd.setCursor(0, 3);
    lcd.printf("LED Don: Vi tri %d   ", ledShiftPos + 1);
  }
  else if (currentMode == MODE_SW3_EVEN_COUNT) {
    lcd.setCursor(0, 0);
    lcd.print("=== CHE DO: DEM CHAN =");
    lcd.setCursor(0, 1);
    lcd.printf("So chan: %-11u", counter);
    lcd.setCursor(0, 2);
    lcd.printf("LED 7D : %-11u", counter);
    lcd.setCursor(0, 3);
    lcd.printf("LED Don: Chop tat 2s ");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n==================================================");
  Serial.println(" ESP32-S3 + TM1638 + LCD 20x4 I2C");
  Serial.println(" - I2C: SDA = GPIO 1 | SCL = GPIO 2");
  Serial.println(" - TM1638: STB = GPIO 6 | CLK = GPIO 7 | DIO = GPIO 5");
  Serial.println(" - SW1: Dem 1,2,3... + Dich LED");
  Serial.println(" - SW2: Hien thi HELOCC + Dich LED");
  Serial.println(" - SW3: Dem chan 0,2,4,6... + LED chop tat chu ky 2s");
  Serial.println(" - SW4: RESET he thong");
  Serial.println("==================================================");

  // Cấu hình chân TM1638
  pinMode(STB_PIN, OUTPUT);
  pinMode(CLK_PIN, OUTPUT);
  pinMode(DIO_PIN, OUTPUT);

  digitalWrite(STB_PIN, HIGH);
  digitalWrite(CLK_PIN, HIGH);
  digitalWrite(DIO_PIN, HIGH);

  // Khởi tạo I2C với SDA=1, SCL=2
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // Khởi tạo LCD 20x4
  lcd.init();
  lcd.backlight();
  lcd.clear();

  // Xóa màn hình TM1638
  uint8_t blankSegs[8] = {0};
  tm1638_updateDisplay(blankSegs, 0x00);

  // Hiển thị LCD ban đầu
  lcd_refresh();
}

void loop() {
  unsigned long now = millis();

  // 1. Quét trạng thái các nút bấm trên TM1638
  uint8_t btns = tm1638_readButtons();

  if (btns & 0x01) { // Nhấn SW1
    if (currentMode != MODE_SW1_COUNT) {
      Serial.println("[EVENT] -> SW1: Che do Dem so 1,2,3... + Dich LED");
      currentMode = MODE_SW1_COUNT;
      counter = 1;
      ledShiftPos = 0;
      lastCountTime = now;
      lastLedShiftTime = now;
      lcd.clear();
      lcd_refresh();
    }
  } else if (btns & 0x02) { // Nhấn SW2
    if (currentMode != MODE_SW2_HELOCC) {
      Serial.println("[EVENT] -> SW2: Che do HELOCC + Dich LED");
      currentMode = MODE_SW2_HELOCC;
      ledShiftPos = 0;
      lastLedShiftTime = now;
      lcd.clear();
      lcd_refresh();
    }
  } else if (btns & 0x04) { // Nhấn SW3: Đếm số chẵn 0, 2, 4, 6... + LED chớp tắt 2s
    if (currentMode != MODE_SW3_EVEN_COUNT) {
      Serial.println("[EVENT] -> SW3: Che do Dem chan 0,2,4,6... + LED chop tat 2s");
      currentMode = MODE_SW3_EVEN_COUNT;
      counter = 0;
      ledBlinkState = true;
      lastCountTime = now;
      lastLedBlinkTime = now;
      lcd.clear();
      lcd_refresh();
    }
  } else if (btns & 0x08) { // Nhấn SW4: Reset (RST)
    if (currentMode != MODE_IDLE) {
      Serial.println("[EVENT] -> SW4: RESET toan bo he thong");
      currentMode = MODE_IDLE;
      counter = 0;
      ledShiftPos = 0;
      ledBlinkState = false;
      uint8_t blankSegs[8] = {0};
      tm1638_updateDisplay(blankSegs, 0x00);
      lcd.clear();
      lcd_refresh();
    }
  }

  // 2. Thực thi chế độ hoạt động
  if (currentMode == MODE_SW1_COUNT) {
    // Đếm tăng số mỗi 500ms
    if (now - lastCountTime >= 500) {
      lastCountTime = now;
      counter++;
      if (counter > 99999999) counter = 1;
      lcd_refresh(); // Cập nhật LCD đồng bộ với số đếm
    }

    // Dịch phải LED đơn mỗi 200ms
    if (now - lastLedShiftTime >= 200) {
      lastLedShiftTime = now;
      ledShiftPos = (ledShiftPos + 1) % 8;
    }

    uint8_t segs[8];
    getSegmentsForNumber(counter, segs);
    uint8_t ledPattern = (1 << ledShiftPos);
    tm1638_updateDisplay(segs, ledPattern);
  } 
  else if (currentMode == MODE_SW2_HELOCC) {
    // Dịch phải LED đơn mỗi 200ms
    if (now - lastLedShiftTime >= 200) {
      lastLedShiftTime = now;
      ledShiftPos = (ledShiftPos + 1) % 8;
    }

    uint8_t ledPattern = (1 << ledShiftPos);
    tm1638_updateDisplay(textHelocc, ledPattern);
  }
  else if (currentMode == MODE_SW3_EVEN_COUNT) {
    // Đếm số chẵn (0, 2, 4, 6...) tăng mỗi 500ms
    if (now - lastCountTime >= 500) {
      lastCountTime = now;
      counter += 2;
      if (counter > 99999998) counter = 0;
      lcd_refresh(); // Cập nhật LCD đồng bộ
    }

    // LED chớp tắt theo chu kỳ 2s (1s Sáng, 1s Tắt)
    if (now - lastLedBlinkTime >= 1000) {
      lastLedBlinkTime = now;
      ledBlinkState = !ledBlinkState;
    }

    uint8_t segs[8];
    getSegmentsForNumber(counter, segs);
    uint8_t ledPattern = ledBlinkState ? 0xFF : 0x00; // 0xFF: sáng cả 8 LED, 0x00: tắt cả 8 LED
    tm1638_updateDisplay(segs, ledPattern);
  }

  delay(20);
}
