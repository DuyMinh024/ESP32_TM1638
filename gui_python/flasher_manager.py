"""
Firmware Flasher Module for ESP32-S3 TM1638 Controller.
Supports Dual-Mode Flashing: Wi-Fi SoftAP OTA and High-Speed USB Serial (esptool).
Thread-safe execution with live progress tracking and cancel support.
"""

import os
import sys
import time
import subprocess
import threading
import re
from typing import Optional, Callable


class FlashingMode:
    OTA_WIFI = "OTA_WIFI"
    USB_SERIAL = "USB_SERIAL"


class FirmwareFlasher:
    def __init__(self,
                 on_progress: Optional[Callable[[float, str], None]] = None,
                 on_log: Optional[Callable[[str], None]] = None,
                 on_finished: Optional[Callable[[bool, str], None]] = None):
        """
        :param on_progress: Callback cập nhật tiến trình (percent 0.0 -> 1.0, status_text)
        :param on_log: Callback ghi log chi tiết
        :param on_finished: Callback khi nạp xong hoặc lỗi (success, message)
        """
        self.on_progress = on_progress
        self.on_log = on_log
        self.on_finished = on_finished

        self.is_flashing = False
        self.worker_thread: Optional[threading.Thread] = None
        self.current_process: Optional[subprocess.Popen] = None
        self._cancel_requested = False

    @staticmethod
    def find_espota_script() -> Optional[str]:
        """Tự động tìm kiếm đường dẫn script espota.py trong hệ thống."""
        # 1. Kiểm tra trong thư mục PlatformIO người dùng
        user_profile = os.environ.get("USERPROFILE", "")
        candidates = [
            os.path.join(user_profile, ".platformio", "packages", "framework-arduinoespressif32", "tools", "espota.py"),
            os.path.join(user_profile, ".platformio", "packages", "tool-esptoolpy", "espota.py"),
        ]
        for path in candidates:
            if os.path.isfile(path):
                return path

        # 2. Tìm kiếm nhanh trong .platformio nếu chưa thấy
        pio_packages = os.path.join(user_profile, ".platformio", "packages")
        if os.path.isdir(pio_packages):
            for root, _, files in os.walk(pio_packages):
                if "espota.py" in files:
                    return os.path.join(root, "espota.py")

        return None

    def start_flash(self,
                    mode: str,
                    bin_path: str,
                    port: str = "",
                    baudrate: int = 921600,
                    host: str = "192.168.4.1",
                    ota_port: int = 3232,
                    auth: str = "admin123") -> bool:
        """
        Bắt đầu nạp firmware trong luồng riêng.
        """
        if self.is_flashing:
            if self.on_log:
                self.on_log("[WARNING] Đang có tiến trình nạp firmware đang chạy!")
            return False

        if not os.path.isfile(bin_path):
            if self.on_log:
                self.on_log(f"[ERROR] Không tìm thấy file firmware: {bin_path}")
            if self.on_finished:
                self.on_finished(False, "File firmware không tồn tại!")
            return False

        self.is_flashing = True
        self._cancel_requested = False

        self.worker_thread = threading.Thread(
            target=self._flasher_worker,
            args=(mode, bin_path, port, baudrate, host, ota_port, auth),
            daemon=True
        )
        self.worker_thread.start()
        return True

    def cancel(self):
        """Hủy bỏ tiến trình nạp hiện tại."""
        self._cancel_requested = True
        if self.current_process:
            try:
                self.current_process.terminate()
            except Exception:
                pass
        if self.on_log:
            self.on_log("[FLASHER] Đã gửi yêu cầu hủy nạp firmware.")

    def _flasher_worker(self, mode: str, bin_path: str, port: str, baudrate: int, host: str, ota_port: int, auth: str):
        file_size_kb = os.path.getsize(bin_path) / 1024.0
        success = False
        msg = ""

        if self.on_log:
            self.on_log(f"==================================================")
            self.on_log(f"⚡ BẮT ĐẦU NẠP FIRMWARE: {os.path.basename(bin_path)} ({file_size_kb:.1f} KB)")
            self.on_log(f"Chế độ: {'Wi-Fi SoftAP OTA' if mode == FlashingMode.OTA_WIFI else f'Cáp USB ({port} @ {baudrate} bps)'}")
            self.on_log(f"==================================================")

        start_time = time.time()

        try:
            if mode == FlashingMode.OTA_WIFI:
                success, msg = self._flash_ota(bin_path, host, ota_port, auth)
            else:
                success, msg = self._flash_serial(bin_path, port, baudrate)
        except Exception as e:
            success = False
            msg = f"Ngoại lệ: {str(e)}"
            if self.on_log:
                self.on_log(f"[EXCEPTION] {str(e)}")

        elapsed = time.time() - start_time
        self.is_flashing = False
        self.current_process = None

        if self._cancel_requested:
            success = False
            msg = "Đã hủy bỏ bởi người dùng"

        if self.on_log:
            status_str = "THÀNH CÔNG 🎉" if success else f"THẤT BẠI ❌ ({msg})"
            self.on_log(f"==================================================")
            self.on_log(f"Kết quả nạp: {status_str} - Thời gian: {elapsed:.2f}s")
            self.on_log(f"==================================================")

        if self.on_progress:
            self.on_progress(1.0 if success else 0.0, msg)

        if self.on_finished:
            self.on_finished(success, msg)

    def _flash_ota(self, bin_path: str, host: str, port: int, auth: str):
        espota_script = self.find_espota_script()
        if not espota_script:
            return False, "Không tìm thấy công cụ espota.py trong hệ thống!"

        cmd = [
            sys.executable, "-u",
            espota_script,
            "-i", host,
            "-p", str(port),
            "-a", auth,
            "-f", bin_path,
            "-r"
        ]

        if self.on_log:
            self.on_log(f"[CMD] {' '.join(cmd)}")

        self.current_process = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
        )

        progress_pattern = re.compile(r"(\d+)%")
        for line in iter(self.current_process.stdout.readline, ''):
            if self._cancel_requested:
                break
            line_str = line.strip()
            if line_str:
                if self.on_log:
                    self.on_log(f"[OTA] {line_str}")

                match = progress_pattern.search(line_str)
                if match and self.on_progress:
                    percent = int(match.group(1)) / 100.0
                    self.on_progress(percent, f"Đang nạp OTA: {int(match.group(1))}%")

        self.current_process.stdout.close()
        ret_code = self.current_process.wait()

        if ret_code == 0:
            return True, "Nạp firmware qua Wi-Fi OTA hoàn tất!"
        else:
            return False, f"Lỗi espota (Exit code: {ret_code})"

    def _flash_serial(self, bin_path: str, port: str, baudrate: int):
        clean_port = port.split(" - ")[0].strip()
        if not clean_port:
            return False, "Chưa chọn cổng COM!"

        # Offset app cho phân vùng ESP32-S3 tiêu chuẩn là 0x10000
        cmd = [
            sys.executable,
            "-m", "esptool",
            "--chip", "esp32s3",
            "--port", clean_port,
            "--baud", str(baudrate),
            "--before", "default_reset",
            "--after", "hard_reset",
            "write_flash",
            "-z",
            "0x10000",
            bin_path
        ]

        if self.on_log:
            self.on_log(f"[CMD] {' '.join(cmd)}")

        self.current_process = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
        )

        progress_pattern = re.compile(r"\((\d+)\s*%\)")
        for line in iter(self.current_process.stdout.readline, ''):
            if self._cancel_requested:
                break
            line_str = line.strip()
            if line_str:
                if self.on_log:
                    self.on_log(f"[USB] {line_str}")

                match = progress_pattern.search(line_str)
                if match and self.on_progress:
                    percent = int(match.group(1)) / 100.0
                    self.on_progress(percent, f"Đang ghi Flash: {int(match.group(1))}%")

        self.current_process.stdout.close()
        ret_code = self.current_process.wait()

        if ret_code == 0:
            return True, "Nạp firmware qua USB Serial hoàn tất!"
        else:
            return False, f"Lỗi esptool (Exit code: {ret_code})"
