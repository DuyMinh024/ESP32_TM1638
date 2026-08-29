# 🚀 Dự án: ESP32-S3 N16R8 + TM1638 (LED & KEY) + 74HC245 + 4x Servo RDS51150 (270°)

Dự án PlatformIO điều khiển 4 động cơ **Servo tải nặng RDS51150 (270° / 150kg.cm)** qua **IC đệm 74HC245** và hiển thị thông số trên module **TM1638** (gồm 8 LED 7 đoạn, 8 LED đơn và 8 nút nhấn) sử dụng vi điều khiển **ESP32-S3 DevKitC-1 N16R8**.

---

## 📌 1. Cấu hình phần cứng & Sơ đồ đấu nối

### 1.1. Bảng nối chân (Pinout Mapping)

| Thiết bị / Ngoại vi | Chân trên Module / IC | Chân ESP32-S3 N16R8 | Chức năng | Ghi chú an toàn |
| :--- | :--- | :--- | :--- | :--- |
| **TM1638** | `VCC` | `5V / VIN` | Nguồn cấp 5V | Cấp 5V để LED sáng nét nhất |
| | `GND` | `GND` | Nối đất (0V) | Mass chung toàn hệ thống |
| | `STB` | `GPIO 4` | Strobe (CS) | Tín hiệu chọn chip TM1638 |
| | `CLK` | `GPIO 5` | Clock | Xung nhịp đồng bộ |
| | `DIO` | `GPIO 6` | Data I/O | Dữ liệu 2 chiều (Đọc phím / Ghi LED) |
| **IC Đệm 74HC245** | `VCC (Pin 20)` / `DIR (Pin 1)` | `5V / VIN` | Nguồn & Hướng truyền | Cấp 5V, truyền từ Cổng A sang Cổng B |
| | `GND (Pin 10)` / `~OE (Pin 19)`| `GND` | Mass & Cho phép xuất | Mass chung, kéo LOW để xuất tín hiệu |
| | `A1 (Pin 2)` | `GPIO 7` | Input PWM Motor 1 | Xung PWM 3.3V từ ESP32-S3 |
| | `A2 (Pin 3)` | `GPIO 15` | Input PWM Motor 2 | Xung PWM 3.3V từ ESP32-S3 |
| | `A3 (Pin 4)` | `GPIO 16` | Input PWM Motor 3 | Xung PWM 3.3V từ ESP32-S3 |
| | `A4 (Pin 5)` | `GPIO 17` | Input PWM Motor 4 | Xung PWM 3.3V từ ESP32-S3 |
| **RDS51150 (Motor 1)** | `PWM (Dây Vàng)` | `74HC245 B1 (Pin 18)` | PWM Output 5.0V | Xung đệm 5V sạch điều khiển Motor 1 ($0^\circ - 270^\circ$) |
| **RDS51150 (Motor 2)** | `PWM (Dây Vàng)` | `74HC245 B2 (Pin 17)` | PWM Output 5.0V | Xung đệm 5V sạch điều khiển Motor 2 ($0^\circ - 270^\circ$) |
| **RDS51150 (Motor 3)** | `PWM (Dây Vàng)` | `74HC245 B3 (Pin 16)` | PWM Output 5.0V | Xung đệm 5V sạch điều khiển Motor 3 ($0^\circ - 270^\circ$) |
| **RDS51150 (Motor 4)** | `PWM (Dây Vàng)` | `74HC245 B4 (Pin 15)` | PWM Output 5.0V | Xung đệm 5V sạch điều khiển Motor 4 ($0^\circ - 270^\circ$) |
| **Nguồn Động cơ RDS51150** | `VCC (Đỏ)` / `GND (Đen)` | `Nguồn Ngoài 12V DC` | Nguồn động lực | Bắt buộc nguồn 12V riêng (>= 5A - 10A) & nối chung GND với ESP32 |

> ⚠️ **Chú ý:** ESP32-S3 N16R8 sử dụng Octal SPI Flash & PSRAM chiếm các chân **GPIO 26 -> GPIO 37**. Cấm tuyệt đối cắm dây vào các chân này.

---

## 📂 2. Cấu trúc thư mục dự án

