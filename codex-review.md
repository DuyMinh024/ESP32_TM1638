# CODEX REVIEW — ESP32-S3 + TM1638 + 4× RDS51150 + Python GUI

**Project:** `esp32_tm1638_rds51150`  
**Mục tiêu tài liệu:** Tổng hợp các thay đổi đã tối ưu, các lỗ hổng/lỗi còn tồn tại ở phần mềm và phần cứng, mức độ ảnh hưởng và phương án xử lý đề xuất.  
**Phạm vi review:** firmware ESP32-S3, TM1638 HMI, OTA, Serial/TCP command parser, 4 servo RDS51150, Python GUI và Motion Sequencer.

> **Lưu ý:** Một số mục phần cứng dưới đây là đánh giá kỹ thuật từ sơ đồ/tài liệu của project. Các giá trị dòng tải thực tế, nhiễu nguồn, logic-level và hành vi servo dưới tải vẫn cần xác minh bằng datasheet đúng phiên bản linh kiện và đo thực nghiệm trên mạch thật.

---

# 1. KẾT LUẬN NHANH

Firmware hiện tại đã được tối ưu khá tốt về cấu trúc, độ phản hồi và tài nguyên. Những cải tiến nổi bật đã có gồm:

- Debounce phím theo trạng thái ổn định, không còn debounce kiểu delay đơn giản.
- Quét TM1638 theo chu kỳ 15 ms thay vì đọc liên tục mỗi vòng `loop()`.
- Bắt cạnh nhấn mới bằng bitmask/rising edge.
- Command parser dùng buffer tĩnh và C-string, hạn chế phân mảnh heap.
- Có rate-limit cho telemetry nền.
- Có kiểm tra kết quả `WiFi.softAP()` và `Servo.attach()`.
- Standby đã tắt OTA/Wi-Fi.
- OTA đã tắt auto-reboot mặc định để chạy được hiệu ứng kết thúc OTA.
- OTA chỉ cập nhật màn hình khi phần trăm thay đổi.
- OTA error có timer tự khôi phục hiển thị.
- Đã hỗ trợ 4 servo RDS51150 270°, 500–2500 µs.
- Đã có multi-motor selection bằng bitmask.
- Đã có Serial + TCP và từ chối TCP client thứ hai.
- Đã có GUI Python, group control và motion sequencer.

Tuy nhiên các vấn đề nghiêm trọng nhất còn lại không nằm ở tốc độ CPU/RAM mà nằm ở:

1. **Kiến trúc E-Stop/Standby chưa fail-safe.**
2. **Servo tự chạy về 135° khi boot và khi OTA.**
3. **Không có feedback vị trí thực của servo.**
4. **GUI Python còn lỗi thread-safety.**
5. **Command từ PC có thể phá interlock của AUTO.**
6. **Nguồn và level logic phần cứng cần được kiểm chứng lại cho 4 servo tải lớn.**
7. **Không có communication watchdog/control ownership.**

---

# 2. CÁC TỐI ƯU ĐÃ THỰC HIỆN ĐƯỢC

## 2.1. Phần mềm firmware ESP32

### OPT-SW-01 — Debounce phím đã được thiết kế lại

**Trạng thái:** ✅ ĐÃ TỐI ƯU

Code hiện tại dùng:

```cpp
static const unsigned long SCAN_INTERVAL_MS = 15;
static const unsigned long DEBOUNCE_STABLE_MS = 30;
```

và xác nhận trạng thái chỉ khi tín hiệu giữ ổn định đủ thời gian.

### Hiệu quả

- Giảm nhấn ma do dội tiếp điểm.
- Tránh cơ chế delay blocking.
- Độ trễ người dùng vẫn thấp, khoảng vài chục ms.

---

### OPT-SW-02 — Đã bắt cạnh nhấn mới theo bit

**Trạng thái:** ✅ ĐÃ TỐI ƯU

```cpp
uint8_t newlyPressed = rawButtons & ~stableButtonState;
```

### Hiệu quả

- Không xử lý lại phím đang giữ.
- Giảm khả năng kích hoạt nhầm khi trạng thái nhiều phím thay đổi.
- Logic phù hợp hơn với HMI nhiều nút.

---

### OPT-SW-03 — Giảm tải giao tiếp TM1638

**Trạng thái:** ✅ ĐÃ TỐI ƯU MỘT PHẦN

TM1638 hiện chỉ được quét mỗi 15 ms, thay vì gọi `readButtons()` liên tục hàng nghìn lần/giây.

### Còn có thể tối ưu

`setMotorLED(0)` vẫn có thể bị gọi nhiều lần trong AUTO dù selection không thay đổi.

**Khuyến nghị:** chỉ refresh LED khi `selectedMotorMask` thay đổi hoặc trạng thái HMI thay đổi.

---

### OPT-SW-04 — Command parser hạn chế fragmentation heap

**Trạng thái:** ✅ TỐT

Firmware dùng:

```cpp
static char serialBuffer[129];
static char tcpBuffer[129];
```

và các hàm:

```cpp
snprintf()
strncmp()
strchr()
atoi()
```

thay vì tạo nhiều `String` runtime.

### Hiệu quả

- RAM ổn định hơn khi chạy dài ngày.
- Giảm nguy cơ heap fragmentation.
- Dễ dự đoán bộ nhớ sử dụng.

---

### OPT-SW-05 — Multi-motor selection bằng bitmask

**Trạng thái:** ✅ TỐT

```cpp
uint8_t selectedMotorMask;
```

Ví dụ:

```text
0001 = M1
0011 = M1 + M2
0101 = M1 + M3
1111 = M1 + M2 + M3 + M4
```

### Hiệu quả

- Tốn rất ít RAM.
- Logic group đơn giản.
- Dễ mở rộng lệnh `STEP`, `HOME`, `SET GROUP`.

---

### OPT-SW-06 — Servo RDS51150 đã được chuẩn hóa dải góc/xung

**Trạng thái:** ✅ ĐÃ NÂNG CẤP

```cpp
servos[i].attach(pin, 500, 2500);
angle = constrain(angle, 0, 270);
int pulseUs = map(angle, 0, 270, 500, 2500);
```

