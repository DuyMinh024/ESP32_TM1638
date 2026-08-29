# 📌 QUẢN LÝ CHÂN KẾT NỐI (PINOUT.MD)
**Dự án:** `esp32s3_tm1638`  
**Vi điều khiển:** ESP32-S3 N16R8 (Dual-Core LX7 @ 240MHz, 16MB Octal Flash, 8MB Octal PSRAM)  
**File code liên kết:** [`include/pinout.h`](file:///d:/Data_workspace_V94/esp32s3_tm1638/include/pinout.h)

---

## ⚡ 1. QUY TẮC THÔNG BÁO THAY ĐỔI PIN TỨC THÌ (INSTANT SYNC RULE)

> [!IMPORTANT]
> - Mọi sự thay đổi về chân kết nối trong mã nguồn hoặc yêu cầu của người dùng **PHẢI** được cập nhật đồng bộ ngay lập tức vào file `pinout.md` và `include/pinout.h`.
> - Trợ lý AI **bắt buộc** phải ghi chú cảnh báo thay đổi chân kết nối ở phần đầu của thông điệp phản hồi để người dùng nắm bắt và cắm lại dây phần cứng kịp thời.

---

## 🔌 2. BẢNG PHÂN BỔ CHÂN CHI TIẾT (ACTIVE & EXPANSION PINS)

### 2.1. Thiết bị đang kết nối (Active Peripherals)

| Thiết bị / Ngoại vi | Chân trên Module / IC | Chân ESP32-S3 | Loại tín hiệu | Mức logic / Nguồn | Trạng thái | Ghi chú an toàn |
| :--- | :--- | :--- | :--- | :--- | :---: | :--- |
| **TM1638 (LED & KEY)** | `VCC` | `5V / VIN` | Nguồn cấp | 5V DC | 🟢 Đang dùng | Cấp 5V để LED sáng nét nhất |
| | `GND` | `GND` | Nối đất | 0V | 🟢 Đang dùng | Mass chung toàn hệ thống |
| | `STB` | `GPIO 4` | Output | 3.3V Logic | 🟢 Đang dùng | Tín hiệu Strobe (CS) |
| | `CLK` | `GPIO 5` | Output | 3.3V Logic | 🟢 Đang dùng | Xung nhịp Clock |
| | `DIO` | `GPIO 6` | Bidirectional | 3.3V Logic | 🟢 Đang dùng | Dữ liệu Data 2 chiều |
| **IC Đệm 74HC245** | `VCC (Pin 20)` | `5V / VIN` | Nguồn IC đệm | 5V DC | 🟢 Đang dùng | Cấp 5V để chuyển mức logic lên 5V |
| | `GND (Pin 10)` | `GND` | Mass IC đệm | 0V | 🟢 Đang dùng | Mass chung toàn hệ thống |
| | `DIR (Pin 1)` | `5V / VIN` | Chiều truyền | HIGH (5V) | 🟢 Đang dùng | Chiều truyền từ Cổng A sang Cổng B |
| | `~OE (Pin 19)`| `GND` | Cho phép xuất | LOW (0V) | 🟢 Đang dùng | Kéo xuống GND để bật toàn bộ Output |
| | `A1 (Pin 2)` | `GPIO 7` | Input PWM 1 | 3.3V Logic | 🟢 Đang dùng | Nhận xung PWM Motor 1 từ ESP32 |
| | `A2 (Pin 3)` | `GPIO 15` | Input PWM 2 | 3.3V Logic | 🟢 Đang dùng | Nhận xung PWM Motor 2 từ ESP32 |
| | `A3 (Pin 4)` | `GPIO 16` | Input PWM 3 | 3.3V Logic | 🟢 Đang dùng | Nhận xung PWM Motor 3 từ ESP32 |
| | `A4 (Pin 5)` | `GPIO 17` | Input PWM 4 | 3.3V Logic | 🟢 Đang dùng | Nhận xung PWM Motor 4 từ ESP32 |
| **RDS51150 (Motor 1)** | `PWM (Vàng)` | `74HC245 B1 (Pin 18)` | PWM Output | 5.0V (50Hz) | 🟢 Đang dùng | Xung đệm 5V sạch điều khiển Motor 1 |
| **RDS51150 (Motor 2)** | `PWM (Vàng)` | `74HC245 B2 (Pin 17)` | PWM Output | 5.0V (50Hz) | 🟢 Đang dùng | Xung đệm 5V sạch điều khiển Motor 2 |
| **RDS51150 (Motor 3)** | `PWM (Vàng)` | `74HC245 B3 (Pin 16)` | PWM Output | 5.0V (50Hz) | 🟢 Đang dùng | Xung đệm 5V sạch điều khiển Motor 3 |
| **RDS51150 (Motor 4)** | `PWM (Vàng)` | `74HC245 B4 (Pin 15)` | PWM Output | 5.0V (50Hz) | 🟢 Đang dùng | Xung đệm 5V sạch điều khiển Motor 4 |
| **Nguồn Lực RDS51150** | `VCC (Đỏ)` / `GND (Đen)`| `Nguồn Ngoài 12V`| Nguồn động lực | 12V DC (>= 5A-10A)| 🟢 Đang dùng | Bắt buộc nguồn 12V riêng & Nối chung GND ESP32 |

---

### 2.2. Vùng cấm tuyệt đối (Forbidden Pins - OPI Flash/PSRAM)

| Dải chân | Chức năng nội bộ ESP32-S3 N16R8 | Mức độ cảnh báo |
| :--- | :--- | :--- |
| **GPIO 26 $\rightarrow$ GPIO 37** | Kết nối trực tiếp vào **16MB Octal Flash** và **8MB Octal PSRAM** tốc độ cao. | ⛔ **CẤM TUYỆT ĐỐI NỐI DÂY NGOÀI** *(Gây lỗi boot loop hoặc hỏng bộ nhớ)* |

---

### 2.3. Chân an toàn sẵn sàng mở rộng (Safe Free GPIOs)

| Nhóm chân | Danh sách GPIO khả dụng | Ứng dụng đề xuất |
| :--- | :--- | :--- |
| **GPIO thường (Digital/PWM)** | `GPIO 1`, `GPIO 2`, `GPIO 11`, `GPIO 12`, `GPIO 13`, `GPIO 14`, `GPIO 15`, `GPIO 16`, `GPIO 17`, `GPIO 18`, `GPIO 21`, `GPIO 38`, `GPIO 47`, `GPIO 48` | Còi chip (Buzzer), Cảm biến vật cản, Đèn báo phụ, Relay,... |
| **ADC (Analog Inputs)** | `GPIO 1 (ADC1_CH0)`, `GPIO 2 (ADC1_CH1)` | Đọc biến trở xoay, Cảm biến ánh sáng (LDR), Cảm biến nhiệt độ,... |
| **I2C Bus** | `SDA (GPIO 15)`, `SCL (GPIO 16)` | Màn hình OLED, Cảm biến gia tốc MPU6050, RTC DS3231,... |
| **UART Bus** | `TX0 (GPIO 43)`, `RX0 (GPIO 44)` | Giao tiếp máy tính qua chip nạp USB-UART ngoài |
| **USB CDC** | `D- (GPIO 19)`, `D+ (GPIO 20)` | Cổng USB Native cắm trực tiếp vào ESP32-S3 |

---

## 📊 3. SƠ ĐỒ ĐẤU DÂY TRỰC QUAN (VISUAL WIRING MAP)

```text
       +--------------------------------------------------------------------------------+
       |                           NGUỒN NGOÀI 12V DC (>= 5A - 10A)                     |
       +--------------------+-----------------------------------+-----------------------+
                            | (+) 12V                           | (-) GND (0V)
                            |                                   |
         +------------------+---------------+                   |
         |  DÂY ĐỎ VCC (RDS51150 Motor 1-4) |                   |
         +----------------------------------+                   |
                                                                |
         +------------------------------------------------------+-----------------------+
         |                                                                              |
         v                                                                              v
  +--------------+                                                            +-------------------+
  | DÂY ĐEN/NÂU  |                                                            |    CHÂN GND       |
  | (RDS51150)   | <==================== (NỐI CHUNG MASS) =================== |   (ESP32-S3)      |
  +--------------+                                                            +---------+---------+
                                                                                        |
         +------------------------------------------------------------------------------+
         |
         +-------------------------> TM1638 GND & 74HC245 GND (Pin 10) & 74HC245 ~OE (Pin 19)
         |
     [ESP32 5V/VIN] ---------------> TM1638 VCC & 74HC245 VCC (Pin 20) & 74HC245 DIR (Pin 1)
     [ESP32 GPIO 4] ---------------> TM1638 STB
     [ESP32 GPIO 5] ---------------> TM1638 CLK
     [ESP32 GPIO 6] ---------------> TM1638 DIO
         |
     [ESP32 GPIO 7]  --> 74HC245 A1 (Pin 2)  ====> 74HC245 B1 (Pin 18) [5V PWM] --> Dây Vàng RDS51150 #1
     [ESP32 GPIO 15] --> 74HC245 A2 (Pin 3)  ====> 74HC245 B2 (Pin 17) [5V PWM] --> Dây Vàng RDS51150 #2
     [ESP32 GPIO 16] --> 74HC245 A3 (Pin 4)  ====> 74HC245 B3 (Pin 16) [5V PWM] --> Dây Vàng RDS51150 #3
     [ESP32 GPIO 17] --> 74HC245 A4 (Pin 5)  ====> 74HC245 B4 (Pin 15) [5V PWM] --> Dây Vàng RDS51150 #4
```

---

## 📝 4. LỊCH SỬ THAY ĐỔI CHÂN (PINOUT CHANGE LOG)

| Ngày thay đổi | Phiên bản | Chân thay đổi | Nguyên nhân thay đổi | Trạng thái kiểm tra |
| :--- | :---: | :--- | :--- | :---: |
| **2026-08-24** | **v1.0** | Khởi tạo TM1638 (GPIO 4, 5, 6), Servo SG90 (GPIO 7) | Thiết lập kết nối chuẩn tránh vùng cấm GPIO 26-37 | ✅ Hoạt động ổn định |
| **2026-08-25** | **v4.2** | Bổ sung Servo 2 (GPIO 8), Servo 3 (GPIO 9), Servo 4 (GPIO 10) | Hỗ trợ điều khiển độc lập 4 động cơ theo Menu 8-2 | ✅ Đã quy hoạch an toàn |
| **2026-08-26** | **v5.0** | Tích hợp IC đệm **74HC245** chuyển mức logic 3.3V $\rightarrow$ 5V cho Servo 12V **RDS51150** | Nâng cấp mức điện áp xung PWM điều khiển ổn định dòng Servo tải nặng 150KG | ✅ Hoàn thiện tương thích |
