# 🚀 Dự án: ESP32-S3 N16R8 + TM1638 (LED & KEY) + SG90 Servo

Dự án PlatformIO điều khiển động cơ **Servo SG90** và hiển thị thông số trên module **TM1638** (gồm 8 LED 7 đoạn, 8 LED đơn và 8 nút nhấn) sử dụng vi điều khiển **ESP32-S3 N16R8**.

---

## 📌 1. Cấu hình phần cứng & Sơ đồ đấu nối

### 1.1. Bảng nối chân (Pinout Mapping)

| Thiết bị | Chân thiết bị | Chân ESP32-S3 N16R8 | Chức năng |
| :--- | :--- | :--- | :--- |
| **TM1638** | `VCC` | `5V / VIN` | Cấp nguồn 5V |
| | `GND` | `GND` | Nối mass chung |
| | `STB` | `GPIO 4` | Strobe (Chip Select) |
| | `CLK` | `GPIO 5` | Clock |
| | `DIO` | `GPIO 6` | Data Input / Output |
| **Servo SG90 #1 (Motor 1)** | `PWM (Cam/Vàng)` | `GPIO 7` | Tín hiệu xung điều khiển Motor 1 ($0^\circ - 180^\circ$) |
| **Servo SG90 #2 (Motor 2)** | `PWM (Cam/Vàng)` | `GPIO 8` | Tín hiệu xung điều khiển Motor 2 ($0^\circ - 180^\circ$) |
| **Servo SG90 #3 (Motor 3)** | `PWM (Cam/Vàng)` | `GPIO 9` | Tín hiệu xung điều khiển Motor 3 ($0^\circ - 180^\circ$) |
| **Servo SG90 #4 (Motor 4)** | `PWM (Cam/Vàng)` | `GPIO 10` | Tín hiệu xung điều khiển Motor 4 ($0^\circ - 180^\circ$) |
| **Nguồn Động cơ 1-4** | `VCC (Đỏ)` / `GND` | `5V / GND` | Cấp nguồn 5V DC (> 2A) riêng cho 4 Servo |

> ⚠️ **Chú ý:** ESP32-S3 N16R8 sử dụng Octal SPI Flash & PSRAM chiếm các chân **GPIO 26 -> GPIO 37**. Không cắm vào các chân này.

---

## 📂 2. Cấu trúc thư mục dự án

```
esp32s3_tm1638/
├── include/                 # Thư mục chứa các file header (.h)
│   ├── ota_manager.h        # Khai báo module nạp firmware qua Wi-Fi OTA
│   ├── page_manager.h       # Khai báo hệ thống điều phối 8 Page
│   ├── pinout.h             # Bảng định nghĩa chân kết nối phần cứng
│   └── pages/               # Header cho từng trang (page1.h -> page8.h, page_common.h)
├── src/                     # Mã nguồn C++ chính (.cpp)
│   ├── main.cpp             # Vòng lặp chính, khởi tạo & đọc phím non-blocking
│   ├── ota_manager.cpp      # Quản lý Wi-Fi SoftAP & Server ArduinoOTA
│   ├── page_manager.cpp     # Điều phối máy trạng thái HMI 2 bước & LED chỉ thị
│   └── pages/               # Mã nguồn xử lý riêng cho 8 trang (page1.cpp -> page8.cpp)
├── platformio.ini           # Cấu hình PlatformIO & nạp thư viện tự động
├── pinout.md                # Tài liệu quản lý sơ đồ cắm dây chi tiết
├── rule.md                  # Quy định an toàn phần cứng & nhật ký phiên bản
├── workflow.md              # Bản đặc tả ý tưởng toàn diện & kết quả Code Review
└── readme.md                # Tài liệu hướng dẫn sử dụng & tổng quan dự án
```

---

## 🛠️ 3. Thư viện sử dụng

Dự án tự động tải các thư viện qua `platformio.ini`:
1. **`TM1638plus`** (Gavin Lyons): Hỗ trợ giao tiếp nhanh với IC TM1638, hiển thị chuỗi ký tự, số nguyên, số hex và đọc ma trận 8 phím bấm.
2. **`ESP32Servo`** (Kevin Harrington): Thư viện điều khiển Servo chuẩn xác bằng phần cứng PWM (LEDC) của dòng chip ESP32/ESP32-S3.

---

## 💻 4. Hướng dẫn sử dụng & Nạp chương trình