So với cấu hình SG90 cũ, project hiện đã chuyển sang:

- 0–270°.
- Home 135°.
- 500–2500 µs.
- 4 servo độc lập.

---

### OPT-SW-07 — Kiểm tra lỗi khi attach servo

**Trạng thái:** ✅ ĐÃ TỐI ƯU

```cpp
int attachResult = servos[i].attach(...);
if (attachResult < 0) {
    ...
}
```

Điểm này giúp phát hiện sớm lỗi tài nguyên PWM/GPIO.

---

### OPT-SW-08 — Standby đã tắt OTA/Wi-Fi

**Trạng thái:** ✅ ĐÃ SỬA

Trong `page7_execute()` hiện có:

```cpp
if (otaManager_isServiceActive()) {
    otaManager_stop();
}
```

Điều này đã khắc phục tình trạng Wi-Fi/OTA vẫn chạy khi hệ thống ở Standby.

---

### OPT-SW-09 — OTA không còn reboot trước khi hiệu ứng kết thúc chạy xong

**Trạng thái:** ✅ ĐÃ SỬA

```cpp
ArduinoOTA.setRebootOnSuccess(false);
```

Sau đó firmware tự quản lý:

```text
OTA OK
→ LED blink 900 ms
→ ESP.restart()
```

---

### OPT-SW-10 — OTA progress đã giảm I/O thừa

**Trạng thái:** ✅ ĐÃ TỐI ƯU

```cpp
if (percent != lastProgressPercent) {
    ...
}
```

Chỉ cập nhật TM1638 khi % thay đổi.

---

### OPT-SW-11 — OTA error có auto-recovery

**Trạng thái:** ✅ ĐÃ SỬA

Sau lỗi OTA, màn hình không còn bắt buộc bị giữ ở `OTA ERR` vô hạn mà có timer phục hồi sau 2 giây.

---

### OPT-SW-12 — Đã kiểm tra kết quả tạo Wi-Fi AP

**Trạng thái:** ✅ ĐÃ TỐI ƯU

```cpp
bool apSuccess = WiFi.softAP(...);
if (!apSuccess) {
    ...
    return;
}
```

---

### OPT-SW-13 — TCP chỉ cho phép một client điều khiển

**Trạng thái:** ✅ TỐT

Client thứ hai được trả:

```text
ERR:BUSY
```

Điều này giảm xung đột giữa hai GUI Wi-Fi.

**Tuy nhiên:** USB Serial vẫn có thể điều khiển đồng thời với TCP, vì vậy control ownership tổng thể vẫn chưa được giải quyết.

---

### OPT-SW-14 — Có telemetry change detection + heartbeat

**Trạng thái:** ✅ TỐT MỘT PHẦN

Firmware:

- phát telemetry khi trạng thái thay đổi;
- giới hạn telemetry nền khoảng 100 ms;
- heartbeat khoảng 2 giây.

Điều này hợp lý cho GUI realtime mà không tạo quá nhiều traffic.

---

## 2.2. Phần cứng đã được cải tiến

### OPT-HW-01 — Đã quy hoạch 4 GPIO servo riêng

**Trạng thái:** ✅ ĐÃ TỐI ƯU

```text
GPIO7  → Servo 1
GPIO8  → Servo 2
GPIO9  → Servo 3
GPIO10 → Servo 4
```

Project cũng đã tránh nhóm GPIO được tài liệu nội bộ đánh dấu không nên sử dụng.

---

### OPT-HW-02 — Đã tách nguồn servo khỏi USB ESP32

**Trạng thái:** ✅ ĐÚNG HƯỚNG

Tài liệu project đã quy định servo dùng nguồn ngoài khoảng 12 V và bắt buộc common GND.

Đây là bước bắt buộc khi chuyển từ SG90 sang RDS51150.

---

### OPT-HW-03 — Đã bổ sung IC buffer tín hiệu servo

**Trạng thái:** ✅ CÓ CẢI TIẾN, ⚠️ NHƯNG CẦN KIỂM CHỨNG LẠI LOẠI IC

Dự án đã thêm `74HC245` giữa ESP32 và servo thay vì đưa GPIO trực tiếp ra dây tín hiệu servo.

Ưu điểm về kiến trúc:

- cách ly tải điện dung trên dây tín hiệu khỏi GPIO;
- tạo tầng đệm;
- tổ chức 4 kênh gọn hơn.

Tuy nhiên loại **74HC245 chạy 5 V** cần được kiểm tra lại về ngưỡng logic đầu vào 3.3 V. Phần này được ghi chi tiết tại HW-02 bên dưới.

---

# 3. LỖ HỔNG / LỖI PHẦN MỀM CÒN TỒN TẠI

# SW-01 — `ESTOP` hiện thực chất chỉ là Standby

**Mức:** 🔴 CRITICAL  
**Vị trí:** `cmd_parser.cpp`, `page7.cpp`

Hiện tại:

```text
ESTOP
→ page7_execute()
→ servo.detach()
```

Firmware chỉ dừng phát PWM.

Nó chưa có:

- trạng thái `ESTOP_LATCHED`;
- khóa cứng command điều khiển;
- yêu cầu reset E-Stop;
- cắt nguồn servo vật lý.

Nghiêm trọng hơn, các lệnh:

```text
SET
ALL
STEP
```

hiện có thể gọi:

```cpp
page7_wakeup();
```

Do đó trình tự sau là có thể xảy ra:

```text
ESTOP
→ Standby
→ SET:1:100
→ Wakeup
→ Servo hoạt động lại
```

## Phương pháp xử lý

Tách `Standby` và `Emergency Stop` thành hai trạng thái khác nhau:

```cpp
enum SystemSafetyState {
    STATE_DISARMED,
    STATE_ARMED,
    STATE_STANDBY,
    STATE_ESTOP_LATCHED
};
```

Khi `STATE_ESTOP_LATCHED`:

```text
SET      → ERR:ESTOP
ALL      → ERR:ESTOP
STEP     → ERR:ESTOP
AUTO     → ERR:ESTOP
WAKE     → ERR:ESTOP
```

