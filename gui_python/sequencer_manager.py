"""
Sequencer Manager Module for Industrial Time-Based Trajectory Planner (v7.2).
Handles S-Curve Coordinated Multi-Axis Movement, Dual-Phase Timing (Move/Pause),
Global Speed Override, and Continuous Path Blending.
"""

import json
import time
import threading
from typing import List, Dict, Any, Optional, Callable, Tuple
from comm_manager import CommunicationManager


class KeyframeStep:
    """Đại diện cho 1 bước chuyển động trong chuỗi kịch bản robot."""
    def __init__(self, step_num: int, angles: List[int],
                 move_time_ms: int = 2000, pause_time_ms: int = 1000,
                 note: str = ""):
        self.step_num = step_num
        self.angles = [max(15, min(255, int(a))) for a in angles[:4]]
        while len(self.angles) < 4:
            self.angles.append(135)
        self.move_time_ms = max(200, min(60000, int(move_time_ms)))
        self.pause_time_ms = max(0, min(60000, int(pause_time_ms)))
        self.note = str(note)

    @property
    def total_duration_ms(self) -> int:
        return self.move_time_ms + self.pause_time_ms

    def to_dict(self) -> Dict[str, Any]:
        return {
            "step": self.step_num,
            "angles": self.angles,
            "move_time_ms": self.move_time_ms,
            "pause_time_ms": self.pause_time_ms,
            "note": self.note
        }

    @staticmethod
    def from_dict(data: Dict[str, Any], step_num: int) -> 'KeyframeStep':
        angles = data.get("angles", [135, 135, 135, 135])
        # Tương thích ngược: nếu file cũ có delay_ms thì tách thành move và pause
        if "move_time_ms" in data:
            move_ms = data.get("move_time_ms", 2000)
            pause_ms = data.get("pause_time_ms", 1000)
        else:
            delay = data.get("delay_ms", 1500)
            move_ms = max(500, int(delay * 0.7))
            pause_ms = max(0, int(delay * 0.3))

        note = data.get("note", "")
        return KeyframeStep(step_num, angles, move_ms, pause_ms, note)