```
esp32_tm1638_rds51150/
├── include/                 # Thư mục chứa các file header (.h)
│   ├── cmd_parser.h         # Khai báo bộ xử lý lệnh điều khiển PC (Serial & Wi-Fi TCP)
│   ├── ota_manager.h        # Khai báo module nạp firmware qua Wi-Fi OTA
│   ├── page_manager.h       # Khai báo hệ thống điều phối 8 Page
│   ├── pinout.h             # Bảng định nghĩa chân kết nối phần cứng
│   └── pages/               # Header cho từng trang (page1.h -> page8.h, page_common.h)
├── src/                     # Mã nguồn C++ chính (.cpp)
│   ├── main.cpp             # Vòng lặp chính, khởi tạo & đọc phím non-blocking
│   ├── cmd_parser.cpp       # Phân tích lệnh 2 chiều (SET, ALL, ESTOP, MODE, GET)
│   ├── ota_manager.cpp      # Quản lý Wi-Fi SoftAP & Server ArduinoOTA
│   ├── page_manager.cpp     # Điều phối máy trạng thái HMI 2 bước & LED chỉ thị
│   └── pages/               # Mã nguồn xử lý riêng cho 8 trang (page1.cpp -> page8.cpp)
├── gui_python/              # Ứng dụng Desktop Python GUI (CustomTkinter)
│   ├── app_gui.py           # Giao diện chính CustomTkinter (Cửa sổ 1150x780)
│   ├── comm_manager.py      # Quản lý giao tiếp đa luồng (USB Serial & Wi-Fi Socket)
│   ├── sequencer_manager.py # Quản lý kịch bản chuỗi chuyển động Keyframes & File JSON
│   ├── requirements.txt     # Danh sách thư viện: customtkinter, pyserial
│   └── presets/             # Thư mục lưu các kịch bản chuyển động (*.json)
│       └── default_pose.json # Kịch bản mẫu ban đầu (4 bước pick & place)
├── platformio.ini           # Cấu hình PlatformIO & nạp thư viện tự động
├── pinout.md                # Tài liệu quản lý sơ đồ cắm dây chi tiết
├── thietbi.md               # Bảng thông số kỹ thuật Động cơ Servo RDS51150 (270°)
├── gui_python_design.md     # Bản đặc tả thiết kế chi tiết phần mềm Python GUI
├── rule.md                  # Quy định an toàn phần cứng & nhật ký phiên bản
├── workflow.md              # Bản đặc tả ý tưởng toàn diện & kết quả Code Review
└── readme.md                # Tài liệu hướng dẫn sử dụng & tổng quan dự án
```

---

## 🛠️ 3. Thư viện sử dụng

Dự án tự động tải các thư viện qua `platformio.ini`:
1. **`TM1638plus`** (Gavin Lyons): Hỗ trợ giao tiếp nhanh với IC TM1638, hiển thị chuỗi ký tự, số nguyên, số hex và đọc ma trận 8 phím bấm.
2. **`ESP32Servo`** (Kevin Harrington): Thư viện điều khiển Servo chuẩn xác bằng phần cứng PWM (LEDC) của dòng chip ESP32/ESP32-S3.

Yêu cầu cho ứng dụng Python Desktop GUI (`gui_python/requirements.txt`):
* `customtkinter >= 5.2.0`
* `pyserial >= 3.5`

---

## 💻 4. Hướng dẫn sử dụng & Nạp chương trình

### 4.1. Nạp Firmware cho ESP32-S3
1. Mở dự án `d:\Data_workspace_V94\esp32_tm1638_rds51150` bằng **VS Code** (đã cài extension PlatformIO).
2. Kết nối ESP32-S3 với máy tính qua cổng USB.
3. Nhấn nút **Build** ($\checkmark$) hoặc chạy lệnh:
   ```bash
   pio run
   ```
4. Nhấn nút **Upload** ($\rightarrow$) hoặc chạy lệnh:
   ```bash
   pio run --target upload
   ```
5. Mở **Serial Monitor** (Baudrate `115200`) để quan sát log sự kiện nút bấm và phản hồi góc quay của Servo.