Chỉ cho phép:

```text
RESET_ESTOP
```

sau khi điều kiện an toàn vật lý được xác nhận.

**Tốt nhất:** E-Stop phần cứng phải cắt nguồn động lực độc lập với ESP32.

---

# SW-02 — Servo tự chạy về 135° ngay khi boot

**Mức:** 🔴 CRITICAL  
**Vị trí:** `main.cpp`

Trong `setup()`:

```cpp
servos[i].attach(...);
setMotorAngle(i + 1, 135);
```

Có nghĩa sau reset/mất điện/brownout, hệ thống có thể ra lệnh cả 4 servo chạy về Home ngay lập tức.

Với cơ cấu tải lớn, hành vi này có thể gây chuyển động ngoài ý muốn.

## Phương pháp xử lý

Thiết kế boot state:

```text
BOOT
→ SELF TEST
→ DISARMED
→ chờ người dùng ARM
→ mới enable PWM
```

Không tự di chuyển servo trong quá trình khởi động.

Có thể thêm command:

```text
ARM
DISARM
```

và một GPIO `SERVO_ENABLE` điều khiển tầng output-enable phần cứng.

---

# SW-03 — Wakeup có thể làm servo giật về góc cũ

**Mức:** 🟠 HIGH  
**Vị trí:** `page7.cpp`

Khi Standby, servo bị `detach()` nhưng firmware vẫn giữ `motorAngles[]`.

Nếu cơ cấu bị tải hoặc người dùng di chuyển servo trong lúc Standby, góc cơ khí thực tế có thể khác giá trị `motorAngles[]`.

Khi Wakeup:

```cpp
servos[i].attach(...);
setMotorAngle(i + 1, motorAngles[i]);
```

servo sẽ cố quay về command cũ.

## Phương pháp xử lý

### Phương án tốt nhất

Có encoder/feedback thực và đồng bộ vị trí trước khi enable lực.

### Nếu chưa có feedback

- không gọi `setMotorAngle()` ngay khi wake;
- vào `DISARMED`;
- yêu cầu người dùng bấm ARM/Home có xác nhận;
- dùng ramp tốc độ thay vì step trực tiếp.

---

# SW-04 — OTA start tự chạy cả 4 servo về 135°

**Mức:** 🟠 HIGH  
**Vị trí:** `ota_manager.cpp`

Trong `ArduinoOTA.onStart()`:

```cpp
for (uint8_t i = 1; i <= 4; i++) {
    setMotorAngle(i, 135);
}
```

Một thao tác bảo trì firmware không nên tự tạo chuyển động cơ khí mạnh nếu không thật sự cần thiết.

## Phương pháp xử lý

Khi OTA bắt đầu:

```text
Disable AUTO
→ khóa command motion
→ disable output PWM / output-enable
→ OTA
```

Không tự HOME servo.

---

# SW-05 — AUTO khóa phím HMI nhưng chưa khóa command từ PC

**Mức:** 🟠 HIGH  
**Vị trí:** `page_manager.cpp`, `cmd_parser.cpp`

HMI local đã có logic khóa S1–S5 trong AUTO.

Nhưng command parser vẫn chấp nhận:

```text
SET
ALL
SEL
STEP
```

trong khi `currentMode == MODE_AUTO`.

Hậu quả:

```text
AUTO đang sweep
→ GUI gửi SET
→ servo đổi góc
→ vòng AUTO ghi đè lại ngay sau đó
```

Tạo xung đột điều khiển và hành vi khó dự đoán.

## Phương pháp xử lý

Ở đầu các command motion:

```cpp
if (currentMode == MODE_AUTO) {
    sendAck("ERR:AUTO_LOCK", fromWifi);
    return;
}
```

Hoặc định nghĩa rõ command nào được phép override AUTO và phải có `STOP_AUTO` trước.

---

# SW-06 — Không có Control Ownership

**Mức:** 🟠 HIGH

Hiện hệ thống có ít nhất ba nguồn lệnh:

```text
TM1638 local HMI
USB Serial
Wi-Fi TCP
```

TCP đã từ chối client thứ hai, nhưng USB và TCP vẫn có thể cùng điều khiển.

## Rủi ro

Lệnh cuối cùng đến trước được thực hiện, không có khái niệm controller nào đang sở hữu hệ thống.

## Phương pháp xử lý

Thêm:

```cpp
enum ControlOwner {
    OWNER_NONE,
    OWNER_LOCAL,
    OWNER_USB,
    OWNER_WIFI,
    OWNER_AUTO
};
```

Quy định ưu tiên:

```text
Hardware E-Stop
> Safety state
> Local operator
> Auto controller
> Remote controller
```

Có command lấy quyền:

```text
CLAIM_CONTROL
RELEASE_CONTROL
```

---

# SW-07 — Không có communication watchdog / dead-man timeout

**Mức:** 🟠 HIGH

Nếu PC/GUI mất kết nối trong một quá trình điều khiển, firmware chưa có policy timeout rõ ràng.

## Phương pháp xử lý

Khi remote control được active:

```text
PING/HEARTBEAT mỗi 250–500 ms
```

Nếu quá:

```text
1–2 s không có heartbeat
```

thì:

```text
REMOTE LOST
→ reject remote motion
→ safe state / stop motion
```

Không nên dùng heartbeat telemetry 2 giây hiện tại như một watchdog điều khiển vì nó là chiều ESP32 → PC, không xác nhận PC còn sống.

---

# SW-08 — Telemetry đang phản ánh góc command, không phải góc thực

**Mức:** 🟠 HIGH đối với robot tải lớn

`TELE` lấy từ:

```cpp
motorAngles[]
```

Đây chỉ là góc firmware đã ra lệnh.

Nếu servo:

- bị kẹt;
- mất nguồn;
- lệch trục;
- không đủ mô-men;
- bị giới hạn cơ khí;

GUI vẫn có thể báo đúng góc command dù cơ khí chưa đạt.

## Phương pháp xử lý

Bổ sung feedback:

- encoder tuyệt đối;
- potentiometer position feedback;
- servo có bus feedback;
- cảm biến dòng để phát hiện stall.

