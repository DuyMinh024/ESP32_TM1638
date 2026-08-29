"""
Communication Manager Module for ESP32-S3 TM1638 RDS51150 Controller.
Supports USB Serial COM and Wi-Fi TCP Socket connections with thread-safe queues.
"""

import time
import socket
import threading
import queue
from typing import Optional, Callable, List, Tuple
import serial
import serial.tools.list_ports


class ConnectionType:
    SERIAL = "SERIAL"
    WIFI = "WIFI"
    DISCONNECTED = "DISCONNECTED"


class CommunicationManager:
    def __init__(self,
                 on_telemetry_received: Optional[Callable[[List[int], int, str], None]] = None,
                 on_log_message: Optional[Callable[[str, bool], None]] = None,
                 on_connection_status: Optional[Callable[[bool, str], None]] = None):
        """
        Khởi tạo CommunicationManager đa luồng.
        :param on_telemetry_received: Callback khi nhận dữ liệu TELE (angles[4], selectedMotor, mode)
        :param on_log_message: Callback ghi log giao tiếp (message, is_tx)
        :param on_connection_status: Callback thay đổi trạng thái kết nối (is_connected, details)
        """
        self.on_telemetry_received = on_telemetry_received
        self.on_log_message = on_log_message
        self.on_connection_status = on_connection_status

        self.conn_type = ConnectionType.DISCONNECTED
        self.serial_inst: Optional[serial.Serial] = None
        self.socket_inst: Optional[socket.socket] = None

        self.is_running = False
        self.worker_thread: Optional[threading.Thread] = None
        self.tx_queue: queue.Queue = queue.Queue()
        self.rx_queue: queue.Queue = queue.Queue()

        self._lock = threading.Lock()
        self.last_send_time = 0.0
        self.MIN_SEND_INTERVAL = 0.035  # Rate limit ~28Hz (35ms)

    @staticmethod
    def list_serial_ports() -> List[str]:
        """Liệt kê danh sách cổng COM khả dụng trên máy tính."""
        ports = serial.tools.list_ports.comports()
        return [f"{p.device} - {p.description}" for p in ports]

    def is_connected(self) -> bool:
        """Kiểm tra xem đang có kết nối hoạt động hay không."""
        return self.conn_type != ConnectionType.DISCONNECTED

    def connect_serial(self, port_name: str, baudrate: int = 115200) -> bool:
        """
        Kết nối qua cổng USB Serial COM.
        """
        self.disconnect()
        # Trích xuất tên cổng (VD: COM10 từ "COM10 - USB-Enhanced-SERIAL CH343")
        device_port = port_name.split(" - ")[0].strip()

        try:
            self.serial_inst = serial.Serial(
                port=device_port,
                baudrate=baudrate,
                timeout=0.1,
                write_timeout=0.5
            )
            self.conn_type = ConnectionType.SERIAL
            self.is_running = True
            self.worker_thread = threading.Thread(target=self._serial_worker_loop, daemon=True)
            self.worker_thread.start()

            if self.on_connection_status:
                self.on_connection_status(True, f"Serial: {device_port} @ {baudrate} bps")
            if self.on_log_message:
                self.on_log_message(f"[SYSTEM] Đã kết nối cổng Serial: {device_port}", False)

            # Gửi lệnh GET để đồng bộ trạng thái ban đầu
            self.send_command("GET", immediate=True)
            return True
        except Exception as e:
            self.conn_type = ConnectionType.DISCONNECTED
            if self.on_connection_status:
                self.on_connection_status(False, f"Lỗi Serial: {str(e)}")
            if self.on_log_message:
                self.on_log_message(f"[ERROR] Không thể mở cổng {device_port}: {str(e)}", False)
            return False

    def connect_wifi(self, host: str = "192.168.4.1", port: int = 8080) -> bool:
        """
        Kết nối qua TCP Socket Wi-Fi.
        """
        self.disconnect()
        try:
            self.socket_inst = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket_inst.settimeout(3.0)
            self.socket_inst.connect((host, port))
            self.socket_inst.settimeout(0.1)

            self.conn_type = ConnectionType.WIFI
            self.is_running = True
            self.worker_thread = threading.Thread(target=self._wifi_worker_loop, daemon=True)
            self.worker_thread.start()

            if self.on_connection_status:
                self.on_connection_status(True, f"Wi-Fi Socket: {host}:{port}")
            if self.on_log_message:
                self.on_log_message(f"[SYSTEM] Đã kết nối Wi-Fi Socket {host}:{port}", False)

            # Gửi lệnh GET để đồng bộ trạng thái ban đầu
            self.send_command("GET", immediate=True)
            return True
        except Exception as e:
            self.conn_type = ConnectionType.DISCONNECTED
            if self.on_connection_status:
                self.on_connection_status(False, f"Lỗi Wi-Fi: {str(e)}")
            if self.on_log_message:
                self.on_log_message(f"[ERROR] Không thể kết nối Wi-Fi {host}:{port}: {str(e)}", False)
            return False

    def disconnect(self):
        """Ngắt kết nối an toàn và dừng luồng giao tiếp ngầm (SW-17: Tránh worker tự join chính mình)."""
        self.is_running = False
        if (self.worker_thread and self.worker_thread.is_alive()
                and threading.current_thread() is not self.worker_thread):
            self.worker_thread.join(timeout=0.3)

        with self._lock:
            if self.serial_inst and self.serial_inst.is_open:
                try:
                    self.serial_inst.close()
                except Exception:
                    pass
                self.serial_inst = None

            if self.socket_inst:
                try:
                    self.socket_inst.close()
                except Exception:
                    pass
                self.socket_inst = None

            prev_status = (self.conn_type != ConnectionType.DISCONNECTED)
            self.conn_type = ConnectionType.DISCONNECTED

        if prev_status:
            self.rx_queue.put(("status", False, "Đã ngắt kết nối"))
            self.rx_queue.put(("log", "[SYSTEM] Đã đóng kết nối", False))

    def send_command(self, cmd: str, immediate: bool = False) -> bool:
        """
        Gửi chuỗi lệnh đến ESP32 kèm giới hạn tần suất (Rate Limiting).
        :param cmd: Chuỗi lệnh (Ví dụ: "SET:1:135", "ALL:135,135,135,135", "ESTOP")
        :param immediate: True nếu là lệnh khẩn cấp/quan trọng (bỏ qua rate limiting)
        """
        if not self.is_connected():
            return False

        now = time.time()
        if not immediate and (now - self.last_send_time < self.MIN_SEND_INTERVAL):
            return False  # Bỏ qua nếu tần suất quá dày khi kéo Slider

        formatted_cmd = cmd.strip() + "\n"
        try:
            with self._lock:
                if self.conn_type == ConnectionType.SERIAL and self.serial_inst and self.serial_inst.is_open:
                    self.serial_inst.write(formatted_cmd.encode('utf-8'))
                    self.serial_inst.flush()
                    self.last_send_time = now
                elif self.conn_type == ConnectionType.WIFI and self.socket_inst:
                    self.socket_inst.sendall(formatted_cmd.encode('utf-8'))
                    self.last_send_time = now

            self.rx_queue.put(("log", f">> {cmd.strip()}", True))
            return True
        except Exception as e:
            self.rx_queue.put(("log", f"[TX ERROR] {str(e)}", True))
            self.disconnect()
            return False

    def send_set_motor(self, motor_idx: int, angle: int):
        """Gửi lệnh đặt góc cho 1 motor (15-255 độ)."""
        angle = max(15, min(255, angle))
        self.send_command(f"SET:{motor_idx}:{angle}")

    def send_set_all(self, angles: List[int]):
        """Gửi lệnh đặt góc đồng thời cho 4 motor."""
        clamped = [str(max(15, min(255, a))) for a in angles[:4]]
        while len(clamped) < 4:
            clamped.append("135")
        self.send_command(f"ALL:{','.join(clamped)}", immediate=True)

    def send_set_group(self, angle: int):
        """SW-19: Gửi lệnh đặt góc đồng loạt cho tất cả motor trong nhóm đang chọn (SETGROUP:<angle>)."""
        angle = max(15, min(255, angle))
        self.send_command(f"SETGROUP:{angle}", immediate=True)

    def send_set_selection(self, m1: bool, m2: bool, m3: bool, m4: bool):
        """Gửi lệnh chọn nhóm Motor (SEL:1,0,1,0)."""
        v1 = 1 if m1 else 0
        v2 = 1 if m2 else 0
        v3 = 1 if m3 else 0
        v4 = 1 if m4 else 0
        self.send_command(f"SEL:{v1},{v2},{v3},{v4}", immediate=True)

    def send_step_relative(self, delta: int):
        """Gửi lệnh tăng giảm góc tương đối cho toàn nhóm (STEP:+5 hoặc STEP:-5)."""
        sign = "+" if delta > 0 else ""
        self.send_command(f"STEP:{sign}{delta}", immediate=True)

    def send_estop(self):
        """SW-01: Gửi lệnh dừng khẩn cấp (E-Stop Latching)."""
        self.send_command("ESTOP", immediate=True)

    def send_reset_estop(self):
        """SW-01: Gửi lệnh khôi phục hệ thống sau Dừng Khẩn Cấp (RESET_ESTOP)."""
        self.send_command("RESET_ESTOP", immediate=True)

    def send_mode(self, mode_str: str):
        """Gửi lệnh chuyển chế độ (MAN hoặc AUTO)."""
        mode = "AUTO" if mode_str.upper() == "AUTO" else "MAN"
        self.send_command(f"MODE:{mode}", immediate=True)

    def send_move_timed(self, motor_idx: int, angle: int, duration_ms: int, motion_id: int = 0):
        """Gửi lệnh chạy 1 motor theo thời gian kèm Motion ID."""
        angle = max(15, min(255, angle))
        duration_ms = max(0, min(120000, duration_ms))
        if motion_id > 0:
            self.send_command(f"MOVE:{motion_id}:{motor_idx}:{angle}:{duration_ms}", immediate=True)
        else:
            self.send_command(f"MOVE:{motor_idx}:{angle}:{duration_ms}", immediate=True)

    def send_move_multi_timed(self, a1: int, a2: int, a3: int, a4: int, duration_ms: int, motion_id: int = 0):
        """Gửi lệnh chạy đồng bộ 4 motor theo thời gian kèm Motion ID."""
        a1 = max(15, min(255, a1))
        a2 = max(15, min(255, a2))
        a3 = max(15, min(255, a3))
        a4 = max(15, min(255, a4))
        duration_ms = max(0, min(120000, duration_ms))
        if motion_id > 0:
            self.send_command(f"MOVEMULTI:{motion_id}:{a1},{a2},{a3},{a4}:{duration_ms}", immediate=True)
        else:
            self.send_command(f"MOVEMULTI:{a1},{a2},{a3},{a4}:{duration_ms}", immediate=True)

    def send_motion_pause(self):
        """Gửi lệnh tạm dừng bộ nội suy trajectory tức thời trên ESP32 (MOTION_PAUSE)."""
        self.send_command("MOTION_PAUSE", immediate=True)

    def send_motion_resume(self):
        """Gửi lệnh tiếp tục trajectory trên ESP32 (MOTION_RESUME)."""
        self.send_command("MOTION_RESUME", immediate=True)

    def send_motion_stop(self):
        """Gửi lệnh dừng và hủy trajectory ngay lập tức trên ESP32 (MOTION_STOP)."""
        self.send_command("MOTION_STOP", immediate=True)

    def send_set_speed(self, speed_deg_per_sec: int):
        """Gửi lệnh cài đặt tốc độ góc (°/s) (SETSPEED:<spd>)."""
        speed_deg_per_sec = max(5, min(300, speed_deg_per_sec))
        self.send_command(f"SETSPEED:{speed_deg_per_sec}", immediate=True)

    def send_stop_move(self):
        """Gửi lệnh dừng chuyển động nội suy ngay lập tức (STOPMOVE)."""
        self.send_command("STOPMOVE", immediate=True)

    def _serial_worker_loop(self):
        """Vòng lặp đọc dữ liệu Serial trong luồng riêng."""
        buffer = ""
        while self.is_running and self.serial_inst and self.serial_inst.is_open:
            try:
                raw_bytes = self.serial_inst.read(self.serial_inst.in_waiting or 1)
                if raw_bytes:
                    text = raw_bytes.decode('utf-8', errors='ignore')
                    buffer += text
                    while "\n" in buffer:
                        line, buffer = buffer.split("\n", 1)
                        line = line.strip()
                        if line:
                            self._process_incoming_line(line)
                else:
                    time.sleep(0.01)
            except Exception as e:
                if self.is_running:
                    self.rx_queue.put(("log", f"[RX ERROR] Mất kết nối Serial: {str(e)}", False))
                    self.disconnect()
                break

    def _wifi_worker_loop(self):
        """Vòng lặp đọc dữ liệu TCP Socket trong luồng riêng."""
        buffer = ""
        while self.is_running and self.socket_inst:
            try:
                data = self.socket_inst.recv(1024)
                if not data:
                    if self.is_running:
                        self.rx_queue.put(("log", "[WIFI] Máy chủ ngắt kết nối Socket", False))
                        self.disconnect()
                    break
                text = data.decode('utf-8', errors='ignore')
                buffer += text
                while "\n" in buffer:
                    line, buffer = buffer.split("\n", 1)
                    line = line.strip()
                    if line:
                        self._process_incoming_line(line)
            except socket.timeout:
                continue
            except Exception as e:
                if self.is_running:
                    self.rx_queue.put(("log", f"[WIFI ERROR] Lỗi Socket: {str(e)}", False))
                    self.disconnect()
                break

    def _process_incoming_line(self, line: str):
        """SW-16 & SW-18: Phân tích dữ liệu và đẩy vào rx_queue an toàn."""
        self.rx_queue.put(("log", f"<< {line}", False))

        # Định dạng Telemetry: TELE:<a1>,<a2>,<a3>,<a4>,<maskVal>,<mode>
        if line.startswith("TELE:"):
            try:
                parts = line[5:].split(",")
                if len(parts) >= 6:
                    angles = [int(parts[0]), int(parts[1]), int(parts[2]), int(parts[3])]
                    selected_mask = int(parts[4])
                    mode_str = parts[5].strip()
                    self.rx_queue.put(("telemetry", angles, selected_mask, mode_str))
            except Exception:
                pass
        elif line.startswith("DONE:"):
            try:
                motion_id = int(line[5:].strip())
                self.rx_queue.put(("motion_done", motion_id))
            except Exception:
                pass
