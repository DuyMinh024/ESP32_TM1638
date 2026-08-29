# 🖥️ TÀI LIỆU ĐẶC TẢ THIẾT KẾ: PYTHON GUI ĐIỀU KHIỂN 4 SERVO RDS51150 (270°)
**Dự án:** `esp32_tm1638_rds51150`  
**Bộ điều khiển trung tâm:** ESP32-S3 DevKitC-1 N16R8 (TM1638 + 74HC245)  
**Phần mềm giao diện:** Python Desktop App (CustomTkinter)  
**Phiên bản thiết kế:** v1.0 (Brainstorming Verified)

---

## 1. TỔNG QUAN HỆ THỐNG & MỤC TIÊU
Ứng dụng máy tính (Desktop App) cung cấp giao diện đồ họa trực quan, hiện đại để điều khiển và giám sát thời gian thực 4 động cơ Servo tải nặng **RDS51150 ($0^\circ \rightarrow 270^\circ$)**.

* **Tính năng cốt lõi:**
  1. Hỗ trợ kết nối linh hoạt qua cả **USB Serial (COM Port)** và **Wi-Fi Socket** (cố định IP `192.168.4.1`).
  2. Điều khiển độc lập 4 motor bằng Slider $0^\circ \longleftrightarrow 270^\circ$, nhập số trực tiếp và các nút phím tắt nhanh (`0°`, `135°`, `270°`, `±5°`).
  3. Bảng điều khiển Master All (`All Home 135°`, `All 0°`, `All 270°`, `E-Stop`).
  4. Bộ lập trình chuỗi chuyển động **Motion Sequencer / Keyframes** (Lưu chuỗi tư thế góc, chạy lặp tuần hoàn, xuất/nhập file `.json`).
  5. Đồng bộ 2 chiều thời gian thực (Bi-directional Sync) giữa phần cứng TM1638 và giao diện Python.
  6. Khung Live Terminal Console hiển thị dữ liệu log gói tin thời gian thực.

---

## 2. KIẾN TRÚC MÃ NGUỒN (MODULAR MULTI-THREADED ARCHITECTURE)

```text
esp32_tm1638_rds51150/
├── gui_python/
│   ├── app_gui.py             # Giao diện chính CustomTkinter (Main Window)
│   ├── comm_manager.py        # Module quản lý giao tiếp đa luồng (Serial COM & Wi-Fi)
│   ├── sequencer_manager.py   # Module điều phối chuỗi chuyển động Keyframes & File JSON
│   ├── requirements.txt       # Danh sách thư viện phụ thuộc (customtkinter, pyserial)
│   └── presets/               # Thư mục lưu trữ các kịch bản chuyển động (*.json)
```

---

## 3. GIAO THỨC TRUYỀN THÔNG (COMMUNICATION PROTOCOL)

### 3.1. Gói tin Lệnh từ Máy tính -> ESP32-S3
* `SET:<motor>:<angle>\n` -> Đặt góc động cơ (VD: `SET:1:135\n`)
* `ALL:<a1>,<a2>,<a3>,<a4>\n` -> Đặt đồng thời 4 động cơ (VD: `ALL:135,135,135,135\n`)
* `ESTOP\n` -> Dừng khẩn cấp / Giải phóng xung servo (Standby)
* `MODE:<MAN|AUTO>\n` -> Chuyển chế độ hoạt động

### 3.2. Gói tin Telemetry từ ESP32-S3 -> Máy tính
* `TELE:<a1>,<a2>,<a3>,<a4>,<selectedMotor>,<mode>\n` (VD: `TELE:135,90,270,0,1,MAN\n`)

---

## 4. NHẬT KÝ QUYẾT ĐỊNH THIẾT KẾ (DECISION LOG)

| STT | Vấn đề quyết định | Lựa chọn đã chốt | Các phương án đã cân nhắc | Lý do chọn lựa |
| :---: | :--- | :--- | :--- | :--- |
| **D1** | Phương thức giao tiếp | **Dual Mode: USB Serial & Wi-Fi** | Chỉ Serial, Chỉ Wi-Fi | Đảm bảo độ trễ thấp khi cắm USB và tiện lợi khi dùng Wi-Fi |
| **D2** | Framework GUI | **CustomTkinter** | PyQt6, Tkinter cơ bản, Web GUI | Giao diện hiện đại (Dark/Light), nhẹ, dễ triển khai |
| **D3** | Gói tính năng | **Gói Nâng Cao (Advanced)** | Gói Tiêu chuẩn | Có thêm Motion Sequencer và lưu/tải file kịch bản JSON |
| **D4** | Đồng bộ dữ liệu | **Đồng bộ 2 chiều (Bi-directional)** | 1 chiều Master-Slave | Đảm bảo màn hình PC luôn phản ánh đúng góc thực tế trên TM1638 |
| **D5** | Cấu hình IP Wi-Fi | **Cố định `192.168.4.1`** | Ô nhập IP tự do | Tối giản thao tác, SoftAP ESP32 luôn có IP mặc định cố định |
| **D6** | Giới hạn dòng lệnh | **Rate Limiting 25Hz (40ms)** | Gửi liên tục mỗi pixel chuột | Chống tràn bộ đệm Serial Buffer gây lag động cơ |