### 4.2. Khởi chạy Ứng dụng Python Desktop GUI
1. Cài đặt các thư viện cần thiết:
   ```bash
   pip install -r gui_python/requirements.txt
   ```
2. Khởi chạy ứng dụng:
   ```bash
   python gui_python/app_gui.py
   ```
3. **Kết nối USB Serial:** Chọn cổng COM (VD: `COM10`), nhấn nút **Kết Nối Thiết Bị**.
4. **Kết nối Wi-Fi:** Bật chế độ Wi-Fi OTA trên thiết bị (Menu 8-4), chuyển sang tab **Wi-Fi Socket** trên app (IP `192.168.4.1:8080`) và nhấn **Kết Nối Thiết Bị**.

---

## 🎯 5. Kịch bản điều khiển & Hệ thống HMI 2 bước

- **Khởi động:** Hiển thị dòng chữ `PAGE-SYS`, 4 Servo RDS51150 quay về góc Home `135°`, LED 7 đoạn hiển thị tĩnh `M1  135`, sáng LED 1 chỉ thị Motor 1.
- **Quy chuẩn Tương tác 2 bước (Chống bấm nhầm):**
  - **Lần bấm 1 (Select):** LED 7 đoạn nhấp nháy tên chức năng (300ms Sáng / 200ms Tắt), LED đơn chỉ thị tương ứng nhấp nháy đồng bộ.
  - **Lần bấm 2 (Confirm):** Nhấn lại phím đó trong 5s để xác nhận thực thi chức năng và hiển thị tĩnh. Sau 5s không nhấn sẽ tự động hủy về trạng thái tĩnh ban đầu.
- **Quy tắc điều khiển Đa Động cơ:** Mọi thao tác từ nút S1 $\rightarrow$ S5 áp dụng cho **Động cơ đang được chọn (`selectedMotor` = 1..4)** trong Menu 8-2. Hiển thị mã Motor: `Mx  xxx` và sáng LED 1 $\rightarrow$ 4 tương ứng.
- **Chức năng 8 nút bấm:**
  - **S1:** Tinh chỉnh quay Trái $-5^\circ$ của Motor đang chọn (1 bước tức thì Direct Action): `motorAngles[selectedMotor-1] -= 5`, hiển thị `Mx  xxx` (Sáng LED chỉ thị Motor).
  - **S2:** Tinh chỉnh quay Phải $+5^\circ$ của Motor đang chọn (1 bước tức thì Direct Action): `motorAngles[selectedMotor-1] += 5`, hiển thị `Mx  xxx` (Sáng LED chỉ thị Motor).
  - **S3:** Về vị trí Home 135° của Motor đang chọn `SET  HOM` $\rightarrow$ `Mx  135` (Sáng LED chỉ thị Motor).
  - **S4:** Đưa về góc cực trái an toàn 15° của Motor đang chọn `SET   15` $\rightarrow$ `Mx   15` (Sáng LED chỉ thị Motor).
  - **S5:** Đưa về góc cực phải an toàn 255° của Motor đang chọn `SET  255` $\rightarrow$ `Mx  255` (Sáng LED chỉ thị Motor).
  - **S6:** Dự phòng mở rộng (`RES    6`).
  - **S7:** Bật / Tắt Nguồn Hệ Thống (Power Standby Toggle):
    - **Tắt Nguồn (2 bước):** Lần 1 nhấp nháy `PWR  OFF` $\rightarrow$ Lần 2 xác nhận vào **Standby**: Tắt toàn bộ màn hình 7 đoạn & 8 LED, ngắt xung 4 Servo (`detach`), khóa bàn phím S1-S6/S8.
    - **Bật Nguồn (1 chạm):** Nhấn 1 lần S7 khi đang Standby: Thức dậy tức thì, khởi tạo lại xung 4 Servo (`attach`), khôi phục góc cũ & hiển thị tĩnh `PWR   ON` (1s) rồi khôi phục màn hình chính.
  - **S8:** Hệ thống Menu đa cấp & Bàn phím số ảo (`MENU-ROT` $\rightarrow$ `SEL  1-8`):
    - **8-1:** Chọn chế độ MAN / AUTO (`MOD-MANU`, `MOD-AUTO`).
    - **8-2:** Chọn Động cơ 1 $\rightarrow$ 4 (`MTR 1-3`, `MTR ALL`, bị khóa `LOCK-AUT` khi đang ở Auto).
    - **8-3:** Bàn phím số ảo 2 Bank nhập góc trực tiếp 15-255° (`A1   xxx` / `A2   xxx` $\rightarrow$ `SET  xxx` / `ERR  255`).
    - **8-4:** Dịch vụ nạp code không dây OTA Wi-Fi SoftAP (`ESP32S3_TM1638_OTA` / `12345678`), báo tiến trình `OTA 045%` & Bar graph 8 LED.
    - **8-8:** Thoát Menu quay về Màn hình chính (`EXIT-MNU`).