Telemetry nên tách:

```text
cmdAngle
actualAngle
positionError
current
fault
```

---

# SW-09 — Parser dùng `atoi()` nên dữ liệu sai có thể biến thành giá trị hợp lệ

**Mức:** 🟡 MEDIUM

Ví dụ:

```text
SET:1:abc
```

`atoi("abc")` có thể trả 0.

Servo có thể bị command về 0° thay vì báo lỗi.

## Phương pháp xử lý

Dùng `strtol()` và kiểm tra:

```cpp
char* endPtr;
long value = strtol(text, &endPtr, 10);
if (*text == '\0' || *endPtr != '\0') {
    return ERR_INVALID_NUMBER;
}
```

Kiểm tra range trước khi thực hiện.

---

# SW-10 — ACK có thể không đúng giá trị servo thực sự được constrain

**Mức:** 🟡 MEDIUM

Ví dụ:

```text
SET:1:999
```

`setMotorAngle()` constrain thành 270° nhưng ACK hiện dùng biến `angle` ban đầu:

```text
ACK:SET:1:999
```

trong khi trạng thái thực là 270°.

## Phương pháp xử lý

Validate trước:

```text
0 ≤ angle ≤ 270
```

Nếu ngoài range:

```text
ERR:ANGLE_RANGE
```

hoặc ACK phải trả giá trị đã clamp:

```text
ACK:SET:1:270
```

---

# SW-11 — MODE sai cú pháp bị mặc định thành MAN

**Mức:** 🟡 MEDIUM

Logic hiện tại tương đương:

```text
MODE:AUTO → AUTO
mọi giá trị khác → MAN
```

Ví dụ typo:

```text
MODE:AUOT
```

có thể làm hệ thống chuyển sang MAN thay vì báo lỗi.

## Phương pháp xử lý

Chỉ chấp nhận chính xác:

```text
MODE:AUTO
MODE:MAN
```

còn lại:

```text
ERR:INVALID_MODE
```

---

# SW-12 — Buffer command quá dài bị truncate nhưng không báo lỗi

**Mức:** 🟡 MEDIUM

Khi `serialLen` hoặc `tcpLen` đạt giới hạn, byte sau bị bỏ qua cho đến newline, nhưng phần đầu buffer vẫn có thể được parse như một command.

## Phương pháp xử lý

Thêm cờ:

```cpp
bool serialOverflow;
bool tcpOverflow;
```

Nếu vượt buffer:

```text
discard toàn bộ đến newline
→ ERR:COMMAND_TOO_LONG
```

---

# SW-13 — Rate-limit telemetry chưa áp dụng cho telemetry gửi ngay sau command

**Mức:** 🟡 MEDIUM/LOW

Rate-limit 100 ms chỉ áp dụng cho broadcast nền.

Các command như:

```text
SET
ALL
SEL
STEP
MODE
```

vẫn gọi trực tiếp:

```cpp
cmdParser_sendTelemetry();
```

Nên khi GUI gửi dày, telemetry có thể vượt 10 Hz.

## Phương pháp xử lý

Có hai luồng:

```text
ACK → gửi ngay
Telemetry → dirty flag + scheduler 10–20 Hz
```

Không gửi full telemetry ngay sau mọi command.

---

# SW-14 — Wi-Fi TCP control đang phụ thuộc vào việc Wi-Fi được bật bởi OTA

**Mức:** 🟡 MEDIUM

TCP server chỉ chạy khi Wi-Fi mode đã bật.

Trong kiến trúc hiện tại, Wi-Fi chủ yếu được bật qua OTA manager.

Điều này coupling hai chức năng:

```text
OTA service
+
Remote control service
```

## Phương pháp xử lý

Tách module:

```text
wifi_manager
├── tcp_control_service
└── ota_service
```

Cho phép:

- Wi-Fi control bật nhưng OTA tắt;
- OTA chỉ bật khi người dùng vào maintenance mode.

---

# SW-15 — Credentials OTA/Wi-Fi hard-code trong firmware

**Mức:** 🟡 MEDIUM nếu dùng ngoài phòng lab

Hiện thông tin SSID/password/OTA password nằm trong source.

## Phương pháp xử lý

- Không dùng password mặc định khi triển khai thật.
- Lưu cấu hình trong NVS.
- Có bước pairing/setup.
- Chỉ bật OTA trong Maintenance Mode.
- Không expose TCP control khi không cần.

---

# SW-16 — GUI cập nhật Tkinter/CustomTkinter từ worker thread

**Mức:** 🟠 HIGH  
**Vị trí:** `comm_manager.py`, `app_gui.py`

Worker thread gọi trực tiếp callback:

```python
self.on_telemetry_received(...)
self.on_log_message(...)
self.on_connection_status(...)
```

Trong callback, GUI gọi:

```python
card.set_angle_ui(...)
self.mode_btn.configure(...)
self.console_box.insert(...)
```

Tkinter không nên được update trực tiếp từ worker thread.

## Rủi ro

- freeze ngẫu nhiên;
- `TclError`;
- crash không ổn định;
- race condition khó tái hiện.

## Phương pháp xử lý

Worker chỉ push event:

```python
self.rx_queue.put((event_type, data))
```

Main GUI thread đọc bằng:

```python
def _ui_poll_loop(self):
    while not self.comm.rx_queue.empty():
        event = self.comm.rx_queue.get_nowait()
        self._handle_event(event)

    self.after(20, self._ui_poll_loop)
```

`_ui_poll_loop()` hiện đã tồn tại nhưng chưa dùng để xử lý queue — đây là vị trí rất phù hợp để hoàn thiện.

---

# SW-17 — Worker thread có thể tự `join()` chính nó

**Mức:** 🟠 HIGH  
**Vị trí:** `comm_manager.py`

Trong worker khi lỗi:

```python
self.disconnect()
```

nhưng `disconnect()` lại:

```python
self.worker_thread.join(timeout=0.3)
```

Nếu được gọi từ chính `worker_thread`, Python có thể báo lỗi kiểu `cannot join current thread`.

## Phương pháp xử lý