1. Mở dự án `d:\Data_workspace_V94\esp32s3_tm1638` bằng **VS Code** (đã cài extension PlatformIO).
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

---

## 🎯 5. Kịch bản điều khiển & Hệ thống HMI 2 bước

- **Khởi động:** Hiển thị dòng chữ `PAGE-SYS`, 4 Servo quay về góc `90°`, LED 7 đoạn hiển thị tĩnh `M1   90`, sáng LED 1 chỉ thị Motor 1.
- **Quy chuẩn Tương tác 2 bước (Chống bấm nhầm):**
  - **Lần bấm 1 (Select):** LED 7 đoạn nhấp nháy tên chức năng (300ms Sáng / 200ms Tắt), LED đơn chỉ thị tương ứng nhấp nháy đồng bộ.
  - **Lần bấm 2 (Confirm):** Nhấn lại phím đó trong 5s để xác nhận thực thi chức năng và hiển thị tĩnh. Sau 5s không nhấn sẽ tự động hủy về trạng thái tĩnh ban đầu.
- **Quy tắc điều khiển Đa Động cơ:** Mọi thao tác từ nút S1 $\rightarrow$ S5 áp dụng cho **Động cơ đang được chọn (`selectedMotor` = 1..4)** trong Menu 8-2. Hiển thị mã Motor: `Mx  xxx` và sáng LED 1 $\rightarrow$ 4 tương ứng.
- **Chức năng 8 nút bấm:**
  - **S1:** Tinh chỉnh quay Trái $-5^\circ$ của Motor đang chọn (1 bước tức thì Direct Action): `motorAngles[selectedMotor-1] -= 5`, hiển thị `Mx  xxx` (Sáng LED chỉ thị Motor).
  - **S2:** Tinh chỉnh quay Phải $+5^\circ$ của Motor đang chọn (1 bước tức thì Direct Action): `motorAngles[selectedMotor-1] += 5`, hiển thị `Mx  xxx` (Sáng LED chỉ thị Motor).
  - **S3:** Về vị trí Home 90° của Motor đang chọn `SET  HOM` $\rightarrow$ `Mx   90` (Sáng LED chỉ thị Motor).
  - **S4:** Đưa về góc cực trái 0° của Motor đang chọn `SET    0` $\rightarrow$ `Mx    0` (Sáng LED chỉ thị Motor).
  - **S5:** Đưa về góc cực phải 180° của Motor đang chọn `SET  180` $\rightarrow$ `Mx  180` (Sáng LED chỉ thị Motor).
  - **S6:** Dự phòng mở rộng (`RES    6`).
  - **S7:** Bật / Tắt Nguồn Hệ Thống (Power Standby Toggle):
    - **Tắt Nguồn (2 bước):** Lần 1 nhấp nháy `PWR  OFF` $\rightarrow$ Lần 2 xác nhận vào **Standby**: Tắt toàn bộ màn hình 7 đoạn & 8 LED, ngắt xung Servo (`detach`), khóa bàn phím S1-S6/S8.
    - **Bật Nguồn (1 chạm):** Nhấn 1 lần S7 khi đang Standby: Thức dậy tức thì, khởi tạo lại xung Servo (`attach`), hiển thị tĩnh `PWR   ON` (1s) rồi khôi phục màn hình chính.
  - **S8:** Hệ thống Menu đa cấp & Bàn phím số ảo (`MENU-ROT` $\rightarrow$ `SEL  1-8`):
    - **8-1:** Chọn chế độ MAN / AUTO (`MOD-MANU`, `MOD-AUTO`).
    - **8-2:** Chọn Động cơ 1 $\rightarrow$ 4 (`MTR 1 OK` ... `MTR 4 OK`, bị khóa `LOCK-AUT` khi đang ở Auto).
    - **8-3:** Bàn phím số ảo 2 Bank nhập góc trực tiếp 0-180° (`A1   xxx` / `A2   xxx` $\rightarrow$ `SET  xxx` / `ERR  180`).
    - **8-4:** Dịch vụ nạp code không dây OTA Wi-Fi SoftAP (`ESP32S3_TM1638_OTA` / `12345678`), báo tiến trình `OTA 045%` & Bar graph 8 LED.
    - **8-8:** Thoát Menu quay về Màn hình chính (`EXIT-MNU`).

---

## 📝 6. Nhật ký công việc & Tiến độ phát triển (Work Log & Progress)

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