---

## 🖥️ 6. Các tính năng nổi bật của Python Desktop GUI (`gui_python/`)

1. **Giao diện hiện đại CustomTkinter:** Hỗ trợ giao diện Dark/Light mode, độ phân giải cao High-DPI, bố cục 2 cột trực quan.
2. **Hỗ trợ Dual Mode kết nối:**
   - **USB Serial (COM Auto-detect):** Tự động phát hiện cổng COM, độ trễ thấp < 10ms.
   - **Wi-Fi TCP Socket (192.168.4.1:8080):** Điều khiển không dây trực tiếp từ máy tính sang ESP32-S3.
3. **Điều khiển Motor Độc lập (Tab 1):**
   - 4 Motor Card với Slider $0^\circ \longleftrightarrow 270^\circ$, hiển thị số lớn, ô nhập số chính xác và nút bấm nhanh (`0°`, `135°`, `270°`, `±5°`).
   - Cụm điều khiển Master All: `All Home 135°`, `All 0°`, `All 270°`, `E-STOP`.
4. **Bộ lập trình chuỗi chuyển động Motion Sequencer (Tab 2):**
   - Chụp tư thế hiện tại (Capture Pose), thêm/sửa/xóa/đổi thứ tự các bước Keyframe.
   - Chế độ phát 1 lần (Play Once) hoặc chạy tuần hoàn lặp vô tận (Loop).
   - Xuất và nạp kịch bản ra file JSON (`presets/*.json`).
5. **Đồng bộ 2 chiều thời gian thực (Bi-directional Telemetry):**
   - Cập nhật tức thời vị trí Slider trên máy tính khi người dùng thao tác phím vật lý trên TM1638 hoặc khi ESP32 chạy chế độ Auto Sweep.
6. **Live Terminal Console:**
   - Khung hiển thị các gói tin truyền thông thời gian thực với dấu thời gian `[HH:MM:SS]`.

---

## 📝 7. Nhật ký công việc & Tiến độ phát triển (Work Log & Progress)