```python
if (
    self.worker_thread
    and self.worker_thread.is_alive()
    and threading.current_thread() is not self.worker_thread
):
    self.worker_thread.join(timeout=0.3)
```

Tốt hơn nữa: worker chỉ set event disconnect, GUI/main manager thực hiện cleanup.

---

# SW-18 — `tx_queue`/`rx_queue` đã khai báo nhưng chưa được sử dụng đúng kiến trúc

**Mức:** 🟡 MEDIUM

`CommunicationManager` đã có:

```python
self.tx_queue
self.rx_queue
```

nhưng `send_command()` vẫn thực hiện trực tiếp:

```python
serial.write()
serial.flush()
socket.sendall()
```

trong caller thread.

## Phương pháp xử lý

```text
GUI
→ tx_queue
→ communication worker
→ Serial/TCP
```

và:

```text
Serial/TCP worker
→ rx_queue
→ Tkinter main thread
```

---

# SW-19 — Group absolute angle trên GUI có thể làm rơi command

**Mức:** 🟠 HIGH  
**Vị trí:** `app_gui.py`, `comm_manager.py`

GUI hiện:

```python
for c in self.motor_cards:
    if c.is_selected_val.get():
        c.set_angle_ui(angle, send_cmd=True)
```

Mỗi card có thể gửi một `SET:n:angle`.

Trong khi CommunicationManager có global rate-limit:

```python
MIN_SEND_INTERVAL = 0.035
```

Do đó lệnh thứ 2, 3, 4 được phát ngay sau lệnh đầu có thể bị drop.

## Phương pháp xử lý tốt nhất

Không gửi nhiều `SET` riêng.

Thêm command firmware:

```text
SETGROUP:135
```

hoặc:

```text
SETMASK:0x0F:135
```

Firmware tự áp dụng cho `selectedMotorMask`.

---

# SW-20 — Slider rate-limit có thể làm mất vị trí cuối cùng

**Mức:** 🟡 MEDIUM

Hiện logic là:

```text
quá 35 ms → SEND
chưa đủ 35 ms → DROP
```

Nếu thao tác cuối cùng bị drop, GUI và servo có thể tạm lệch nhau.

## Phương pháp xử lý

Dùng **latest-value coalescing**:

```text
slider event
→ cập nhật pendingAngle mới nhất
→ timer 35 ms
→ gửi pendingAngle cuối cùng
```

Đặc biệt phải có `slider release` gửi final value với `immediate=True`.

---

# SW-21 — Motion Sequencer chỉ dựa vào thời gian, không dựa vào vị trí đạt được

**Mức:** 🟡 MEDIUM/HIGH tùy tải

Sequencer hiện:

```text
send ALL
→ sleep delay_ms
→ next step
```

Nó không biết servo đã tới vị trí hay chưa.

## Phương pháp xử lý

### Nếu có feedback

```text
send step
→ chờ |actual-target| < tolerance
→ stable trong N ms
→ next step
```

### Nếu chưa có feedback

Tối thiểu tính thời gian di chuyển dựa trên:

- chênh lệch góc lớn nhất;
- tốc độ servo;
- hệ số tải an toàn.

---

# SW-22 — Timing sequencer có thể tích lũy sai số

**Mức:** 🟢 LOW

Hiện:

```python
time.sleep(0.05)
elapsed += 0.05
```

`time.sleep(0.05)` không đảm bảo chính xác 50 ms.

## Phương pháp xử lý

Dùng:

```python
deadline = time.monotonic() + wait_time_s
while time.monotonic() < deadline:
    if stop_event.wait(timeout=0.02):
        break
```

---

# SW-23 — Sequencer STOP không phải motor E-Stop

**Mức:** 🟡 MEDIUM

`MotionSequencer.stop()` chỉ dừng gửi các bước tiếp theo.

Servo vẫn giữ command cuối cùng.

Điều này đúng cho chức năng **Stop Sequence**, nhưng không được nhầm với **Emergency Stop**.

## Phương pháp xử lý

Tách rõ trên GUI:

```text
STOP SEQUENCE = dừng kịch bản
HOLD          = giữ tư thế hiện tại
STANDBY       = disable PWM
E-STOP        = safety latched + hardware cutoff
```

---

# 4. LỖ HỔNG / RỦI RO PHẦN CỨNG CÒN TỒN TẠI

# HW-01 — Nguồn 12 V 5–10 A chưa được chứng minh đủ cho 4 servo tải lớn

**Mức:** 🔴 CRITICAL khi chạy tải lớn

Tài liệu project đang khuyến nghị nguồn khoảng:

```text
12 V, 5–10 A
```

cho hệ servo RDS51150.

Vấn đề là project có **4 servo tải lớn**, và chưa thấy trong project một phép tính/đo thực tế chứng minh nguồn 5–10 A vẫn giữ điện áp ổn định trong các trường hợp:

- 4 servo tăng tốc cùng lúc;
- đảo chiều;
- tải lớn;
- kẹt cơ khí;
- khởi động từ vị trí sai lệch lớn.

## Rủi ro

```text
servo tăng dòng
→ sụt áp 12 V
→ nhiễu mass
→ tín hiệu PWM sai
→ ESP32 brownout/reset
→ firmware boot lại
→ servo lại nhận Home 135°
```

Đây là chuỗi lỗi cần tránh.

## Phương pháp xử lý

1. Lấy stall/current curve từ đúng datasheet phiên bản servo đang dùng.
2. Đo dòng từng servo không tải và có tải.
3. Đo dòng peak khi 4 servo chạy đồng thời.
4. Chọn nguồn có headroom phù hợp.
5. Dùng cầu chì/bảo vệ từng nhánh servo.
6. Có tụ bulk gần bus servo.
7. Dùng dây nguồn đủ tiết diện.
8. Tách đường nguồn logic ESP32 khỏi đường dòng lớn servo.
9. Dùng star-ground hoặc bố trí ground có kiểm soát.
10. Đo bằng oscilloscope rail 12 V và 5/3.3 V khi tải động.

---

# HW-02 — 74HC245 @ 5 V cần xác minh tương thích logic 3.3 V