class MotionSequencer:
    def __init__(self, comm_manager: CommunicationManager):
        self.comm_manager = comm_manager
        self.steps: List[KeyframeStep] = []
        self.is_running = False
        self.is_paused = False
        self.is_looping = False
        self.speed_override = 1.0  # 0.1 -> 2.0 (10% -> 200%)
        self.current_step_index = -1
        self.play_thread: Optional[threading.Thread] = None
        self._stop_event = threading.Event()
        self._pause_event = threading.Event()
        self._pause_event.set()  # Set = Chạy, Clear = Tạm dừng

    def set_speed_override(self, ratio: float):
        """Đặt tỷ lệ tốc độ toàn cục (0.1 -> 2.0)."""
        self.speed_override = max(0.1, min(2.0, float(ratio)))

    def add_step(self, angles: List[int], move_time_ms: int = 2000,
                 pause_time_ms: int = 1000, note: str = "") -> KeyframeStep:
        """Thêm một bước vị trí mới vào cuối danh sách."""
        step_num = len(self.steps) + 1
        new_step = KeyframeStep(step_num, angles, move_time_ms, pause_time_ms, note)
        self.steps.append(new_step)
        return new_step

    def update_step(self, index: int, angles: List[int],
                    move_time_ms: int, pause_time_ms: int, note: str) -> bool:
        """Cập nhật thông số của một bước cụ thể."""
        if 0 <= index < len(self.steps):
            self.steps[index].angles = [max(15, min(255, int(a))) for a in angles[:4]]
            self.steps[index].move_time_ms = max(200, min(60000, int(move_time_ms)))
            self.steps[index].pause_time_ms = max(0, min(60000, int(pause_time_ms)))
            self.steps[index].note = note
            return True
        return False

    def delete_step(self, index: int) -> bool:
        """Xóa một bước khỏi danh sách và đánh lại số thứ tự."""
        if 0 <= index < len(self.steps):
            self.steps.pop(index)
            self._reindex_steps()
            return True
        return False

    def move_step_up(self, index: int) -> bool:
        """Di chuyển bước lên trên."""
        if 1 <= index < len(self.steps):
            self.steps[index - 1], self.steps[index] = self.steps[index], self.steps[index - 1]
            self._reindex_steps()
            return True
        return False

    def move_step_down(self, index: int) -> bool:
        """Di chuyển bước xuống dưới."""
        if 0 <= index < len(self.steps) - 1:
            self.steps[index + 1], self.steps[index] = self.steps[index], self.steps[index + 1]
            self._reindex_steps()
            return True
        return False

    def clear_all_steps(self):
        """Xóa toàn bộ kịch bản."""
        self.stop()
        self.steps.clear()

    def _reindex_steps(self):
        for i, step in enumerate(self.steps):
            step.step_num = i + 1

    def save_to_json(self, filepath: str, sequence_name: str = "Custom_Sequence") -> bool:
        """Xuất danh sách kịch bản ra file JSON chuẩn v7.2."""
        try:
            payload = {
                "sequence_name": sequence_name,
                "servo_type": "RDS51150_270deg",
                "total_steps": len(self.steps),
                "created_at": time.strftime("%Y-%m-%d %H:%M:%S"),
                "steps": [s.to_dict() for s in self.steps]
            }
            with open(filepath, 'w', encoding='utf-8') as f:
                json.dump(payload, f, indent=2, ensure_ascii=False)
            return True
        except Exception:
            return False

    def load_from_json(self, filepath: str) -> Tuple[bool, str]:
        """Tải danh sách kịch bản từ file JSON."""
        try:
            self.stop()
            with open(filepath, 'r', encoding='utf-8') as f:
                payload = json.load(f)
            steps_data = payload.get("steps", [])
            self.steps.clear()
            for i, item in enumerate(steps_data):
                self.steps.append(KeyframeStep.from_dict(item, i + 1))
            seq_name = payload.get("sequence_name", "Loaded_Sequence")
            return True, seq_name
        except Exception as e:
            return False, str(e)

    def play(self, loop: bool = False, single_step_idx: Optional[int] = None,
             on_step_change: Optional[Callable[[int, KeyframeStep], None]] = None,
             on_progress: Optional[Callable[[int, int, str, float, float, float], None]] = None,
             on_finish: Optional[Callable[[], None]] = None):
        """Bắt đầu chạy kịch bản (toàn bộ, lặp hoặc đơn bước)."""
        if not self.steps:
            return
        self.stop()

        self.is_running = True
        self.is_paused = False
        self.is_looping = loop
        self._stop_event.clear()
        self._pause_event.set()

        self.play_thread = threading.Thread(
            target=self._playback_worker,
            args=(loop, single_step_idx, on_step_change, on_progress, on_finish),
            daemon=True
        )
        self.play_thread.start()

    def pause(self):
        """Tạm dừng kịch bản trên cả PC và ESP32."""
        if self.is_running and not self.is_paused:
            self.is_paused = True
            self._pause_event.clear()
            self.comm_manager.send_motion_pause()

    def resume(self):
        """Tiếp tục kịch bản trên cả PC và ESP32."""
        if self.is_running and self.is_paused:
            self.is_paused = False
            self._pause_event.set()
            self.comm_manager.send_motion_resume()

    def stop(self):
        """Dừng phát kịch bản ngay lập tức trên cả PC và ESP32."""
        self.is_running = False
        self.is_paused = False
        self.is_looping = False
        self._stop_event.set()
        self._pause_event.set()
        self.comm_manager.send_motion_stop()
        if self.play_thread and self.play_thread.is_alive():
            self.play_thread.join(timeout=0.5)

    def _playback_worker(self, loop: bool, single_step_idx: Optional[int],
                         on_step_change: Optional[Callable[[int, KeyframeStep], None]],
                         on_progress: Optional[Callable[[int, int, str, float, float, float], None]],
                         on_finish: Optional[Callable[[], None]]):
        total_steps = len(self.steps)

        while not self._stop_event.is_set():
            indices = [single_step_idx] if single_step_idx is not None else list(range(total_steps))

            for idx in indices:
                if self._stop_event.is_set():
                    break

                self.current_step_index = idx
                step = self.steps[idx]

                if on_step_change:
                    on_step_change(idx, step)

                # D34: Speed Override CHỈ scale thời gian di chuyển T_move, GIỮ NGUYÊN thời gian dừng T_pause
                actual_move_ms = max(100, int(step.move_time_ms / self.speed_override))
                actual_pause_ms = step.pause_time_ms  # Không scale T_pause
                move_sec = actual_move_ms / 1000.0
                pause_sec = actual_pause_ms / 1000.0

                motion_id = int(time.time() * 1000) % 900000 + 100000

                # 1. Phát lệnh di chuyển đa khớp nội suy S-Curve kèm motion_id sang ESP32-S3
                self.comm_manager.send_move_multi_timed(
                    step.angles[0], step.angles[1], step.angles[2], step.angles[3],
                    actual_move_ms,
                    motion_id=motion_id
                )

                # 2. Theo dõi Pha Di Chuyển (Move Phase)
                if not self._wait_phase("Di chuyển Quintic", idx, total_steps, move_sec, on_progress):
                    break

                # 3. Theo dõi Pha Dừng Giữ (Pause Phase) nếu pause_ms > 0
                if actual_pause_ms > 0:
                    if not self._wait_phase("Dừng giữ vị trí", idx, total_steps, pause_sec, on_progress):
                        break

            if single_step_idx is not None or not loop:
                break

        self.is_running = False
        self.is_paused = False
        self.current_step_index = -1

        if on_finish:
            on_finish()

    def _wait_phase(self, phase_name: str, step_idx: int, total_steps: int,
                    duration_s: float,
                    on_progress: Optional[Callable[[int, int, str, float, float, float], None]]) -> bool:
        """Chờ một pha với độ chính xác cao, hỗ trợ Tạm Dừng / Tiếp Tục và cập nhật tiến độ."""
        if duration_s <= 0:
            return True

        elapsed = 0.0
        interval = 0.05  # 50ms tick

        while elapsed < duration_s:
            if self._stop_event.is_set():
                return False

            # Xử lý Tạm dừng (Pause)
            while not self._pause_event.is_set():
                if self._stop_event.is_set():
                    return False
                time.sleep(0.05)

            t0 = time.monotonic()
            time.sleep(min(interval, duration_s - elapsed))
            elapsed += (time.monotonic() - t0)

            pct = min(1.0, elapsed / duration_s)
            overall_pct = (step_idx + pct) / float(total_steps)

            if on_progress:
                on_progress(step_idx + 1, total_steps, phase_name, elapsed, duration_s, overall_pct)

        return True
