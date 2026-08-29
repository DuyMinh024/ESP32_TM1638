# BẢNG THÔNG SỐ KỸ THUẬT THIẾT BỊ: SERVO RDS51150 (270 ĐỘ / 150KG.CM)
**Dự án:** `esp32_tm1638_rds51150`  
**Mục đích:** Lưu trữ thông số kỹ thuật, sơ đồ chân và hướng dẫn tích hợp động cơ Servo tải nặng **RDS51150 (270°)** qua **IC đệm 74HC245** với bộ điều khiển **ESP32-S3 DevKitC-1 N16R8**.

---

## 1. TỔNG QUAN THIẾT BỊ (OVERVIEW)

* **Tên linh kiện:** Động cơ Servo kỹ thuật số tải nặng **RDS51150** (DSSERVO DS51150 / RDS51150 270° Robotic Digital Servo).
* **Ứng dụng chính:** Khớp xoay chịu tải lớn cho cánh tay Robot công nghiệp, cơ cấu Pan-Tilt Gimbal, hệ thống quay góc chính xác $0^\circ \rightarrow 270^\circ$.
* **Cơ cấu truyền động:** Toàn bộ bánh răng kim loại thép siêu bền (Full Metal Gears), trang bị 2 vòng bi kép (Dual Ball Bearings - 2BB), vỏ nhôm CNC tản nhiệt tối ưu.
* **Chuẩn kháng nước & bụi:** IP65 / IP66.

```text
       +------------------------------------------------------+
       |            SERVO RDS51150 (270° - 150KG.CM)          |
       |                                                      |
       |  [Kích thước]: 65 x 30 x 48 mm                       |
       |  [Trọng lượng]: ~163g                                |
       |  [Bánh răng]: Full Metal (Thép cứng)                 |
       |  [Góc quay]: 0° -> 270° (Dải rộng)                  |
       +------------------------------------------------------+
```

---

## 2. BẢNG THÔNG SỐ ĐIỆN ÁP & LỰC KÉO (ELECTRICAL SPECIFICATIONS)

| Thông số kỹ thuật | Giá trị chi tiết | Ghi chú vận hành |
| :--- | :--- | :--- |
| **Dải điện áp hoạt động** | **10.0V -> 12.6V DC** | Khuyên dùng nguồn xung **12V DC (5A - 10A)** hoặc pin **3S LiPo** |
| **Lực kéo giữ (Stall Torque)** | • **150 kg.cm** tại 10.0V<br>• **165 kg.cm** tại 12.0V<br>• **173 kg.cm** tại 12.6V | Lực kéo cực khỏe cho các cơ cấu nâng tải nặng |
| **Tốc độ phản hồi (Operating Speed)** | • **0.24 s/60°** tại 10.0V<br>• **0.21 s/60°** tại 12.0V<br>• **0.19 s/60°** tại 12.6V | Tốc độ quét góc mượt mà và chính xác |
| **Dải độ rộng xung (Pulse Width Range)** | **500 us -> 2500 us** | Tuyến tính tương ứng toàn dải góc **0° -> 270°** |
| **Điểm trung tâm Home** | **1500 us** | Vị trí góc Home **135°** |
| **Dải chết tín hiệu (Dead Band)** | **3 us** | Độ nhạy phản hồi vi mô cực cao |
| **Tần số điều khiển PWM** | **50Hz -> 333Hz** | Tần số tiêu chuẩn: **50Hz** (Chu kỳ 20ms) |
| **Mức logic chân tín hiệu PWM** | **5.0V Logic** (qua IC đệm 74HC245) | Đệm từ xung 3.3V ESP32-S3 lên 5V chuẩn công nghiệp |

---

## 3. SƠ ĐỒ ĐẤU NỐI CHÂN DÂY (WIRING & PINOUT)

### 3.1. Quy ước màu dây Servo RDS51150

| Màu dây | Ký hiệu | Tín hiệu | Kết nối phần cứng |
| :---: | :---: | :--- | :--- |
| **ĐỎ (Red)** | VCC | Nguồn dương động cơ (+10V -> +12.6V) | Nối vào cực Dương (+) của **Nguồn 12V ngoài** |
| **ĐEN / NÂU (Black/Brown)** | GND | Nguồn âm (0V) | Nối chung Mass (GND) của **Nguồn 12V**, **74HC245** và **ESP32-S3** |
| **VÀNG / TRẮNG (Yellow/White)** | PWM | Tín hiệu xung điều khiển góc | Nối vào Cổng B của **74HC245** (B1, B2, B3, B4) |

---

## 4. NGUYÊN TẮC AN TOÀN PHẦN CỨNG BẮT BUỘC

1. **KHÔNG CẤP NGUỒN TỪ CỔNG USB 5V CỦA ESP32:**
   - Servo RDS51150 yêu cầu điện áp tối thiểu **10V DC**. Cấp 5V USB sẽ không làm động cơ hoạt động và gây sụt áp tức thời làm hỏng chip/cháy cổng USB máy tính.
2. **BẮT BUỘC NỐI CHUNG MASS (COMMON GND):**
   - Chân âm (GND) của nguồn 12V cấp cho RDS51150 **PHẢI** được nối thông với chân GND của mạch ESP32-S3 và 74HC245 để xung PWM có mốc điện áp tham chiếu 0V ổn định.
3. **BẢO VỆ XUNG PHẦN MỀM:**
   - Trong code C++, luôn khởi tạo phạm vi xung: `myServo.attach(SERVO_PIN, 500, 2500)`.
   - Luôn sử dụng hàm giới hạn `constrain(angle, 0, 270)` và ánh xạ `map(angle, 0, 270, 500, 2500)` trước khi ghi xung ra động cơ qua `writeMicroseconds()`.

---

## 5. BẢNG ĐỐI CHIẾU THIẾT KẾ PHẦN MỀM TRONG DỰ ÁN

| Hạng mục dự án | Cấu hình cho SG90 cũ | Cấu hình nâng cấp cho RDS51150 (270°) |
| :--- | :--- | :--- |
| **Điện áp hoạt động** | 5V DC | **12V DC Nguồn ngoài (>= 5A - 10A)** |
| **IC Đệm logic xung** | Không có (3.3V) | **74HC245 (Nâng xung lên 5.0V)** |
| **Góc quay toàn dải** | 0° - 180° | **0° - 270°** |
| **Dải xung cấu hình** | 500 - 2400 us | **500 - 2500 us** (Ánh xạ 0° -> 270°) |
| **Góc trung tâm Home** | 90° (1500 us) | **135° (1500 us)** |
| **Kênh điều khiển** | 4 Kênh (GPIO 7, 8, 9, 10) | **4 Kênh qua 74HC245 (A1-A4 -> B1-B4)** |
| **Độ nhạy Deadband** | 5 us | **3 us** (Mượt mà hơn) |
