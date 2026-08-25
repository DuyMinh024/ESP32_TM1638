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

| Thiết bị / Ngoại vi | Chân trên Module | Chân ESP32-S3 | Loại tín hiệu | Mức logic / Nguồn | Trạng thái | Ghi chú an toàn |
| :--- | :--- | :--- | :--- | :--- | :---: | :--- |
| **TM1638 (LED & KEY)** | `VCC` | `5V / VIN` | Nguồn cấp | 5V DC | 🟢 Đang dùng | Cấp 5V để LED sáng nét nhất |
| | `GND` | `GND` | Nối đất | 0V | 🟢 Đang dùng | Mass chung toàn hệ thống |
| | `STB` | `GPIO 4` | Output | 3.3V Logic | 🟢 Đang dùng | Tín hiệu Strobe (CS) |
| | `CLK` | `GPIO 5` | Output | 3.3V Logic | 🟢 Đang dùng | Xung nhịp Clock |
| | `DIO` | `GPIO 6` | Bidirectional | 3.3V Logic | 🟢 Đang dùng | Dữ liệu Data 2 chiều |
| **Servo SG90** | `VCC (Đỏ)` | `5V` | Nguồn động cơ | 5V DC (> 1A) | 🟢 Đang dùng | Khuyên dùng nguồn 5V ngoài nếu kéo tải |
| | `GND (Nâu/Đen)`| `GND` | Nối đất | 0V | 🟢 Đang dùng | Nối chung mass với ESP32 |
| | `PWM (Cam/Vàng)`| `GPIO 7` | PWM Output | 3.3V (50Hz) | 🟢 Đang dùng | Tín hiệu điều khiển góc ($0^\circ - 180^\circ$) |

---

### 2.2. Vùng cấm tuyệt đối (Forbidden Pins - OPI Flash/PSRAM)

| Dải chân | Chức năng nội bộ ESP32-S3 N16R8 | Mức độ cảnh báo |
| :--- | :--- | :--- |
| **GPIO 26 $\rightarrow$ GPIO 37** | Kết nối trực tiếp vào **16MB Octal Flash** và **8MB Octal PSRAM** tốc độ cao. | ⛔ **CẤM TUYỆT ĐỐI NỐI DÂY NGOÀI** *(Gây lỗi boot loop hoặc hỏng bộ nhớ)* |

---

### 2.3. Chân an toàn sẵn sàng mở rộng (Safe Free GPIOs)

| Nhóm chân | Danh sách GPIO khả dụng | Ứng dụng đề xuất |
| :--- | :--- | :--- |
| **GPIO thường (Digital/PWM)** | `GPIO 1`, `GPIO 2`, `GPIO 8`, `GPIO 9`, `GPIO 10`, `GPIO 11`, `GPIO 12`, `GPIO 13`, `GPIO 14`, `GPIO 15`, `GPIO 16`, `GPIO 17`, `GPIO 18`, `GPIO 21`, `GPIO 38`, `GPIO 47`, `GPIO 48` | Còi chip (Buzzer), Cảm biến vật cản, Đèn báo phụ, Relay,... |
| **ADC (Analog Inputs)** | `GPIO 1 (ADC1_CH0)`, `GPIO 2 (ADC1_CH1)`, `GPIO 8 (ADC1_CH7)`, `GPIO 9 (ADC1_CH8)` | Đọc biến trở xoay điều chỉnh góc Servo, Cảm biến ánh sáng (LDR), Cảm biến nhiệt độ,... |
| **I2C Bus** | `SDA (GPIO 8 / GPIO 15)`, `SCL (GPIO 9 / GPIO 16)` | Màn hình OLED, Cảm biến gia tốc MPU6050, RTC DS3231,... |
| **UART Bus** | `TX0 (GPIO 43)`, `RX0 (GPIO 44)` | Giao tiếp máy tính qua chip nạp USB-UART ngoài |
| **USB CDC** | `D- (GPIO 19)`, `D+ (GPIO 20)` | Cổng USB Native cắm trực tiếp vào ESP32-S3 |

---

## 📊 3. SƠ ĐỒ ĐẤU DÂY TRỰC QUAN (VISUAL WIRING MAP)

```
       +------------------------------------------------------+
       |               ESP32-S3 DevKitC-1 N16R8               |
       |                                                      |
       |  [5V]  --------------------> TM1638 VCC & Servo VCC  |
       |  [GND] --------------------> TM1638 GND & Servo GND  |
       |                                                      |
       |  [GPIO 4] -----------------> TM1638 STB              |
       |  [GPIO 5] -----------------> TM1638 CLK              |
       |  [GPIO 6] -----------------> TM1638 DIO              |
       |                                                      |
       |  [GPIO 7] -----------------> Servo SG90 PWM (Cam)    |
       +------------------------------------------------------+
```

---

## 📝 4. LỊCH SỬ THAY ĐỔI CHÂN (PINOUT CHANGE LOG)

| Ngày thay đổi | Phiên bản | Chân thay đổi | Nguyên nhân thay đổi | Trạng thái kiểm tra |
| :--- | :---: | :--- | :--- | :---: |
| **2026-08-24** | **v1.0** | Khởi tạo TM1638 (GPIO 4, 5, 6), Servo SG90 (GPIO 7) | Thiết lập kết nối chuẩn tránh vùng cấm GPIO 26-37 | ✅ Hoạt động ổn định |
