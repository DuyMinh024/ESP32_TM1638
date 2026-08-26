# BẢNG THÔNG SỐ KỸ THUẬT THIẾT BỊ: SERVO RDS51150 (150KG.CM)
**Dự án:** esp32s3_tm1638  
**Mục đích:** Lưu trữ thông số kỹ thuật, sơ đồ chân và hướng dẫn tích hợp động cơ Servo tải nặng **RDS51150** với bộ điều khiển **ESP32-S3 DevKitC-1 N16R8**.

---

## 1. TỔNG QUAN THIẾT BỊ (OVERVIEW)

* **Tên linh kiện:** Động cơ Servo kỹ thuật số tải nặng **RDS51150** (DSSERVO DS51150 / RDS51150 Robotic Digital Servo).
* **Ứng dụng chính:** Khớp xoay chịu tải lớn cho cánh tay Robot công nghiệp, cơ cấu Pan-Tilt Gimbal, hệ thống quay góc chính xác trong tự động hóa.
* **Cơ cấu truyền động:** Toàn bộ bánh răng kim loại thép siêu bền (Full Metal Gears), trang bị 2 vòng bi kép (Dual Ball Bearings - 2BB), vỏ nhôm CNC tản nhiệt tối ưu.
* **Chuẩn kháng nước & bụi:** IP65 / IP66.

`
       +------------------------------------------------------+
       |                SERVO RDS51150 (150KG.CM)             |
       |                                                      |
       |  [Kích thước]: 65 x 30 x 48 mm                       |
       |  [Trọng lượng]: ~163g                                |
       |  [Bánh răng]: Full Metal (Thép cứng)                 |
       |  [Góc quay]: 180° / 270° (Tùy phiên bản)             |
       +------------------------------------------------------+
`

---

## 2. BẢNG THÔNG SỐ ĐIỆN ÁP & LỰC KÉO (ELECTRICAL SPECIFICATIONS)

| Thông số kỹ thuật | Giá trị chi tiết | Ghi chú vận hành |
| :--- | :--- | :--- |
| **Dải điện áp hoạt động** | **10.0V -> 12.6V DC** | Khuyên dùng nguồn xung **12V DC (5A - 10A)** hoặc pin **3S LiPo** |
| **Lực kéo giữ (Stall Torque)** | • **150 kg.cm** tại 10.0V<br>• **165 kg.cm** tại 12.0V<br>• **173 kg.cm** tại 12.6V | Lực kéo cực khỏe cho các cơ cấu nâng tải nặng |
| **Tốc độ phản hồi (Operating Speed)** | • **0.24 s/60°** tại 10.0V<br>• **0.21 s/60°** tại 12.0V<br>• **0.19 s/60°** tại 12.6V | Tốc độ quét góc mượt mà và chính xác |
| **Dải độ rộng xung (Pulse Width Range)** | **500 us -> 2500 us** | Tương thích chuẩn thư viện ESP32Servo |
| **Điểm trung tâm (Neutral Point)** | **1500 us** | Vị trí góc Home 90° |
| **Dải chết tín hiệu (Dead Band)** | **3 us** | Độ nhạy phản hồi vi mô cực cao |
| **Tần số điều khiển PWM** | **50Hz -> 333Hz** | Tần số tiêu chuẩn: **50Hz** (Chu kỳ 20ms) |
| **Mức logic chân tín hiệu PWM** | **3.3V / 5.0V Logic** | **Tương thích trực tiếp với GPIO 3.3V của ESP32-S3** |

---

## 3. SƠ ĐỒ ĐẤU NỐI CHÂN DÂY (WIRING & PINOUT)

### 3.1. Quy ước màu dây Servo RDS51150

| Màu dây | Ký hiệu | Tín hiệu | Kết nối phần cứng |
| :---: | :---: | :--- | :--- |
| **ĐỎ (Red)** | VCC | Nguồn dương động cơ (+10V -> +12.6V) | Nối vào cực Dương (+) của **Nguồn 12V ngoài** |
| **ĐEN / NÂU (Black/Brown)** | GND | Nguồn âm (0V) | Nối chung Mass (GND) của **Nguồn 12V** và **ESP32-S3** |
| **VÀNG / TRẮNG (Yellow/White)** | PWM | Tín hiệu xung điều khiển góc | Nối vào GPIO ESP32-S3 (GPIO 7, GPIO 8, GPIO 9, GPIO 10) |

---

### 3.2. Sơ đồ mạch nguyên lý kết nối với ESP32-S3

`
     +-------------------+                  +-------------------------+
     |   NGUỒN NGOÀI     |                  |        ESP32-S3         |
     |   12V DC (>=5A)   |                  |    DevKitC-1 N16R8      |
     +---------+---------+                  +------------+------------+
               | (+) 12V                                 |
               |                                         |
               +-------------> [Dây ĐỎ RDS51150]         |
               |                                         |
               | (-) GND                     GND         |
               +------------------------------+--------> [Dây ĐEN RDS51150]
                                              |          (Nối chung Mass GND)
                                              |
                                            GPIO 7 ----> [Dây VÀNG PWM Motor 1]
                                            GPIO 8 ----> [Dây VÀNG PWM Motor 2]
                                            GPIO 9 ----> [Dây VÀNG PWM Motor 3]
                                            GPIO 10 ---> [Dây VÀNG PWM Motor 4]
`

---

## 4. NGUYÊN TẮC AN TOÀN PHẦN CỨNG BẮT BUỘC

1. **KHÔNG CẤP NGUỒN TỪ CỔNG USB 5V CỦA ESP32:**
   - Servo RDS51150 yêu cầu điện áp tối thiểu **10V DC**. Cấp 5V USB sẽ không làm động cơ hoạt động và gây sụt áp tức thời làm hỏng chip/cháy cổng USB máy tính.
2. **BẮT BUỘC NỐI CHUNG MASS (COMMON GND):**
   - Chân âm (GND) của nguồn 12V cấp cho RDS51150 **PHẢI** được nối thông với chân GND của mạch ESP32-S3 để xung PWM có mốc điện áp tham chiếu 0V ổn định.
3. **BẢO VỆ XUNG PHẦN MỀM:**
   - Trong code C++, luôn khởi tạo phạm vi xung: myServo.attach(SERVO_PIN, 500, 2500) để đảm bảo bao phủ đủ 100% dải quay của động cơ.
   - Luôn sử dụng hàm giới hạn constrain(angle, 0, 180) trước khi ghi xung ra động cơ.

---

## 5. BẢNG ĐỐI CHIẾU THIẾT KẾ PHẦN MỀM TRONG DỰ ÁN

| Hạng mục dự án | Cấu hình cho SG90 cũ | Cấu hình nâng cấp cho RDS51150 |
| :--- | :--- | :--- |
| **Điện áp hoạt động** | 5V DC | **12V DC Nguồn ngoài** |
| **Dải xung cấu hình** | 500 - 2400 us | **500 - 2500 us** (Đầy đủ dải góc) |
| **Góc trung tâm Home** | 90° (1500 us) | **90° (1500 us)** |
| **Kênh điều khiển** | 4 Kênh (GPIO 7, 8, 9, 10) | **4 Kênh (GPIO 7, 8, 9, 10)** |
| **Độ nhạy Deadband** | 5 us | **3 us** (Mượt mà hơn) |