**Mức:** 🟠 HIGH

Project đang dùng:

```text
ESP32 GPIO 3.3 V
→ 74HC245 cấp 5 V
→ servo PWM
```

Ý tưởng thêm buffer là đúng hướng, nhưng họ `74HC` không phải lựa chọn tối ưu mặc định cho chuyển mức 3.3 V → 5 V trong mọi điều kiện.

## Phương pháp xử lý

Ưu tiên IC có input TTL-compatible khi cấp 5 V, ví dụ họ:

```text
74HCT245
74AHCT245
```

hoặc level-shifter/driver được chọn theo datasheet.

Trước khi thay IC cần kiểm tra:

- VIH/VIL;
- VOH/VOL;
- fan-out;
- tốc độ cạnh;
- điện áp servo signal chấp nhận.

---

# HW-03 — `~OE` của 74HC245 đang nối GND nên output luôn enable

**Mức:** 🔴 CRITICAL/HIGH

Theo pinout project:

```text
~OE → GND
DIR → 5 V
```

Như vậy buffer luôn được enable, kể cả trong quá trình ESP32 reset/boot khi GPIO chưa cấu hình ổn định.

## Rủi ro

Input buffer có thể ở trạng thái không xác định trong một khoảng khởi động.

## Phương pháp xử lý

Dùng `~OE` làm **hardware servo signal enable**:

```text
~OE có pull-up → mặc định DISABLE
ESP32 GPIO → điều khiển ~OE
```

Boot sequence:

```text
OE disable
→ init ESP32
→ init PWM
→ safety check
→ ARM
→ OE enable
```

Khi E-Stop:

```text
OE disable ngay lập tức
```

Đây là cải tiến rất quan trọng vì nó tạo lớp safety ngoài logic Servo library.

---

# HW-04 — TM1638 5 V kết nối trực tiếp ESP32 3.3 V cần kiểm tra level compatibility

**Mức:** 🟠 HIGH

Pinout hiện tại:

```text
TM1638 VCC = 5 V
GPIO4 → STB
GPIO5 → CLK
GPIO6 ↔ DIO
```

Không thấy level shifting cho TM1638.

Đặc biệt DIO là đường hai chiều nên cần kiểm tra điện áp trả về ESP32.

## Phương pháp xử lý

1. Kiểm tra schematic thực của module TM1638 đang dùng.
2. Đo điện áp idle/high tại DIO.
3. Đối chiếu VIH/VIL của TM1638 và absolute max GPIO ESP32-S3.
4. Nếu không đảm bảo, thêm level translator phù hợp.

Không nên chỉ dựa vào việc module “đang chạy được” để kết luận tương thích điện áp lâu dài.

---

# HW-05 — Standby hiện không cắt nguồn servo thật

**Mức:** 🟠 HIGH về semantics/safety

`servos[i].detach()` chỉ ngừng PWM.

Nguồn 12 V servo vẫn còn nếu không có relay/MOSFET/load switch ngoài.

## Phương pháp xử lý

Nếu cần chế độ thực sự “Power Off Servo”:

```text
ESP32 safety GPIO
→ MOSFET / contactor / relay / smart high-side switch
→ servo power bus
```

GUI/TM1638 nên đặt tên đúng:

```text
STANDBY
```

nếu chỉ ngừng PWM.

Không nên gọi là “Power Off” khi điện servo vẫn còn.

---

# HW-06 — Chưa có E-Stop vật lý độc lập

**Mức:** 🔴 CRITICAL nếu cơ cấu hoạt động gần người

Software command `ESTOP` không thể thay thế Emergency Stop vật lý.

## Phương pháp xử lý

Thiết kế:

```text
NC Emergency Stop button
→ safety relay / contactor
→ cắt bus servo
```

Một contact phụ có thể đưa trạng thái E-Stop vào ESP32 để hiển thị lỗi.

Nguyên tắc:

```text
ESP32 hỏng
Wi-Fi treo
GUI crash
firmware treo
```

thì nút E-Stop vật lý vẫn phải cắt được actuator.

---

# HW-07 — Không có cảm biến vị trí thực/limit sensor

**Mức:** 🟠 HIGH

Hiện điều khiển dựa trên PWM command.

## Phương pháp xử lý

Tùy cơ cấu:

- encoder tuyệt đối tại khớp;
- limit switch cơ khí;
- Hall sensor;
- potentiometer;
- current sensor.

Đối với cơ cấu có giới hạn góc riêng, nên có **software limit + hardware limit**.

---

# HW-08 — Command 0°/270° có thể đặt servo sát hard-stop

**Mức:** 🟡 MEDIUM/HIGH

Firmware cho phép đúng biên:

```text
0° = 500 µs
270° = 2500 µs
```

Dù đây là dải thiết kế của project, sai số servo/cơ khí thực tế có thể khiến một số motor chạm stop trước biên danh nghĩa.

## Phương pháp xử lý

Calibration riêng từng servo:

```cpp
struct ServoCalibration {
    uint16_t minPulse;
    uint16_t maxPulse;
    int safeMinAngle;
    int safeMaxAngle;
};
```

Ví dụ safe range thực tế có thể nhỏ hơn 0–270° tùy cơ cấu.

Không dùng 0°/270° làm giới hạn vận hành mặc định nếu chưa calibration tải thật.

---

# HW-09 — Cần bổ sung bảo vệ nguồn và EMI

**Mức:** 🟡 MEDIUM/HIGH

Servo tải lớn là nguồn nhiễu đáng kể.

## Nên có

- tụ decoupling gần 74HC/HCT245;
- tụ bulk ở bus servo;
- fuse/Polyfuse phù hợp;
- TVS nếu môi trường nhiễu cao;
- dây PWM tránh chạy song song sát dây dòng lớn;
- common ground có topology rõ ràng;
- nguồn ESP32 riêng hoặc DC/DC đủ lọc;
- brownout test.

---

# 5. CÁC VẤN ĐỀ KHÔNG NÊN TỐI ƯU SAI ƯU TIÊN

Hiện tại **không cần ưu tiên giảm thêm RAM/Flash**.

