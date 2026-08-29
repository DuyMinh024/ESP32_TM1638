"""
ESP32-S3 TM1638 4x RDS51150 (270°) Servo Controller Desktop GUI
Built with CustomTkinter for high-performance, modern multi-threaded control.
"""

import os
import sys
import datetime
from typing import List, Optional, Callable, Dict, Tuple
from tkinter import filedialog, messagebox
import customtkinter as ctk

from comm_manager import CommunicationManager, ConnectionType
from sequencer_manager import MotionSequencer, KeyframeStep
from flasher_manager import FirmwareFlasher, FlashingMode

# Cấu hình giao diện CustomTkinter
ctk.set_appearance_mode("Dark")
ctk.set_default_color_theme("blue")


class MotorCard(ctk.CTkFrame):
    """Thẻ điều khiển độc lập cho 1 động cơ RDS51150."""
    def __init__(self, master, motor_index: int, on_angle_change_cb, on_step_btn_cb, on_select_toggle_cb=None,
                 on_timed_move_cb=None, on_stop_move_cb=None, **kwargs):
        super().__init__(master, corner_radius=10, **kwargs)
        self.motor_index = motor_index
        self.on_angle_change_cb = on_angle_change_cb
        self.on_step_btn_cb = on_step_btn_cb
        self.on_select_toggle_cb = on_select_toggle_cb
        self.on_timed_move_cb = on_timed_move_cb
        self.on_stop_move_cb = on_stop_move_cb
        self.current_angle = 135
        self._is_updating_from_telemetry = False
        self.is_selected_val = ctk.BooleanVar(value=(motor_index == 1))

        # Header: Tên Motor & Checkbox Chọn
        self.header_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.header_frame.pack(fill="x", padx=12, pady=(10, 4))

        self.title_label = ctk.CTkLabel(
            self.header_frame,
            text=f"🦾 MOTOR {motor_index}",
            font=ctk.CTkFont(size=16, weight="bold")
        )
        self.title_label.pack(side="left")

        self.select_chk = ctk.CTkCheckBox(
            self.header_frame,
            text="Chọn",
            variable=self.is_selected_val,
            font=ctk.CTkFont(size=11, weight="bold"),
            width=55,
            command=self._on_select_chk_toggled
        )
        self.select_chk.pack(side="right")

        # Góc số lớn hiển thị trung tâm
        self.angle_display = ctk.CTkLabel(
            self,
            text=f"{self.current_angle}°",
            font=ctk.CTkFont(size=28, weight="bold"),
            text_color="#3B8ED0"
        )
        self.angle_display.pack(pady=(2, 6))

        # Slider góc 15 -> 255 độ
        self.slider = ctk.CTkSlider(
            self,
            from_=15,
            to=255,
            number_of_steps=240,
            command=self._on_slider_moved
        )
        self.slider.set(self.current_angle)
        self.slider.bind("<ButtonRelease-1>", lambda event: self._on_slider_released())
        self.slider.pack(fill="x", padx=15, pady=6)

        # Ô nhập số trực tiếp + Nút Set
        self.entry_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.entry_frame.pack(fill="x", padx=15, pady=4)

        self.entry = ctk.CTkEntry(
            self.entry_frame,
            placeholder_text="15 - 255",
            width=80,
            font=ctk.CTkFont(size=13)
        )
        self.entry.pack(side="left", padx=(0, 6))
        self.entry.bind("<Return>", lambda event: self._on_set_btn_clicked())

        self.set_btn = ctk.CTkButton(
            self.entry_frame,
            text="Đặt Góc",
            width=65,
            command=self._on_set_btn_clicked
        )
        self.set_btn.pack(side="left")

        # Cụm nút bấm nhanh (15°, 135°, 255°, -5°, +5°)
        self.quick_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.quick_frame.pack(fill="x", padx=12, pady=(6, 8))

        btn_font = ctk.CTkFont(size=11, weight="bold")
        self.btn_min = ctk.CTkButton(self.quick_frame, text="15°", width=36, font=btn_font,
                                     command=lambda: self.set_angle_ui(15, send_cmd=True))
        self.btn_min.pack(side="left", padx=2, expand=True)

        self.btn_step_dec = ctk.CTkButton(self.quick_frame, text="-5°", width=36, font=btn_font, fg_color="#4a4a4a",
                                          command=lambda: self.on_step_btn_cb(self.motor_index, -5))
        self.btn_step_dec.pack(side="left", padx=2, expand=True)

        self.btn_home = ctk.CTkButton(self.quick_frame, text="135°", width=42, font=btn_font, fg_color="#2b719e",
                                      command=lambda: self.set_angle_ui(135, send_cmd=True))
        self.btn_home.pack(side="left", padx=2, expand=True)

        self.btn_step_inc = ctk.CTkButton(self.quick_frame, text="+5°", width=36, font=btn_font, fg_color="#4a4a4a",
                                          command=lambda: self.on_step_btn_cb(self.motor_index, 5))
        self.btn_step_inc.pack(side="left", padx=2, expand=True)

        self.btn_max = ctk.CTkButton(self.quick_frame, text="255°", width=42, font=btn_font,
                                     command=lambda: self.set_angle_ui(255, send_cmd=True))
        self.btn_max.pack(side="left", padx=2, expand=True)

        # Section 16: Chuyển động theo thời gian (Timed Movement)
        self.timed_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.timed_frame.pack(fill="x", padx=12, pady=(0, 10))

        ctk.CTkLabel(self.timed_frame, text="⏱️ Chạy theo thời gian (S-Curve):", font=ctk.CTkFont(size=11, weight="bold")).pack(anchor="w", pady=(0, 2))

        self.timed_inputs = ctk.CTkFrame(self.timed_frame, fg_color="transparent")
        self.timed_inputs.pack(fill="x")

        self.timed_angle_entry = ctk.CTkEntry(self.timed_inputs, placeholder_text="Góc (15-255)", width=85, font=ctk.CTkFont(size=11))
        self.timed_angle_entry.pack(side="left", padx=(0, 4))

        self.timed_dur_entry = ctk.CTkEntry(self.timed_inputs, placeholder_text="Giây (s)", width=60, font=ctk.CTkFont(size=11))
        self.timed_dur_entry.pack(side="left", padx=(0, 4))

        self.btn_timed_run = ctk.CTkButton(self.timed_inputs, text="▶ Chạy", width=52, font=ctk.CTkFont(size=11, weight="bold"),
                                          fg_color="#2EA043", hover_color="#238636", command=self._on_timed_run_clicked)
        self.btn_timed_run.pack(side="left", padx=(0, 4))

        self.btn_timed_stop = ctk.CTkButton(self.timed_inputs, text="⏹ Dừng", width=48, font=ctk.CTkFont(size=11, weight="bold"),
                                           fg_color="#DA3633", hover_color="#B62324", command=self._on_timed_stop_clicked)
        self.btn_timed_stop.pack(side="left")

    def _on_timed_run_clicked(self):
        try:
            ang_str = self.timed_angle_entry.get().strip()
            dur_str = self.timed_dur_entry.get().strip()
            ang = int(ang_str) if ang_str else self.current_angle
            dur_s = float(dur_str) if dur_str else 2.0
            ang = max(15, min(255, ang))
            dur_ms = max(50, min(120000, int(dur_s * 1000)))
            if self.on_timed_move_cb:
                self.on_timed_move_cb(self.motor_index, ang, dur_ms)
        except Exception:
            pass

    def _on_timed_stop_clicked(self):
        if self.on_stop_move_cb:
            self.on_stop_move_cb()

    def _on_slider_moved(self, value):
        angle = int(round(value))
        self.current_angle = angle
        self.angle_display.configure(text=f"{angle}°")
        if not self._is_updating_from_telemetry:
            self.on_angle_change_cb(self.motor_index, angle)

    def _on_slider_released(self):
        """SW-20: Đảm bảo góc cuối cùng khi nhả slider luôn được gửi ngay lập tức."""
        if not self._is_updating_from_telemetry:
            self.set_angle_ui(self.current_angle, send_cmd=True)

    def _on_set_btn_clicked(self):
        try:
            val_str = self.entry.get().strip()
            if val_str:
                val = int(val_str)
                val = max(15, min(255, val))
                self.set_angle_ui(val, send_cmd=True)
                self.entry.delete(0, 'end')
        except ValueError:
            pass

    def set_angle_ui(self, angle: int, send_cmd: bool = False):
        """Cập nhật góc trên giao diện và tùy chọn gửi lệnh."""
        angle = max(15, min(255, int(angle)))
        self.current_angle = angle
        self.angle_display.configure(text=f"{angle}°")
        self._is_updating_from_telemetry = True
        self.slider.set(angle)
        self._is_updating_from_telemetry = False
        if send_cmd:
            self.on_angle_change_cb(self.motor_index, angle)

    def _on_select_chk_toggled(self):
        if self.on_select_toggle_cb:
            self.on_select_toggle_cb(self.motor_index, self.is_selected_val.get())

    def set_selected_ui(self, is_selected: bool):
        self.is_selected_val.set(is_selected)
        if is_selected:
            self.configure(border_width=2, border_color="#3B8ED0")
        else:
            self.configure(border_width=0)


