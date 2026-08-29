"""
Sequencer Manager Module for Keyframe Motion Profiles and JSON Presets.
"""

import json
import time
import threading
from typing import List, Dict, Any, Optional, Callable, Tuple
from comm_manager import CommunicationManager


class KeyframeStep:
    def __init__(self, step_num: int, angles: List[int], delay_ms: int = 1000, note: str = ""):
        self.step_num = step_num
        self.angles = [max(15, min(255, int(a))) for a in angles[:4]]
        while len(self.angles) < 4:
            self.angles.append(135)
        self.delay_ms = max(100, int(delay_ms))
        self.note = str(note)

    def to_dict(self) -> Dict[str, Any]:
        return {
            "step": self.step_num,
            "angles": self.angles,
            "delay_ms": self.delay_ms,
            "note": self.note
        }

    @staticmethod
    def from_dict(data: Dict[str, Any], step_num: int) -> 'KeyframeStep':
        angles = data.get("angles", [135, 135, 135, 135])
        delay_ms = data.get("delay_ms", 1000)
        note = data.get("note", "")
        return KeyframeStep(step_num, angles, delay_ms, note)


class MotionSequencer:
    def __init__(self, comm_manager: CommunicationManager):
        self.comm_manager = comm_manager
        self.steps: List[KeyframeStep] = []
        self.is_running = False
        self.is_looping = False
        self.current_step_index = -1
        self.play_thread: Optional[threading.Thread] = None
        self._stop_event = threading.Event()

    def add_step(self, angles: List[int], delay_ms: int = 1000, note: str = "") -> KeyframeStep:
        """Thêm một bước vị trí mới vào cuối danh sách."""
        step_num = len(self.steps) + 1
        new_step = KeyframeStep(step_num, angles, delay_ms, note)
        self.steps.append(new_step)
        return new_step

    def update_step(self, index: int, angles: List[int], delay_ms: int, note: str) -> bool:
        """Cập nhật thông số của một bước cụ thể."""
        if 0 <= index < len(self.steps):
            self.steps[index].angles = [max(15, min(255, int(a))) for a in angles[:4]]
            self.steps[index].delay_ms = max(100, int(delay_ms))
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
        """Xuất danh sách kịch bản ra file JSON."""
        try:
            payload = {
                "sequence_name": sequence_name,
                "servo_type": "RDS51150_270deg",
                "total_steps": len(self.steps),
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

    def play(self, loop: bool = False,
             on_step_change: Optional[Callable[[int, KeyframeStep], None]] = None,
             on_finish: Optional[Callable[[], None]] = None):
        """Bắt đầu chạy kịch bản trong luồng riêng."""
        if not self.steps:
            return
        self.stop()

        self.is_running = True
        self.is_looping = loop
        self._stop_event.clear()
        self.play_thread = threading.Thread(
            target=self._playback_worker,
            args=(on_step_change, on_finish),
            daemon=True
        )
        self.play_thread.start()

    def stop(self):
        """Dừng phát kịch bản ngay lập tức."""
        self.is_running = False
        self.is_looping = False
        self._stop_event.set()
        if self.play_thread and self.play_thread.is_alive():
            self.play_thread.join(timeout=0.4)
        self.current_step_index = -1

    def _playback_worker(self,
                         on_step_change: Optional[Callable[[int, KeyframeStep], None]],
                         on_finish: Optional[Callable[[], None]]):
        while self.is_running and not self._stop_event.is_set():
            for idx, step in enumerate(self.steps):
                if self._stop_event.is_set():
                    break
                self.current_step_index = idx
                if on_step_change:
                    on_step_change(idx, step)

                # Gửi lệnh đặt góc 4 động cơ
                self.comm_manager.send_set_all(step.angles)

                # SW-22: Tính toán thời gian bằng time.monotonic() chính xác cao, không tích lũy sai số
                wait_time_s = step.delay_ms / 1000.0
                deadline = time.monotonic() + wait_time_s
                while time.monotonic() < deadline:
                    if self._stop_event.is_set():
                        break
                    remaining = deadline - time.monotonic()
                    time.sleep(min(0.02, max(0.001, remaining)))

            if not self.is_looping or self._stop_event.is_set():
                break

        self.is_running = False
        self.current_step_index = -1
        if on_finish:
            on_finish()