Kiến trúc firmware đã tương đối nhẹ:

- buffer tĩnh;
- ít dynamic allocation;
- loop chủ yếu non-blocking;
- telemetry băng thông thấp;
- ESP32-S3 dư tài nguyên cho chức năng hiện tại.

Do đó không nên dành nhiều thời gian để tiết kiệm vài KB RAM trong khi các vấn đề lớn hơn vẫn là:

```text
Safety
Power integrity
Thread safety GUI
Control arbitration
Feedback
Fail-safe state machine
```

---

# 6. KIẾN TRÚC PHẦN MỀM NÊN CHUYỂN SANG

## 6.1. State machine an toàn

```text
                   POWER ON
                      │
                      ▼
                  ┌───────┐
                  │ BOOT  │
                  └───┬───┘
                      │ self-test OK
                      ▼
                ┌───────────┐
                │ DISARMED  │
                └─────┬─────┘
                      │ ARM
                      ▼
                 ┌─────────┐
          ┌─────►│   MAN   │◄─────┐
          │      └────┬────┘      │
          │           │ AUTO      │
          │           ▼           │
          │      ┌─────────┐      │
          └──────│  AUTO   │──────┘
                 └─────────┘

        bất kỳ trạng thái đang chạy
                      │
                    ESTOP
                      ▼
              ┌───────────────┐
              │ ESTOP_LATCHED │
              └───────┬───────┘
                      │ physical reset + RESET_ESTOP
                      ▼
                  DISARMED
```

---

## 6.2. Communication architecture

```text
                 Python GUI main thread
                         │
                  commands/events
                         │
                    ┌────▼────┐
                    │ TX Queue │
                    └────┬────┘
                         │
                 Communication Worker
                  │               │
               Serial           TCP
                  │               │
                  └───────┬───────┘
                          │
                        ESP32
                          │
                    telemetry/ACK
                          │
                 Communication Worker
                          │
                    ┌─────▼────┐
                    │ RX Queue │
                    └─────┬────┘
                          │
                 Tkinter `after()` loop
                          │
                       Widgets
```

---

# 7. COMMAND PROTOCOL ĐỀ XUẤT

## 7.1. Safety

```text
ARM
DISARM
ESTOP
RESET_ESTOP
GET_STATE
```

## 7.2. Motion

```text
SET:1:135
SETALL:135,135,135,135
SETGROUP:135
STEPGROUP:+5
```

## 7.3. Mode

```text
MODE:MAN
MODE:AUTO
AUTO:START
AUTO:STOP
```

## 7.4. Ownership

```text
CLAIM:USB
CLAIM:TCP
RELEASE
```

## 7.5. Watchdog

```text
PING:1234
PONG:1234
```

## 7.6. Phản hồi

Nên thêm sequence ID:

```text
CMD:105:SET:1:135
ACK:105:OK
```

hoặc:

```text
ACK:105:ERR:ANGLE_RANGE
```

Nhờ đó GUI biết chính xác command nào đã được xử lý.

---

# 8. TELEMETRY ĐỀ XUẤT

Telemetry hiện tại:

```text
TELE:a1,a2,a3,a4,mask,mode
```

Nên mở rộng thành:

```text
TEL:
state,
mode,
owner,
mask,
cmd1,cmd2,cmd3,cmd4,
actual1,actual2,actual3,actual4,
voltage,
current1,current2,current3,current4,
faultFlags
```

Ví dụ fault bitmask:

```text
bit0 = E_STOP
bit1 = COMM_TIMEOUT
bit2 = LOW_VOLTAGE
bit3 = SERVO1_STALL
bit4 = SERVO2_STALL
bit5 = SERVO3_STALL
bit6 = SERVO4_STALL
bit7 = SENSOR_ERROR
```

---

# 9. THỨ TỰ XỬ LÝ KHUYẾN NGHỊ

## PHASE 1 — Bắt buộc trước khi chạy tải lớn

- [ ] Tách `ESTOP_LATCHED` khỏi Standby.
- [ ] Không cho `SET/ALL/STEP` tự wake sau E-Stop.
- [ ] Boot ở `DISARMED`, không tự chạy Home 135°.
- [ ] OTA không tự di chuyển servo.
- [ ] Dùng `~OE` để disable buffer mặc định khi boot/E-Stop.
- [ ] Có E-Stop vật lý cắt bus servo nếu thiết bị hoạt động gần người.
- [ ] Kiểm tra lại công suất nguồn cho 4 servo bằng phép đo tải thật.
- [ ] Xác minh/đổi 74HC245 sang logic-family phù hợp 3.3 V → 5 V.
- [ ] Kiểm tra level DIO/STB/CLK của TM1638 5 V với ESP32 3.3 V.

---

## PHASE 2 — Ổn định firmware

- [ ] Chặn command remote khi AUTO nếu chưa có chính sách override.
- [ ] Thêm control ownership.
- [ ] Thêm remote watchdog.
- [ ] Thay `atoi()` bằng parser strict.
- [ ] Reject command quá dài.
- [ ] Validate range trước khi command servo.
- [ ] Sửa `MODE` invalid → error.
- [ ] Tách telemetry scheduler khỏi ACK.
- [ ] Tách Wi-Fi control khỏi OTA manager.
- [ ] Thêm `SETGROUP`.

---

## PHASE 3 — Ổn định Python GUI

- [ ] Tất cả Tkinter update phải chạy ở main thread.
- [ ] Dùng `rx_queue` thực sự.
- [ ] Dùng `tx_queue` thực sự.
- [ ] Sửa worker self-join.
- [ ] Group set angle chỉ gửi một command.
- [ ] Slider dùng latest-value coalescing.
- [ ] Gửi final slider value khi release.
- [ ] ACK/sequence tracking.
- [ ] Reconnect state machine rõ ràng.

---

## PHASE 4 — Nâng cấp thành hệ thống robot thực

- [ ] Actual-position feedback.
- [ ] Current sensing.
- [ ] Supply voltage sensing.
- [ ] Hardware limit.
- [ ] Stall detection.
- [ ] Calibration riêng từng servo.
- [ ] Safe-range riêng từng khớp cơ khí.
- [ ] Motion ramp/velocity limit.
- [ ] Fault log.
- [ ] Brownout/load-step test.