class App(ctk.CTk):
    def __init__(self):
        super().__init__()
        self.title("⚡ ESP32-S3 + 4x Servo RDS51150 Controller (270°)")
        self.geometry("1150x780")
        self.minsize(1000, 700)

        # Khởi tạo modules giao tiếp & kịch bản & nạp firmware
        self.comm = CommunicationManager(
            on_telemetry_received=self._on_telemetry_received,
            on_log_message=self._on_log_message,
            on_connection_status=self._on_connection_status
        )
        self.sequencer = MotionSequencer(self.comm)
        self.flasher = FirmwareFlasher(
            on_progress=self._on_flash_progress,
            on_log=self._on_flash_log,
            on_finished=self._on_flash_finished
        )

        self.current_angles = [135, 135, 135, 135]
        self.selected_motor = 1
        self.current_mode = "MAN"

        # Bố cục giao diện 2 cột: Sidebar + Main Area
        self.grid_columnconfigure(0, weight=0)
        self.grid_columnconfigure(1, weight=1)
        self.grid_rowconfigure(0, weight=1)

        self._build_sidebar()
        self._build_main_area()

        # Tải preset mặc định ban đầu
        self._load_initial_preset()

        # Khởi động polling cập nhật log và UI an toàn luồng
        self.after(50, self._ui_poll_loop)

        # Bắt sự kiện đóng cửa sổ
        self.protocol("WM_DELETE_WINDOW", self._on_closing)

    def _build_sidebar(self):
        """Tạo Sidebar bên trái quản lý kết nối và điều khiển tổng."""
        self.sidebar = ctk.CTkScrollableFrame(self, width=280, corner_radius=0)
        self.sidebar.grid(row=0, column=0, sticky="nsew", padx=0, pady=0)

        # Logo / Tiêu đề
        self.logo_label = ctk.CTkLabel(
            self.sidebar,
            text="🚀 RDS51150 270°\nMASTER CONTROL",
            font=ctk.CTkFont(size=18, weight="bold")
        )
        self.logo_label.pack(pady=(15, 15))

        # --- Card 1: Kết nối ---
        self.conn_card = ctk.CTkFrame(self.sidebar)
        self.conn_card.pack(fill="x", padx=10, pady=6)

        ctk.CTkLabel(self.conn_card, text="📡 KẾT NỐI THIẾT BỊ", font=ctk.CTkFont(size=13, weight="bold")).pack(pady=(8, 4))

        self.conn_mode_seg = ctk.CTkSegmentedButton(
            self.conn_card,
            values=["USB Serial", "Wi-Fi Socket"],
            command=self._on_conn_mode_changed
        )
        self.conn_mode_seg.set("USB Serial")
        self.conn_mode_seg.pack(fill="x", padx=10, pady=6)

        # Khung Serial
        self.serial_frame = ctk.CTkFrame(self.conn_card, fg_color="transparent")
        self.serial_frame.pack(fill="x", padx=8, pady=4)

        self.port_combo = ctk.CTkComboBox(self.serial_frame, values=["Đang quét..."], width=180)
        self.port_combo.pack(side="left", padx=(0, 4), expand=True, fill="x")

        self.refresh_btn = ctk.CTkButton(self.serial_frame, text="🔄", width=32, command=self._refresh_serial_ports)
        self.refresh_btn.pack(side="left")

        # Khung Wi-Fi (ẩn mặc định)
        self.wifi_frame = ctk.CTkFrame(self.conn_card, fg_color="transparent")
        self.wifi_ip_label = ctk.CTkLabel(self.wifi_frame, text="SoftAP IP: 192.168.4.1:8080", font=ctk.CTkFont(size=12))
        self.wifi_ip_label.pack(pady=4)

        # Nút Kết nối
        self.connect_btn = ctk.CTkButton(
            self.conn_card,
            text="Kết Nối Thiết Bị",
            font=ctk.CTkFont(weight="bold"),
            fg_color="#2EA043",
            hover_color="#238636",
            command=self._toggle_connection
        )
        self.connect_btn.pack(fill="x", padx=10, pady=(6, 8))

        # Đèn trạng thái
        self.status_label = ctk.CTkLabel(
            self.conn_card,
            text="🔴 Chưa kết nối",
            font=ctk.CTkFont(size=12)
        )
        self.status_label.pack(pady=(0, 8))

        # --- Card 2: Điều khiển Tổng (Master All) ---
        self.master_card = ctk.CTkFrame(self.sidebar)
        self.master_card.pack(fill="x", padx=10, pady=8)

        ctk.CTkLabel(self.master_card, text="🎛️ ĐIỀU KHIỂN ĐỒNG LOẠT", font=ctk.CTkFont(size=13, weight="bold")).pack(pady=(8, 4))

        self.all_home_btn = ctk.CTkButton(
            self.master_card,
            text="🎯 Tất Cả Về Home (135°)",
            fg_color="#1f538d",
            command=lambda: self._set_all_angles(135)
        )
        self.all_home_btn.pack(fill="x", padx=10, pady=4)

        self.all_min_btn = ctk.CTkButton(
            self.master_card,
            text="⬅️ Tất Cả Về 15° (Cực Tiểu)",
            fg_color="#3a3a3a",
            command=lambda: self._set_all_angles(15)
        )
        self.all_min_btn.pack(fill="x", padx=10, pady=4)

        self.all_max_btn = ctk.CTkButton(
            self.master_card,
            text="➡️ Tất Cả Về 255° (Cực Đại)",
            fg_color="#3a3a3a",
            command=lambda: self._set_all_angles(255)
        )
        self.all_max_btn.pack(fill="x", padx=10, pady=4)

        # Cài đặt tốc độ góc S-Curve
        spd_frame = ctk.CTkFrame(self.master_card, fg_color="transparent")
        spd_frame.pack(fill="x", padx=10, pady=4)
        ctk.CTkLabel(spd_frame, text="⚡ Tốc độ:", font=ctk.CTkFont(size=11, weight="bold")).pack(side="left", padx=(0, 4))
        self.speed_menu = ctk.CTkOptionMenu(
            spd_frame,
            values=["30°/s (Slow)", "60°/s (Med)", "120°/s (Fast)"],
            command=self._on_speed_preset_selected,
            height=28
        )
        self.speed_menu.set("60°/s (Med)")
        self.speed_menu.pack(side="left", fill="x", expand=True)

        # Chế độ MAN / AUTO
        self.mode_btn = ctk.CTkButton(
            self.master_card,
            text="Chế Độ: MANUAL (MAN)",
            fg_color="#5c3d75",
            command=self._toggle_system_mode
        )
        self.mode_btn.pack(fill="x", padx=10, pady=4)

        # Nút Dừng Khẩn Cấp (E-STOP)
        self.estop_btn = ctk.CTkButton(
            self.master_card,
            text="🛑 DỪNG KHẨN CẤP (E-STOP)",
            font=ctk.CTkFont(size=13, weight="bold"),
            fg_color="#DA3633",
            hover_color="#B62324",
            height=38,
            command=self._on_estop_clicked
        )
        self.estop_btn.pack(fill="x", padx=10, pady=(8, 10))

        # --- Card 3: Cài đặt giao diện ---
        self.theme_card = ctk.CTkFrame(self.sidebar)
        self.theme_card.pack(fill="x", padx=10, pady=(6, 15))

        self.theme_switch = ctk.CTkSwitch(
            self.theme_card,
            text="Chế Độ Sáng / Tối",
            command=self._toggle_theme
        )
        self.theme_switch.select()  # Mặc định Dark
        self.theme_switch.pack(padx=15, pady=8)

        self._refresh_serial_ports()

    def _build_main_area(self):
        """Tạo khu vực trung tâm với Tabview và Live Console."""
        self.main_container = ctk.CTkFrame(self, fg_color="transparent")
        self.main_container.grid(row=0, column=1, sticky="nsew", padx=10, pady=10)
        self.main_container.grid_rowconfigure(0, weight=1)
        self.main_container.grid_rowconfigure(1, weight=0)
        self.main_container.grid_columnconfigure(0, weight=1)

        # Tabview chứa Tab 1 (Manual) & Tab 2 (Sequencer)
        self.tabview = ctk.CTkTabview(self.main_container)
        self.tabview.grid(row=0, column=0, sticky="nsew", padx=0, pady=(0, 10))

        self.tab_manual = self.tabview.add("🎮 Điều Khiển Trực Tiếp (Manual)")
        self.tab_sequencer = self.tabview.add("🎬 Lập Trình Chuỗi (Motion Sequencer)")
        self.tab_flasher = self.tabview.add("⚡ Nạp Firmware (Flasher)")

        self._build_tab_manual()
        self._build_tab_sequencer()
        self._build_tab_flasher()
        self._build_bottom_console()

    def _build_tab_manual(self):
        """Xây dựng lưới 4 thẻ điều khiển động cơ và thanh công cụ nhóm trong Tab 1."""
        self.tab_manual.grid_columnconfigure(0, weight=1)
        self.tab_manual.grid_columnconfigure(1, weight=1)
        self.tab_manual.grid_rowconfigure(0, weight=0)
        self.tab_manual.grid_rowconfigure(1, weight=1)
        self.tab_manual.grid_rowconfigure(2, weight=1)

        # Section 14.5: Thanh công cụ điều khiển nhóm đa động cơ (Multi-Motor Group Control)
        self.group_toolbar = ctk.CTkFrame(self.tab_manual, fg_color="transparent")
        self.group_toolbar.grid(row=0, column=0, columnspan=2, sticky="ew", padx=8, pady=(4, 6))

        self.btn_sel_all = ctk.CTkButton(
            self.group_toolbar, text="☑️ Chọn Tất Cả", width=120, fg_color="#1f538d",
            command=self._on_select_all_motors
        )
        self.btn_sel_all.pack(side="left", padx=4)

        self.btn_sel_single = ctk.CTkButton(
            self.group_toolbar, text="🔘 Chỉ Motor 1", width=105, fg_color="#333333",
            command=self._on_select_only_m1
        )
        self.btn_sel_single.pack(side="left", padx=4)

        self.btn_grp_dec = ctk.CTkButton(
            self.group_toolbar, text="⏪ Nhóm -5°", width=95, fg_color="#4a4a4a",
            command=lambda: self._on_group_step(-5)
        )
        self.btn_grp_dec.pack(side="left", padx=4)

        self.btn_grp_inc = ctk.CTkButton(
            self.group_toolbar, text="⏩ Nhóm +5°", width=95, fg_color="#4a4a4a",
            command=lambda: self._on_group_step(5)
        )
        self.btn_grp_inc.pack(side="left", padx=4)

        self.btn_grp_home = ctk.CTkButton(
            self.group_toolbar, text="🏠 Nhóm Home 135°", width=135, fg_color="#2b719e",
            command=lambda: self._on_group_set_angle(135)
        )
        self.btn_grp_home.pack(side="left", padx=4)

        self.motor_cards: List[MotorCard] = []
        for i in range(1, 5):
            r = ((i - 1) // 2) + 1
            c = (i - 1) % 2
            card = MotorCard(
                self.tab_manual,
                motor_index=i,
                on_angle_change_cb=self._on_motor_angle_changed,
                on_step_btn_cb=self._on_motor_step_button,
                on_select_toggle_cb=self._on_motor_select_toggled,
                on_timed_move_cb=self._on_motor_timed_move,
                on_stop_move_cb=self._on_stop_move_requested
            )
            card.grid(row=r, column=c, padx=8, pady=8, sticky="nsew")
            self.motor_cards.append(card)

    def _build_tab_sequencer(self):
        """Xây dựng bộ lập trình chuỗi Keyframes trong Tab 2 (v7.2 Time-Based)."""
        self.tab_sequencer.grid_columnconfigure(0, weight=1)
        self.tab_sequencer.grid_rowconfigure(0, weight=0)
        self.tab_sequencer.grid_rowconfigure(1, weight=0)
        self.tab_sequencer.grid_rowconfigure(2, weight=1)
        self.tab_sequencer.grid_rowconfigure(3, weight=0)

        # 1. Thanh công cụ trên
        self.seq_toolbar = ctk.CTkFrame(self.tab_sequencer, fg_color="transparent")
        self.seq_toolbar.grid(row=0, column=0, sticky="ew", padx=5, pady=(4, 4))

        self.capture_btn = ctk.CTkButton(
            self.seq_toolbar,
            text="📸 Chụp Góc Hiện Tại",
            font=ctk.CTkFont(weight="bold"),
            fg_color="#2EA043",
            command=self._seq_capture_current_pose
        )
        self.capture_btn.pack(side="left", padx=4)

        self.del_step_btn = ctk.CTkButton(
            self.seq_toolbar,
            text="🗑️ Xóa Bước",
            fg_color="#444c56",
            width=80,
            command=self._seq_delete_selected_step
        )
        self.del_step_btn.pack(side="left", padx=4)

        self.move_up_btn = ctk.CTkButton(self.seq_toolbar, text="⬆️ Lên", width=45, command=self._seq_move_up)
        self.move_up_btn.pack(side="left", padx=2)

        self.move_down_btn = ctk.CTkButton(self.seq_toolbar, text="⬇️ Xuống", width=45, command=self._seq_move_down)
        self.move_down_btn.pack(side="left", padx=2)

        self.save_preset_btn = ctk.CTkButton(
            self.seq_toolbar,
            text="💾 Lưu JSON",
            width=90,
            command=self._seq_save_json
        )
        self.save_preset_btn.pack(side="right", padx=4)

        self.load_preset_btn = ctk.CTkButton(
            self.seq_toolbar,
            text="📂 Mở JSON",
            width=90,
            command=self._seq_load_json
        )
        self.load_preset_btn.pack(side="right", padx=4)

        # 2. Thanh Speed Override & Giám sát Tiến trình 2 Tầng
        self.seq_monitor_frame = ctk.CTkFrame(self.tab_sequencer)
        self.seq_monitor_frame.grid(row=1, column=0, sticky="ew", padx=5, pady=(0, 4))
        self.seq_monitor_frame.grid_columnconfigure(0, weight=1)
        self.seq_monitor_frame.grid_columnconfigure(1, weight=1)

        # Cột trái: Speed Override Slider
        spd_box = ctk.CTkFrame(self.seq_monitor_frame, fg_color="transparent")
        spd_box.grid(row=0, column=0, sticky="nsew", padx=8, pady=4)

        self.lbl_speed_override = ctk.CTkLabel(
            spd_box, text="🚀 Tốc Độ Toàn Cục: 100% (1.0x)",
            font=ctk.CTkFont(size=12, weight="bold")
        )
        self.lbl_speed_override.pack(anchor="w")

        self.slider_speed_override = ctk.CTkSlider(
            spd_box, from_=10, to=200, number_of_steps=19,
            command=self._on_speed_override_changed
        )
        self.slider_speed_override.set(100)
        self.slider_speed_override.pack(fill="x", pady=(2, 0))

        # Cột phải: 2 Thanh đo tiến trình
        prog_box = ctk.CTkFrame(self.seq_monitor_frame, fg_color="transparent")
        prog_box.grid(row=0, column=1, sticky="nsew", padx=8, pady=4)

        self.lbl_tier1_prog = ctk.CTkLabel(
            prog_box, text="📊 Tổng tiến độ: Sẵn sàng",
            font=ctk.CTkFont(size=11, weight="bold")
        )
        self.lbl_tier1_prog.pack(anchor="w")

        self.prog_bar_total = ctk.CTkProgressBar(prog_box, height=8)
        self.prog_bar_total.set(0.0)
        self.prog_bar_total.pack(fill="x", pady=(2, 4))

        self.lbl_tier2_prog = ctk.CTkLabel(
            prog_box, text="⏱️ Bước hiện tại: 0.0s / 0.0s",
            font=ctk.CTkFont(size=11), text_color="#A0A0A0"
        )
        self.lbl_tier2_prog.pack(anchor="w")

        self.prog_bar_step = ctk.CTkProgressBar(prog_box, height=8, progress_color="#2EA043")
        self.prog_bar_step.set(0.0)
        self.prog_bar_step.pack(fill="x", pady=(2, 0))

        # 3. Khung cuộn danh sách các bước
        self.seq_list_frame = ctk.CTkScrollableFrame(
            self.tab_sequencer,
            label_text="DANH SÁCH CÁC BƯỚC CHUYỂN ĐỘNG (S-CURVE TRAJECTORY KEYFRAMES)"
        )
        self.seq_list_frame.grid(row=2, column=0, sticky="nsew", padx=5, pady=4)
        self.seq_list_frame.grid_columnconfigure(0, weight=1)

        self.step_rows: List[ctk.CTkFrame] = []
        self.selected_step_idx = -1

        # 4. Thanh điều khiển phát chuyên nghiệp dưới cùng
        self.seq_playback_frame = ctk.CTkFrame(self.tab_sequencer)
        self.seq_playback_frame.grid(row=3, column=0, sticky="ew", padx=5, pady=(4, 4))

        self.play_once_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="▶️ Chạy 1 Lần",
            font=ctk.CTkFont(weight="bold"),
            fg_color="#2EA043",
            width=105,
            command=lambda: self._seq_play(loop=False)
        )
        self.play_once_btn.pack(side="left", padx=4, pady=6)

        self.play_loop_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="🔁 Lặp",
            font=ctk.CTkFont(weight="bold"),
            fg_color="#D29922",
            width=80,
            command=lambda: self._seq_play(loop=True)
        )
        self.play_loop_btn.pack(side="left", padx=4, pady=6)

        self.pause_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="⏸️ Tạm Dừng",
            width=90,
            fg_color="#1f538d",
            command=self._seq_pause
        )
        self.pause_btn.pack(side="left", padx=4, pady=6)

        self.resume_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="▶️ Tiếp Tục",
            width=90,
            fg_color="#17a2b8",
            command=self._seq_resume
        )
        self.resume_btn.pack(side="left", padx=4, pady=6)

        self.step_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="⏭️ Bước Này",
            width=90,
            fg_color="#6f42c1",
            command=self._seq_play_single
        )
        self.step_btn.pack(side="left", padx=4, pady=6)

        self.seq_stop_btn = ctk.CTkButton(
            self.seq_playback_frame,
            text="⏹️ Dừng",
            font=ctk.CTkFont(weight="bold"),
            fg_color="#DA3633",
            width=80,
            command=self._seq_stop
        )
        self.seq_stop_btn.pack(side="left", padx=4, pady=6)

        self.seq_status_label = ctk.CTkLabel(
            self.seq_playback_frame,
            text="Trạng thái: Sẵn sàng",
            font=ctk.CTkFont(size=12, weight="bold")
        )
        self.seq_status_label.pack(side="right", padx=10)

    def _build_tab_flasher(self):
        """Xây dựng giao diện công cụ nạp Firmware trực tiếp (Tab 3)."""
        self.tab_flasher.grid_columnconfigure(0, weight=1)
        self.tab_flasher.grid_rowconfigure(0, weight=0)
        self.tab_flasher.grid_rowconfigure(1, weight=0)
        self.tab_flasher.grid_rowconfigure(2, weight=0)
        self.tab_flasher.grid_rowconfigure(3, weight=1)

        # Card 1: Chọn File Firmware (.bin)
        file_card = ctk.CTkFrame(self.tab_flasher)
        file_card.grid(row=0, column=0, sticky="ew", padx=10, pady=8)
        file_card.grid_columnconfigure(1, weight=1)

        ctk.CTkLabel(file_card, text="📦 File Firmware (.bin):", font=ctk.CTkFont(size=12, weight="bold")).grid(row=0, column=0, padx=10, pady=10, sticky="w")

        default_bin = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".pio", "build", "esp32-s3-devkitc-1", "firmware.bin"))
        self.bin_path_entry = ctk.CTkEntry(file_card, font=ctk.CTkFont(size=12))
        if os.path.isfile(default_bin):
            self.bin_path_entry.insert(0, default_bin)
        self.bin_path_entry.grid(row=0, column=1, sticky="ew", padx=6, pady=10)

        self.btn_browse_bin = ctk.CTkButton(
            file_card, text="📂 Duyệt File...", width=110,
            command=self._on_browse_bin_file
        )
        self.btn_browse_bin.grid(row=0, column=2, padx=10, pady=10)

        # Card 2: Cấu hình Phương thức Nạp
        cfg_card = ctk.CTkFrame(self.tab_flasher)
        cfg_card.grid(row=1, column=0, sticky="ew", padx=10, pady=4)
        cfg_card.grid_columnconfigure(0, weight=1)
        cfg_card.grid_columnconfigure(1, weight=1)

        self.flash_mode_var = ctk.StringVar(value="OTA")

        # Cột trái: Wi-Fi SoftAP OTA
        ota_subframe = ctk.CTkFrame(cfg_card, fg_color="transparent")
        ota_subframe.grid(row=0, column=0, padx=10, pady=10, sticky="nsew")

        self.rb_ota = ctk.CTkRadioButton(
            ota_subframe, text="⚡ Nạp Không Dây qua Wi-Fi OTA",
            variable=self.flash_mode_var, value="OTA",
            font=ctk.CTkFont(size=13, weight="bold")
        )
        self.rb_ota.pack(anchor="w", pady=(0, 6))

        self.ota_info_label = ctk.CTkLabel(
            ota_subframe,
            text="• Địa chỉ ESP32: 192.168.4.1:3232\n• Mật khẩu xác thực: admin123\n• Tự động ngắt xung Servo an toàn khi nạp",
            justify="left", font=ctk.CTkFont(size=11), text_color="#A0A0A0"
        )
        self.ota_info_label.pack(anchor="w", padx=20)

        # Cột phải: Cáp USB Serial
        usb_subframe = ctk.CTkFrame(cfg_card, fg_color="transparent")
        usb_subframe.grid(row=0, column=1, padx=10, pady=10, sticky="nsew")

        self.rb_usb = ctk.CTkRadioButton(
            usb_subframe, text="🔌 Nạp qua Cáp USB Serial (esptool)",
            variable=self.flash_mode_var, value="USB",
            font=ctk.CTkFont(size=13, weight="bold")
        )
        self.rb_usb.pack(anchor="w", pady=(0, 6))

        baud_row = ctk.CTkFrame(usb_subframe, fg_color="transparent")
        baud_row.pack(anchor="w", padx=20)
        ctk.CTkLabel(baud_row, text="Tốc độ:", font=ctk.CTkFont(size=11)).pack(side="left", padx=(0, 6))
        self.flash_baud_combo = ctk.CTkComboBox(baud_row, values=["921600", "460800", "115200"], width=100)
        self.flash_baud_combo.set("921600")
        self.flash_baud_combo.pack(side="left")

        # Card 3: Điều khiển & Tiến trình
        ctrl_card = ctk.CTkFrame(self.tab_flasher)
        ctrl_card.grid(row=2, column=0, sticky="ew", padx=10, pady=8)

        btn_row = ctk.CTkFrame(ctrl_card, fg_color="transparent")
        btn_row.pack(fill="x", padx=10, pady=(8, 4))

        self.btn_start_flash = ctk.CTkButton(
            btn_row, text="⚡ Bắt Đầu Nạp Firmware",
            font=ctk.CTkFont(size=13, weight="bold"),
            fg_color="#2EA043", hover_color="#238636", height=36,
            command=self._on_start_flash_clicked
        )
        self.btn_start_flash.pack(side="left", padx=(0, 8), fill="x", expand=True)

        self.btn_cancel_flash = ctk.CTkButton(
            btn_row, text="⏹️ Hủy Nạp",
            font=ctk.CTkFont(size=13, weight="bold"),
            fg_color="#DA3633", hover_color="#B62324", height=36, width=100,
            command=self._on_cancel_flash_clicked, state="disabled"
        )
        self.btn_cancel_flash.pack(side="left")

        self.flash_prog_bar = ctk.CTkProgressBar(ctrl_card, height=14)
        self.flash_prog_bar.set(0.0)
        self.flash_prog_bar.pack(fill="x", padx=10, pady=6)

        self.flash_status_label = ctk.CTkLabel(
            ctrl_card, text="Sẵn sàng nạp firmware",
            font=ctk.CTkFont(size=12, weight="bold")
        )
        self.flash_status_label.pack(pady=(0, 6))

        # Card 4: Flasher Log
        log_frame = ctk.CTkFrame(self.tab_flasher)
        log_frame.grid(row=3, column=0, sticky="nsew", padx=10, pady=(0, 8))
        log_frame.grid_rowconfigure(1, weight=1)
        log_frame.grid_columnconfigure(0, weight=1)

        ctk.CTkLabel(log_frame, text="📋 NHẬT KÝ TIẾN TRÌNH NẠP (FLASHER LOG)", font=ctk.CTkFont(size=11, weight="bold")).grid(row=0, column=0, sticky="w", padx=8, pady=(4, 2))

        self.flasher_log_box = ctk.CTkTextbox(log_frame, wrap="none", font=ctk.CTkFont(family="Consolas", size=11))
        self.flasher_log_box.grid(row=1, column=0, sticky="nsew", padx=6, pady=(0, 6))

    def _build_bottom_console(self):
        """Xây dựng Live Terminal Console phía dưới cùng."""
        self.console_card = ctk.CTkFrame(self.main_container, height=150)
        self.console_card.grid(row=1, column=0, sticky="ew", padx=0, pady=0)
        self.console_card.grid_columnconfigure(0, weight=1)

        # Header Console
        self.console_header = ctk.CTkFrame(self.console_card, fg_color="transparent")
        self.console_header.pack(fill="x", padx=8, pady=(4, 2))

        ctk.CTkLabel(self.console_header, text="💻 LIVE TERMINAL CONSOLE", font=ctk.CTkFont(size=12, weight="bold")).pack(side="left")

        self.autoscroll_var = ctk.BooleanVar(value=True)
        self.autoscroll_cb = ctk.CTkCheckBox(self.console_header, text="Tự cuộn", variable=self.autoscroll_var, font=ctk.CTkFont(size=11))
        self.autoscroll_cb.pack(side="right", padx=8)

        self.clear_btn = ctk.CTkButton(self.console_header, text="Xóa Log", width=60, font=ctk.CTkFont(size=11), command=self._clear_console)
        self.clear_btn.pack(side="right", padx=4)

        # Khung văn bản log
        self.console_box = ctk.CTkTextbox(self.console_card, height=110, font=ctk.CTkFont(family="Consolas", size=11))
        self.console_box.pack(fill="both", padx=8, pady=(0, 6), expand=True)

    # ==========================================
    # LOGIC KẾT NỐI & ĐIỀU KHIỂN
    # ==========================================
    def _refresh_serial_ports(self):
        ports = CommunicationManager.list_serial_ports()
        if ports:
            self.port_combo.configure(values=ports)
            self.port_combo.set(ports[0])
        else:
            self.port_combo.configure(values=["Không tìm thấy COM"])
            self.port_combo.set("Không tìm thấy COM")

    def _on_conn_mode_changed(self, mode: str):
        if mode == "USB Serial":
            self.wifi_frame.pack_forget()
            self.serial_frame.pack(fill="x", padx=8, pady=4)
        else:
            self.serial_frame.pack_forget()
            self.wifi_frame.pack(fill="x", padx=8, pady=4)

    def _toggle_connection(self):
        if self.comm.is_connected():
            self.comm.disconnect()
        else:
            mode = self.conn_mode_seg.get()
            if mode == "USB Serial":
                selected_port = self.port_combo.get()
                if "Không tìm thấy" in selected_port:
                    messagebox.showwarning("Cảnh báo", "Vui lòng cắm cáp USB ESP32 và nhấn nút làm mới cổng COM.")
                    return
                self.comm.connect_serial(selected_port)
            else:
                self.comm.connect_wifi("192.168.4.1", 8080)

    def _on_connection_status(self, is_connected: bool, info: str):
        if is_connected:
            self.connect_btn.configure(text="Ngắt Kết Nối", fg_color="#DA3633", hover_color="#B62324")
            self.status_label.configure(text=f"🟢 {info}")
        else:
            self.connect_btn.configure(text="Kết Nối Thiết Bị", fg_color="#2EA043", hover_color="#238636")
            self.status_label.configure(text="🔴 Chưa kết nối")

    def _on_motor_angle_changed(self, motor_idx: int, angle: int):
        self.current_angles[motor_idx - 1] = angle
        self.comm.send_set_motor(motor_idx, angle)

    def _on_motor_step_button(self, motor_idx: int, delta: int):
        new_angle = max(15, min(255, self.current_angles[motor_idx - 1] + delta))
        self.motor_cards[motor_idx - 1].set_angle_ui(new_angle, send_cmd=True)

    def _on_motor_select_toggled(self, motor_idx: int, is_selected: bool):
        """Xử lý khi người dùng tick/untick chọn motor."""
        selections = [c.is_selected_val.get() for c in self.motor_cards]
        if not any(selections):
            self.motor_cards[motor_idx - 1].set_selected_ui(True)
            selections[motor_idx - 1] = True
        self.comm.send_set_selection(selections[0], selections[1], selections[2], selections[3])

    def _on_select_all_motors(self):
        """Chọn tất cả 4 động cơ."""
        for c in self.motor_cards:
            c.set_selected_ui(True)
        self.comm.send_set_selection(True, True, True, True)

    def _on_select_only_m1(self):
        """Chỉ chọn duy nhất Motor 1."""
        for i, c in enumerate(self.motor_cards):
            c.set_selected_ui(i == 0)
        self.comm.send_set_selection(True, False, False, False)

    def _on_group_step(self, delta: int):
        """Gửi lệnh tăng/giảm góc tương đối cho cả nhóm (STEP:+5 hoặc STEP:-5)."""
        self.comm.send_step_relative(delta)

    def _on_group_set_angle(self, angle: int):
        """SW-19: Đặt góc tuyệt đối cho toàn bộ các motor đang được chọn bằng duy nhất 1 lệnh SETGROUP."""
        for c in self.motor_cards:
            if c.is_selected_val.get():
                c.set_angle_ui(angle, send_cmd=False)
        self.comm.send_set_group(angle)

    def _set_all_angles(self, angle: int):
        for card in self.motor_cards:
            card.set_angle_ui(angle, send_cmd=False)
        self.current_angles = [angle] * 4
        self.comm.send_set_all(self.current_angles)

    def _on_motor_timed_move(self, motor_idx: int, target_angle: int, duration_ms: int):
        """Gửi lệnh chạy 1 motor theo thời gian thực thi (S-Curve)."""
        if not self.comm.is_connected():
            self._log_local("[WARNING] Chưa kết nối thiết bị! Không thể gửi lệnh MOVE.", is_tx=False)
            return
        self.comm.send_move_timed(motor_idx, target_angle, duration_ms)

    def _on_stop_move_requested(self):
        """Gửi lệnh dừng chuyển động nội suy ngay lập tức."""
        if not self.comm.is_connected():
            return
        self.comm.send_stop_move()

    def _on_speed_preset_selected(self, val: str):
        """Thay đổi tốc độ chuyển động S-Curve mặc định."""
        if "30" in val:
            spd = 30
        elif "120" in val:
            spd = 120
        else:
            spd = 60
        if self.comm.is_connected():
            self.comm.send_set_speed(spd)

    def _toggle_system_mode(self):
        new_mode = "AUTO" if self.current_mode == "MAN" else "MAN"
        self.comm.send_mode(new_mode)

    def _on_estop_clicked(self):
        self.sequencer.stop()
        self.comm.send_estop()
        messagebox.showwarning("E-STOP", "Đã kích hoạt Dừng Khẩn Cấp (E-Stop Latched). Bấm S7 trên HMI hoặc gửi lệnh RESET_ESTOP để mở lại.")

    def _toggle_theme(self):
        if self.theme_switch.get() == 1:
            ctk.set_appearance_mode("Dark")
        else:
            ctk.set_appearance_mode("Light")

    # ==========================================
    # LOGIC TELEMETRY & LOG
    # ==========================================
    def _on_telemetry_received(self, angles: List[int], selected_motor: int, mode_str: str):
        """Xử lý đồng bộ 2 chiều từ ESP32 sang giao diện Python."""
        self.current_angles = angles[:4]
        self.selected_mask = selected_motor
        self.current_mode = mode_str.upper()

        # Cập nhật các Motor Card theo góc và bitmask chọn
        for i, card in enumerate(self.motor_cards):
            card.set_angle_ui(angles[i], send_cmd=False)
            is_selected = bool(self.selected_mask & (1 << i))
            card.set_selected_ui(is_selected)

        # Cập nhật nhãn nút Mode
        self.mode_btn.configure(text=f"Chế Độ: {self.current_mode}")

    def _on_log_message(self, message: str, is_tx: bool):
        timestamp = datetime.datetime.now().strftime("%H:%M:%S")
        log_line = f"[{timestamp}] {message}\n"
        self.console_box.insert("end", log_line)
        if self.autoscroll_var.get():
            self.console_box.see("end")

    def _clear_console(self):
        self.console_box.delete("1.0", "end")

    def _ui_poll_loop(self):
        # SW-16 & SW-18: Đọc toàn bộ sự kiện từ rx_queue để cập nhật UI an toàn trên main thread
        while not self.comm.rx_queue.empty():
            try:
                event = self.comm.rx_queue.get_nowait()
                event_type = event[0]
                if event_type == "telemetry":
                    _, angles, mask, mode_str = event
                    self._on_telemetry_received(angles, mask, mode_str)
                elif event_type == "log":
                    _, message, is_tx = event
                    self._on_log_message(message, is_tx)
                elif event_type == "status":
                    _, is_connected, info = event
                    self._on_connection_status(is_connected, info)
                elif event_type == "flash_progress":
                    _, percent, status_text = event
                    self.flash_prog_bar.set(percent)
                    self.flash_status_label.configure(text=status_text)
                elif event_type == "flash_log":
                    _, line = event
                    self.flasher_log_box.insert("end", line + "\n")
                    self.flasher_log_box.see("end")
                elif event_type == "flash_finished":
                    _, success, msg = event
                    self.btn_start_flash.configure(state="normal")
                    self.btn_cancel_flash.configure(state="disabled")
                    if success:
                        messagebox.showinfo("Nạp Firmware", f"🎉 Nạp firmware thành công!\n{msg}")
                    else:
                        messagebox.showerror("Lỗi Nạp Firmware", f"❌ Nạp firmware thất bại!\n{msg}")
            except Exception:
                break

        self.after(25, self._ui_poll_loop)

    def _on_browse_bin_file(self):
        file_path = filedialog.askopenfilename(
            title="Chọn file Firmware (.bin)",
            filetypes=[("Binary Firmware", "*.bin"), ("All Files", "*.*")]
        )
        if file_path:
            self.bin_path_entry.delete(0, "end")
            self.bin_path_entry.insert(0, file_path)

    def _on_start_flash_clicked(self):
        bin_path = self.bin_path_entry.get().strip()
        if not bin_path or not os.path.isfile(bin_path):
            messagebox.showerror("Lỗi", "Vui lòng chọn file firmware .bin hợp lệ!")
            return

        mode = FlashingMode.OTA_WIFI if self.flash_mode_var.get() == "OTA" else FlashingMode.USB_SERIAL

        if self.comm.is_connected():
            self._log_local("[FLASHER] Tự động ngắt kết nối điều khiển để nhường cổng nạp...", is_tx=False)
            self.comm.disconnect()

        port = self.port_combo.get() if mode == FlashingMode.USB_SERIAL else ""
        baudrate = int(self.flash_baud_combo.get()) if mode == FlashingMode.USB_SERIAL else 921600

        self.btn_start_flash.configure(state="disabled")
        self.btn_cancel_flash.configure(state="normal")
        self.flash_prog_bar.set(0.0)
        self.flasher_log_box.delete("1.0", "end")

        self.flasher.start_flash(
            mode=mode,
            bin_path=bin_path,
            port=port,
            baudrate=baudrate
        )

    def _on_cancel_flash_clicked(self):
        self.flasher.cancel()

    def _on_flash_progress(self, percent: float, status_text: str):
        self.comm.rx_queue.put(("flash_progress", percent, status_text))

    def _on_flash_log(self, line: str):
        self.comm.rx_queue.put(("flash_log", line))

    def _on_flash_finished(self, success: bool, message: str):
        self.comm.rx_queue.put(("flash_finished", success, message))

    # ==========================================
    # LOGIC MOTION SEQUENCER (TAB 2 - v7.2)
    # ==========================================
    def _on_speed_override_changed(self, val: float):
        percent = int(val)
        ratio = percent / 100.0
        self.lbl_speed_override.configure(text=f"🚀 Tốc Độ Toàn Cục: {percent}% ({ratio:.1f}x)")
        self.sequencer.set_speed_override(ratio)

    def _render_sequencer_list(self):
        """Vẽ lại bảng danh sách các bước chuyển động chuẩn v7.2."""
        for row in self.step_rows:
            row.destroy()
        self.step_rows.clear()

        for idx, step in enumerate(self.sequencer.steps):
            is_sel = (idx == self.selected_step_idx)
            row_frame = ctk.CTkFrame(
                self.seq_list_frame,
                fg_color="#1f538d" if is_sel else ("#2b2b2b" if ctk.get_appearance_mode() == "Dark" else "#e0e0e0")
            )
            row_frame.pack(fill="x", padx=4, pady=3)

            # Bắt sự kiện chọn bước
            row_frame.bind("<Button-1>", lambda e, i=idx: self._select_step(i))

            lbl_step = ctk.CTkLabel(row_frame, text=f"#{step.step_num}", width=35, font=ctk.CTkFont(weight="bold"))
            lbl_step.pack(side="left", padx=4)
            lbl_step.bind("<Button-1>", lambda e, i=idx: self._select_step(i))

            angles_str = f"M1:{step.angles[0]}° M2:{step.angles[1]}° M3:{step.angles[2]}° M4:{step.angles[3]}°"
            lbl_angles = ctk.CTkLabel(row_frame, text=angles_str, width=250, anchor="w", font=ctk.CTkFont(size=12, weight="bold"))
            lbl_angles.pack(side="left", padx=6)
            lbl_angles.bind("<Button-1>", lambda e, i=idx: self._select_step(i))

            move_s = step.move_time_ms / 1000.0
            pause_s = step.pause_time_ms / 1000.0
            lbl_timing = ctk.CTkLabel(
                row_frame,
                text=f"🚀 {move_s:.1f}s | ⏱️ {pause_s:.1f}s",
                width=120, font=ctk.CTkFont(size=11)
            )
            lbl_timing.pack(side="left", padx=4)
            lbl_timing.bind("<Button-1>", lambda e, i=idx: self._select_step(i))

            lbl_note = ctk.CTkLabel(row_frame, text=step.note or "-", anchor="w", font=ctk.CTkFont(slant="italic"))
            lbl_note.pack(side="left", padx=6, expand=True, fill="x")
            lbl_note.bind("<Button-1>", lambda e, i=idx: self._select_step(i))

            # Nút gửi thử bước này theo quỹ đạo S-Curve
            send_btn = ctk.CTkButton(
                row_frame,
                text="⚡ Thử S-Curve",
                width=85,
                font=ctk.CTkFont(size=11),
                command=lambda s=step: self.comm.send_move_multi_timed(
                    s.angles[0], s.angles[1], s.angles[2], s.angles[3], s.move_time_ms
                )
            )
            send_btn.pack(side="right", padx=6, pady=4)

            self.step_rows.append(row_frame)

    def _select_step(self, idx: int):
        self.selected_step_idx = idx
        self._render_sequencer_list()

    def _seq_capture_current_pose(self):
        """Chụp góc 4 motor hiện tại vào danh sách."""
        step = self.sequencer.add_step(
            angles=list(self.current_angles),
            move_time_ms=2000,
            pause_time_ms=1000,
            note=f"Tư thế chụp ({', '.join(str(a) for a in self.current_angles)})"
        )
        self.selected_step_idx = len(self.sequencer.steps) - 1
        self._render_sequencer_list()

    def _seq_delete_selected_step(self):
        if 0 <= self.selected_step_idx < len(self.sequencer.steps):
            self.sequencer.delete_step(self.selected_step_idx)
            self.selected_step_idx = min(self.selected_step_idx, len(self.sequencer.steps) - 1)
            self._render_sequencer_list()

    def _seq_move_up(self):
        if self.selected_step_idx > 0:
            self.sequencer.move_step_up(self.selected_step_idx)
            self.selected_step_idx -= 1
            self._render_sequencer_list()

    def _seq_move_down(self):
        if 0 <= self.selected_step_idx < len(self.sequencer.steps) - 1:
            self.sequencer.move_step_down(self.selected_step_idx)
            self.selected_step_idx += 1
            self._render_sequencer_list()

    def _seq_play(self, loop: bool = False):
        if not self.sequencer.steps:
            messagebox.showinfo("Thông báo", "Danh sách kịch bản đang trống! Hãy thêm hoặc chụp các bước.")
            return

        mode_name = "Lặp tuần hoàn" if loop else "1 lần"
        self.seq_status_label.configure(text=f"Trạng thái: Đang phát ({mode_name})", text_color="#2EA043")

        def on_step_change(idx, step):
            self.after(0, lambda: self._highlight_playing_step(idx, step))

        def on_progress(step_num, total_steps, phase_name, elapsed_s, duration_s, overall_pct):
            self.after(0, lambda: self._update_seq_progress(step_num, total_steps, phase_name, elapsed_s, duration_s, overall_pct))

        def on_finish():
            self.after(0, self._on_seq_finished)

        self.sequencer.play(
            loop=loop,
            on_step_change=on_step_change,
            on_progress=on_progress,
            on_finish=on_finish
        )

    def _seq_play_single(self):
        if not self.sequencer.steps:
            return
        idx = max(0, self.selected_step_idx)
        self.selected_step_idx = idx
        self.seq_status_label.configure(text=f"Trạng thái: Chạy Bước #{idx + 1}", text_color="#6f42c1")

        def on_step_change(i, step):
            self.after(0, lambda: self._highlight_playing_step(i, step))

        def on_progress(step_num, total_steps, phase_name, elapsed_s, duration_s, overall_pct):
            self.after(0, lambda: self._update_seq_progress(step_num, total_steps, phase_name, elapsed_s, duration_s, overall_pct))

        def on_finish():
            self.after(0, self._on_seq_finished)

        self.sequencer.play(
            loop=False,
            single_step_idx=idx,
            on_step_change=on_step_change,
            on_progress=on_progress,
            on_finish=on_finish
        )

    def _seq_pause(self):
        self.sequencer.pause()
        self.seq_status_label.configure(text="Trạng thái: Tạm dừng (Paused)", text_color="#17a2b8")

    def _seq_resume(self):
        self.sequencer.resume()
        self.seq_status_label.configure(text="Trạng thái: Đang phát tiếp", text_color="#2EA043")

    def _update_seq_progress(self, step_num: int, total_steps: int,
                             phase_name: str, elapsed_s: float, duration_s: float, overall_pct: float):
        self.prog_bar_total.set(overall_pct)
        self.lbl_tier1_prog.configure(text=f"📊 Tiến độ: Bước {step_num}/{total_steps} ({int(overall_pct * 100)}%)")

        step_pct = min(1.0, elapsed_s / max(0.01, duration_s))
        self.prog_bar_step.set(step_pct)
        self.lbl_tier2_prog.configure(
            text=f"{phase_name}: {elapsed_s:.1f}s / {duration_s:.1f}s ({int(step_pct * 100)}%)"
        )

    def _highlight_playing_step(self, idx: int, step: KeyframeStep):
        self._select_step(idx)
        self.seq_status_label.configure(
            text=f"Đang chạy Bước #{step.step_num}/{len(self.sequencer.steps)}"
        )

    def _on_seq_finished(self):
        self.seq_status_label.configure(text="Trạng thái: Hoàn tất", text_color="#3B8ED0")
        self.prog_bar_total.set(1.0)
        self.prog_bar_step.set(1.0)
        self.lbl_tier1_prog.configure(text="📊 Tiến độ: Hoàn tất 100%")
        self.lbl_tier2_prog.configure(text="⏱️ Đã kết thúc chu kỳ")

    def _seq_stop(self):
        self.sequencer.stop()
        self.seq_status_label.configure(text="Trạng thái: Đã dừng", text_color="#DA3633")
        self.prog_bar_total.set(0.0)
        self.prog_bar_step.set(0.0)
        self.lbl_tier1_prog.configure(text="📊 Tổng tiến độ: Đã dừng")
        self.lbl_tier2_prog.configure(text="⏱️ 0.0s / 0.0s")

    def _seq_save_json(self):
        filepath = filedialog.asksaveasfilename(
            defaultextension=".json",
            filetypes=[("JSON Files", "*.json")],
            initialdir=os.path.join(os.path.dirname(__file__), "presets"),
            title="Lưu kịch bản chuyển động"
        )
        if filepath:
            filename = os.path.splitext(os.path.basename(filepath))[0]
            if self.sequencer.save_to_json(filepath, sequence_name=filename):
                messagebox.showinfo("Thành công", f"Đã lưu kịch bản vào {os.path.basename(filepath)}")

    def _seq_load_json(self):
        filepath = filedialog.askopenfilename(
            filetypes=[("JSON Files", "*.json")],
            initialdir=os.path.join(os.path.dirname(__file__), "presets"),
            title="Mở kịch bản chuyển động"
        )
        if filepath:
            ok, name = self.sequencer.load_from_json(filepath)
            if ok:
                self.selected_step_idx = 0 if self.sequencer.steps else -1
                self._render_sequencer_list()
                messagebox.showinfo("Thành công", f"Đã tải kịch bản: {name} ({len(self.sequencer.steps)} bước)")

    def _load_initial_preset(self):
        default_path = os.path.join(os.path.dirname(__file__), "presets", "default_pose.json")
        if os.path.exists(default_path):
            self.sequencer.load_from_json(default_path)
            self._render_sequencer_list()

    def _on_closing(self):
        self.sequencer.stop()
        self.comm.disconnect()
        self.destroy()


if __name__ == "__main__":
    app = App()
    app.mainloop()