| Thời gian | Hạng mục công việc | Chi tiết thực hiện | Trạng thái |
| :--- | :--- | :--- | :--- |
| **2026-08-24 15:40** | Sửa lỗi mã hóa `platformio.ini` | Phát hiện và loại bỏ mã hóa UTF-8 BOM (`\ufeff`) gây ra lỗi section header. Đã nạp và biên dịch thử bằng `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 16:00** | Thiết lập quy trình ghi log & AI Callback | Cập nhật `readme.md` mục Nhật ký công việc; tích hợp cơ chế AI Callback đối chiếu quy định trong `rule.md` & `workflow.md`. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 16:05** | Phân tích cơ chế tự động hóa & Tối ưu chi phí Token | Phân tích phương án lắng nghe sự thay đổi của `workflow.md` (Event-driven vs Polling) và giải pháp tối ưu token. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:15** | Kiểm tra trạng thái Workflow & Build toàn bộ dự án | Rà soát `workflow.md` (Nút S1 xong, Nút S2 chờ thiết kế). Thực thi `pio run` biên dịch thành công 100%. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:20** | Triển khai Nút S2 & Cập nhật Đặc tả Ý tưởng 8 Nút | Triển khai `page2.cpp` giảm tốc độ hệ thống $-10\%$. Cập nhật Bản đặc tả ý tưởng toàn diện cho 8 nút $S_1 \rightarrow S_8$ trong `workflow.md`. Biên dịch thử `pio run` thành công 100% (4.03s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:27** | Lập trình hoàn thiện toàn bộ 8 Nút Bấm ($S_1 \rightarrow S_8$) | Lập trình chi tiết từ `page1.cpp` đến `page8.cpp` (S1: Tăng tốc, S2: Giảm tốc, S3: Góc Home 90°, S4: Góc 0°, S5: Góc 180°, S6/S7: Dự phòng, S8: Menu System). Biên dịch `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:30** | Cập nhật Page 3: Set Home $90^\circ$ theo đặc tả mới | Đã sửa `page3.cpp`: Đưa Servo về $90^\circ$, dừng sweep, hiển thị `HOME  90`, bật 2 LED giữa (4 & 5). Biên dịch thử `pio run` thành công 100% (6.16s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:35** | Cập nhật Page 4: Set Góc $0^\circ$ theo đặc tả mới | Đã sửa `page4.cpp`: Đưa Servo về $0^\circ$, dừng sweep, hiển thị `POS    0`, bật duy nhất LED 1 bên trái. Biên dịch thử `pio run` thành công 100% (6.29s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-24 17:45** | Cập nhật Page 5: Set Góc $180^\circ$ theo đặc tả mới | Đã sửa `page5.cpp`: Đưa Servo về $180^\circ$, dừng sweep, hiển thị `POS  180`, bật duy nhất LED 8 bên phải. Biên dịch thử `pio run` thành công 100% (6.31s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 00:18** | Đặt trạng thái dự phòng cho Nút S6 và Nút S7 | Cập nhật `page6.cpp` và `page7.cpp` hiển thị `RES    6`, `RES    7` để trống dự phòng nâng cấp sau. Biên dịch `pio run` thành công 100%. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 00:35** | Chốt đặc tả Hệ thống Menu Đa cấp & Bàn phím số ảo cho Page 8 | Thiết kế Menu Root 8-x, Menu 8-1 (Mode MAN/AUTO), Menu 8-2 (Motor 1-4), Menu 8-3 (Pulse Keypad 2 Bank 0-9). Cập nhật `workflow.md`. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 01:10** | Triển khai Quy chuẩn Tương tác Hai bước (HMI 2-step) | Cập nhật `page_manager.cpp` và `page8.cpp` cơ chế 2 bước (Lần 1 nhấp nháy 300ms/200ms, Lần 2 xác nhận thực thi, Timeout 5s khôi phục). Biên dịch `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 01:37** | Triển khai Dịch vụ Nạp Firmware Wi-Fi OTA (Menu 8-4) | Tạo `ota_manager.h/.cpp` (Wi-Fi SoftAP `ESP32S3_TM1638_OTA` + ArduinoOTA Server), hiển thị % tiến trình `OTA 045%` & Bar graph 8 LED. Tích hợp Menu 8-4 Page 8. Biên dịch `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 01:50** | Sửa toàn bộ 14 lỗi Code Review (CR-01 $\rightarrow$ CR-14) | Loại bỏ 6x `delay(1000)` blocking bằng `MENU_STATE_FEEDBACK` non-blocking 1s, sửa chuỗi `"OTA-REDY"` 8 ký tự, khử rung phím `millis()` 150ms, thay `String` bằng `char pulseBuffer[7]`. Biên dịch `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 01:56** | Quét Bug toàn diện `/find-bugs` & Tối ưu Bank 2 Keypad | Bổ sung phím Xóa (Phím 7) và Đổi Bank (Phím 6/8) cho Bank 2 Bàn phím số ảo Menu 8-3. Biên dịch `pio run` thành công (10.52s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 02:02** | Tối ưu LED nhấp nháy cho Nút S4 (Set Góc $0^\circ$) | Cập nhật `setBlinkLEDs()` trong `page_manager.cpp` nhấp nháy chính xác duy nhất LED 1 khi chọn S4. Biên dịch `pio run` thành công (9.16s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 02:10** | Tối ưu Toàn diện các Lỗi Nâng cao Review Pass 2 & Pass 3 | Sửa race condition phím trong `main.cpp` (NR-01), chặn phím phản hồi (NR-02), khôi phục LED Motor sau FEEDBACK (NR-03), thêm Timeout 30s cho các Sub-menu (NR-04), căn trái bàn phím ảo (NR-05), chuyển callback `onEnd` OTA sang non-blocking 900ms LED (NR3-01). Cập nhật cây thư mục và Work Log `readme.md`. Biên dịch `pio run` THÀNH CÔNG (11.73s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 02:14** | Tối ưu Pass 4 Review & Khôi phục Ngữ cảnh HMI Chính xác | Sửa khôi phục LED Motor theo ngữ cảnh (NR4-02), đồng bộ Phím 8 làm nút OK trên Bank 2 Keypad (NR4-03), tối ưu thứ tự `otaManager_loop()` (NR4-05), khôi phục hiển thị màn hình chính theo đúng ngữ cảnh `SPD`/`HOME`/`POS` (NR4-06). Cập nhật `workflow.md` & `readme.md`. Biên dịch `pio run` THÀNH CÔNG (9.73s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 02:29** | Xử lý Lỗi Nạp Code & Nạp Firmware lên ESP32-S3 | Phát hiện `pio run --target upload` tự động không nhận dạng đúng cổng Serial. Đã bổ sung `upload_port = COM10` vào `platformio.ini`. Thực thi nạp firmware trực tiếp lên cổng **COM10** thành công 100% (763KB flashed, Hard reset via RTS). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 10:10** | Triển khai Nút S7 Bật/Tắt Nguồn Hệ Thống (Standby Toggle) | Lập trình `page7.cpp` & `page_manager.cpp` chế độ Standby: Tắt toàn bộ LED/màn hình 7 đoạn, ngắt xung Servo (`detach`), khóa bàn phím S1-S6/S8 khi OFF; thức dậy 1 chạm S7 (`attach`), hiển thị tĩnh `PWR   ON` (1s) rồi khôi phục màn hình chính. Biên dịch `pio run` THÀNH CÔNG (4.24s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 10:30** | Triển khai Nút S1 (Quay Trái $-5^\circ$) & Nút S2 (Quay Phải $+5^\circ$) | Lập trình `page1.cpp` & `page2.cpp` cơ chế 1 bước tức thì (Direct Action): S1 quay trái $-5^\circ$, S2 quay phải $+5^\circ$, cập nhật góc Servo & hiển thị `POS xxx`, bật duy nhất LED chỉ thị hướng (LED 1 cho Trái, LED 2 cho Phải). Biên dịch `pio run` THÀNH CÔNG (4.29s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 10:40** | Triển khai Hệ thống Điều khiển Đa Động cơ (4x Servo SG90) | Lập trình hỗ trợ độc lập 4 động cơ Servo SG90 (GPIO 7, 8, 9, 10). Cập nhật `main.cpp`, `pinout.h`, `page_common.h`, `page1.cpp` -> `page5.cpp`, `page7.cpp`, `page8.cpp`, `ota_manager.cpp`. Các nút S1-S5 điều khiển Motor đang chọn (`selectedMotor` 1..4), hiển thị `Mx  xxx` và sáng LED 1..4 chỉ thị. Biên dịch `pio run` THÀNH CÔNG (10.58s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 10:45** | Triển khai Bàn Phím Số Ảo Nhập Góc Trực Tiếp 0-180° (Menu 8-3) | Lập trình `page8.cpp` bàn phím số ảo 2 Bank với tiền tố `A1   xxx` (Bank 1: 0-4) & `A2   xxx` (Bank 2: 5-9), kiểm tra giới hạn $0 \le \text{Góc} \le 180$: hợp lệ quay ngay `SET  xxx` & về Root, vượt $180^\circ$ báo `ERR  180` & xóa đệm. Biên dịch `pio run` THÀNH CÔNG (11.69s). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-25 16:35** | Khắc phục Toàn diện 11 Điểm theo Báo cáo `claude_review.md` (F1 -> F11) | Sửa F1 (`setRebootOnSuccess(false)` cho hiệu ứng kết thúc OTA 900ms), F2+F4+F10 (bộ lọc khử rung stable $\ge 30\text{ms}$ + bắt cạnh Rising Edge theo bit loại bỏ triệt để dội phím lúc nhả), F3 (ngắt Wi-Fi AP/OTA khi Standby tiết kiệm điện), F5 (tự khôi phục sau lỗi OTA 2s), F6 (chuỗi hiển thị 8 ký tự), F7 (hoàn thiện chế độ `MODE_AUTO` tự động sweep góc & khóa phím thủ công `LOCK-AUT`, dọn biến chết), F8 (chuẩn hóa `MENU_STATE_ANGLE_KEYPAD`), F9 (gộp xử lý bàn phím ảo 2 Bank, bỏ cast thừa), F10 (chặn ghi display OTA lặp lại), F11 (tách môi trường USB/OTA trong `platformio.ini`, kiểm tra mã trả về `softAP`/`attach`). Biên dịch sạch 0W/0E. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-26 15:10** | Tạo tài liệu thông số kỹ thuật Servo RDS51150 (`thietbi.md`) & Đồng bộ mã nguồn | Tạo mới file `thietbi.md` ghi nhận toàn bộ thông số kỹ thuật Động cơ Servo tải nặng RDS51150 (150kg.cm, 10V-12.6V, 500-2500us, bánh răng kim loại, sơ đồ mạch nguồn ngoài 12V cách ly). Rà soát và biên dịch `pio run` thành công. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-27 11:15** | Rà soát Workflow, Khắc phục Các Điểm Bất Hợp Lý & Đồng Bộ Toàn Bộ Tài Liệu | - **Khắc phục REV7-01 (`src/page_manager.cpp`):** Bổ sung bộ đếm `lockAutDisplayTime` (1000ms) để giữ nguyên cảnh báo `LOCK-AUT` trên LED 7 đoạn trong 1 giây khi bấm S1-S5 ở chế độ AUTO, tránh bị luồng Auto Sweep ghi đè tức thì (35ms).<br>- **Khắc phục REV7-02 (`src/pages/page6.cpp`):** Loại bỏ biến tĩnh thừa `isSweeping` và dọn dẹp các hàm khởi tạo/dừng rỗng.<br>- **Khắc phục REV7-03 & Đồng bộ (`workflow.md`, `readme.md`, `rule.md`, `platformio.ini`):** Chuẩn hóa toàn bộ thông số nâng cấp 4x Servo RDS51150 (270° / 150kg.cm), IC đệm 74HC245, nguồn ngoài 12V DC, góc Home 135°, Max 270°, bàn phím số ảo 8-3 0-270°.<br>- Biên dịch `pio run` thành công 100% cho cả 2 môi trường USB & OTA (0 Error, 0 Warning). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-27 12:30** | Lập Trình & Triển Khai Toàn Diện Ứng Dụng Python GUI Desktop App & Bộ Phân Tích Lệnh Command Parser (v6.0) | - **Lập trình Firmware (`include/cmd_parser.h`, `src/cmd_parser.cpp`, `src/main.cpp`):** Tích hợp Command Parser non-blocking hỗ trợ nhận lệnh `SET:<motor>:<angle>`, `ALL:<a1>,<a2>,<a3>,<a4>`, `ESTOP`, `MODE:<MAN\|AUTO>`, `GET` qua cả 2 kênh USB Serial & Wi-Fi TCP Socket (Port 8080); phát sóng Telemetry 2 chiều tự động.<br>- **Lập trình Python GUI (`gui_python/`):** Xây dựng `comm_manager.py` (Đa luồng Serial/Wi-Fi, Rate Limiting 28Hz, Auto-reconnect), `sequencer_manager.py` (Lập trình chuỗi Keyframes, Play/Loop/Stop, JSON Import/Export), `app_gui.py` (Giao diện CustomTkinter 1150x780, Dark/Light mode, 4 Motor Cards với Slider $0-270^\circ$, Master All, Live Console).<br>- **Tạo Preset Mẫu (`gui_python/presets/default_pose.json`):** Kịch bản mẫu Pick & Place 4 bước.<br>- **Kiểm thử & Biên dịch:** Python syntax check đạt 100% PASS, `pio run` đạt **SUCCESS** cho cả 2 môi trường USB & OTA. | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-27 13:25** | Khắc Phục Toàn Diện 11 Điểm Code Review Pass 8 & Tối Ưu Hóa Bộ Nhớ Zero-Heap (v6.1) | - **Loại bỏ phân mảnh Heap (REV8-01):** Thay thế `String` bằng `char[]` tĩnh trong `cmd_parser.cpp`, xử lý lệnh bằng con trỏ C-string và `snprintf` zero allocation.<br>- **Băng thông & Telemetry (REV8-03, REV8-07):** Giới hạn tốc độ phát Telemetry 10Hz, ngắt log Serial khi Auto Sweep (`silent = true`).<br>- **Tính đúng đắn & an toàn (REV8-04, REV8-06, REV8-09, REV8-10):** Khóa lệnh MODE khi Standby, bổ sung `setPeriodHertz(50)` khi Wakeup, từ chối kết nối TCP thứ 2 (`ERR:BUSY`), reset mượt mà chu kỳ Auto Sweep.<br>- **Tối ưu mã nguồn (REV8-05, REV8-08, REV8-13):** Trích xuất hàm tiện ích `setMotorLED()`, chuẩn hóa nhãn 0-270°, xóa include thừa.<br>- **Biên dịch kiểm thử:** `pio run` đạt **SUCCESS** 100% cho cả 2 môi trường USB & OTA (RAM: 15.2%, Flash: 11.8%). | ✅ ĐÃ HOÀN THÀNH |
| **2026-08-27 15:15** | Khắc Phục Triệt Để Toàn Diện Các Vấn Đề từ Codex Review (v6.3) | - **An toàn E-Stop Latching (SW-01):** Tách biệt E-Stop khỏi Standby, bổ sung cờ `isEStopLatched`, hàm `triggerEStop()` ngắt toàn bộ xung servo, bật 8 LED báo động và khóa tuyệt đối mọi lệnh vận hành (`ERR:ESTOP_LATCHED`). Chỉ mở lại khi bấm S7 trên HMI hoặc gửi lệnh `RESET_ESTOP`.<br>- **Khử xung động cơ khi nạp OTA (SW-04):** Khi `onStart` nạp firmware qua Wi-Fi, ngắt xung `servos[i].detach()` thay vì ép về Home 135° để đảm bảo an toàn cơ cấu cơ khí.<br>- **AUTO Interlock (SW-05):** Khóa toàn bộ các lệnh can thiệp góc từ PC (`SET`, `ALL`, `STEP`, `SETGROUP`) khi hệ thống đang ở chế độ `MODE_AUTO` và phản hồi `ERR:AUTO_LOCKED`.<br>- **Strict C-String Parser & Overflow (SW-09 -> SW-12):** Dùng `strtol()` kiểm tra số nghiêm ngặt, validate dải góc $0 \le \text{angle} \le 270$ trước khi thực thi; kiểm tra strict `MODE:AUTO` / `MODE:MAN`; bổ sung bộ đệm chống tràn `ERR:COMMAND_TOO_LONG`.<br>- **Thread-Safe Tkinter Python GUI (SW-16 -> SW-20):** Worker threads đẩy sự kiện vào `rx_queue`, luồng chính Tkinter đọc định kỳ qua `_ui_poll_loop()`; sửa lỗi worker tự join chính mình; bổ sung lệnh firmware `SETGROUP:<angle>` tránh rớt lệnh khi chỉnh nhóm; gắn sự kiện `<ButtonRelease-1>` trên Slider gửi góc dừng cuối cùng tức thì (`immediate=True`).<br>- **Bộ định thời Sequencer (SW-22):** Chuyển sang dùng `time.monotonic()` deadline loop triệt tiêu hoàn toàn tích lũy sai số thời gian.<br>- **Biên dịch & Kiểm thử:** `python -m py_compile` đạt 100% PASS, `pio run` đạt **SUCCESS** 100% cho cả 2 môi trường USB và OTA (RAM: 15.2%, Flash: 11.8%). | ✅ ĐÃ HOÀN THÀNH |