---

# 10. BẢNG TỔNG HỢP LỖI

| ID | Mức | Nhóm | Vấn đề | Hướng xử lý chính |
|---|---|---|---|---|
| SW-01 | 🔴 Critical | Safety | ESTOP chỉ là Standby | `ESTOP_LATCHED` + hardware cutoff |
| SW-02 | 🔴 Critical | Safety | Boot tự Home 135° | Boot DISARMED |
| SW-03 | 🟠 High | Motion | Wakeup snap về command cũ | ARM + feedback/ramp |
| SW-04 | 🟠 High | OTA | OTA tự Home servo | Disable actuator khi OTA |
| SW-05 | 🟠 High | Control | AUTO bị command PC ghi đè | AUTO interlock |
| SW-06 | 🟠 High | Control | Không có owner | Control ownership |
| SW-07 | 🟠 High | Network | Không remote watchdog | Heartbeat timeout |
| SW-08 | 🟠 High | Feedback | TELE chỉ là command angle | Actual position feedback |
| SW-09 | 🟡 Medium | Parser | `atoi()` nhận input lỗi | `strtol()` strict |
| SW-10 | 🟡 Medium | Protocol | ACK không khớp clamp | Validate/ACK actual |
| SW-11 | 🟡 Medium | Parser | MODE invalid → MAN | Reject invalid mode |
| SW-12 | 🟡 Medium | Parser | Buffer overflow truncate | Overflow flag + reject |
| SW-13 | 🟡 Medium | Telemetry | Command bypass 10 Hz | Telemetry scheduler |
| SW-14 | 🟡 Medium | Architecture | TCP phụ thuộc OTA | Tách Wi-Fi manager |
| SW-15 | 🟡 Medium | Security | Password hard-code | NVS/pairing/maintenance |
| SW-16 | 🟠 High | GUI | Tkinter update từ worker | RX queue + `after()` |
| SW-17 | 🟠 High | GUI | Worker tự join | Check current thread |
| SW-18 | 🟡 Medium | GUI | Queue khai báo nhưng chưa dùng | Queue-based I/O |
| SW-19 | 🟠 High | GUI | Group SET có thể drop lệnh | `SETGROUP` |
| SW-20 | 🟡 Medium | GUI | Slider mất final value | Coalescing + final send |
| SW-21 | 🟡/🟠 | Sequence | Không chờ servo đạt vị trí | Feedback/timing model |
| SW-22 | 🟢 Low | Sequence | Timing drift | `time.monotonic()` |
| SW-23 | 🟡 Medium | UX/Safety | Stop Sequence ≠ E-Stop | Tách chức năng rõ |
| HW-01 | 🔴 Critical | Power | Nguồn chưa chứng minh đủ 4 servo | đo peak + sizing + fuse |
| HW-02 | 🟠 High | Logic | 74HC245 @5V cần xác minh 3.3V VIH | HCT/AHCT/level shifter |
| HW-03 | 🔴/🟠 | Safety | `~OE` luôn enable | OE pull-up + ESP32 enable |
| HW-04 | 🟠 High | Logic | TM1638 5V ↔ ESP32 3.3V | đo + level shift |
| HW-05 | 🟠 High | Power | Standby không cắt servo power | MOSFET/relay/load switch |
| HW-06 | 🔴 Critical | Safety | Không E-Stop vật lý độc lập | safety relay/contactor |
| HW-07 | 🟠 High | Feedback | Không sensor vị trí/limit | encoder/limit/current |
| HW-08 | 🟡/🟠 | Servo | 0/270 sát hard-stop | per-servo calibration |
| HW-09 | 🟡/🟠 | EMC | Chưa đủ bằng chứng lọc/bảo vệ nguồn | bulk cap, decouple, TVS, layout |

---

# 11. ĐÁNH GIÁ SAU CÁC TỐI ƯU HIỆN TẠI

## Firmware embedded

**Mức hiện tại:** Tốt cho prototype/lab.

Điểm mạnh:

- cấu trúc module rõ;
- non-blocking tốt;
- phím HMI đã xử lý đúng hướng;
- tài nguyên nhẹ;
- OTA/TCP/Serial tích hợp khá hoàn chỉnh;
- multi-motor có cấu trúc tốt.

Điểm cần nâng cấp để chạy cơ cấu tải lớn:

- safety state machine;
- feedback;
- ownership;
- watchdog;
- strict parser.

---

## Python GUI

**Mức hiện tại:** Đủ chức năng nhưng cần refactor tầng communication trước khi coi là ổn định dài hạn.

Ưu tiên cao nhất:

1. thread-safe UI;
2. queue architecture;
3. sửa self-join;
4. sửa group command;
5. slider coalescing;
6. ACK tracking.

---

## Phần cứng

**Mức hiện tại:** Prototype có cơ sở, nhưng chưa đủ bằng chứng để kết luận an toàn/ổn định cho 4 servo tải lớn.

Cần tập trung vào:

- nguồn;
- level translation;
- output-enable;
- hardware E-Stop;
- feedback;
- EMI/grounding.

---

# 12. KẾT LUẬN CUỐI

Các tối ưu đã thực hiện cho thấy project đã chuyển từ một demo servo đơn giản sang một nền tảng điều khiển tương đối có cấu trúc: 4 servo 270°, HMI TM1638, group control, AUTO, OTA, Serial/TCP và GUI Python.

Điểm cần lưu ý là **tài nguyên ESP32 hiện không phải nút thắt**. Việc tiếp tục tối ưu CPU/RAM sẽ mang lại ít lợi ích hơn nhiều so với xử lý:

```text
E-Stop semantics
Boot safety
Power integrity
Logic-level compatibility
GUI thread safety
Control ownership
Communication watchdog
Actual feedback
```

Sau khi xử lý các mục Critical/High trong tài liệu này, hệ thống sẽ tiến gần hơn nhiều đến một kiến trúc điều khiển ổn định, deterministic và có khả năng triển khai trên cơ cấu thật.
