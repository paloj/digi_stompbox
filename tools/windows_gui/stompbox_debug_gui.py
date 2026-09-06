#!/usr/bin/env python3
"""Windows GUI for Digital Stompbox testing and debug workflows."""

from __future__ import annotations

import queue
import re
import statistics
import threading
import time
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

try:
    import serial
    from serial.tools import list_ports

    SERIAL_AVAILABLE = True
except Exception:
    serial = None
    list_ports = None
    SERIAL_AVAILABLE = False


class SerialReader(threading.Thread):
    def __init__(self, ser, output_queue: queue.Queue[str], stop_event: threading.Event):
        super().__init__(daemon=True)
        self.ser = ser
        self.output_queue = output_queue
        self.stop_event = stop_event

    def run(self) -> None:
        while not self.stop_event.is_set():
            try:
                raw = self.ser.readline()
            except Exception as exc:
                self.output_queue.put(f"[GUI] Serial read error: {exc}")
                break

            if not raw:
                continue

            line = raw.decode(errors="ignore").strip()
            if line:
                self.output_queue.put(line)


class OledEmulator:
    SCREEN_ITEMS = {
        "Perform": [],
        "Menu": ["Playback", "Samples", "Crossfade", "Presets", "Inputs", "Output", "Diagnostics", "System"],
        "Playback": ["Mode", "Tempo", "Autoloop", "Quantize", "Return"],
        "Samples": ["Sample 1", "Sample 2", "Browse SD", "Test Sample", "Editor (future)", "Return"],
        "SD Card": ["Refresh Card", "Select File", "Return"],
        "Crossfade": ["Preset", "Same Sample", "Sample 1 to 2", "Sample 2 to 1", "Return"],
        "Presets": ["Load", "Save", "Rename", "Return"],
        "Inputs": ["Main Piezo", "Piezo 2", "Force Sensor", "Calibrate", "Return"],
        "Output": ["Output Gain", "Mono Mix", "DAC Status", "Return"],
        "Diagnostics": ["Input Monitor", "Audio Monitor", "Latency Test", "SD Status", "Firmware Info", "Return"],
        "Sample Test": ["Play Sample 1", "Play Sample 2", "Stop", "Return"],
        "Sample Editor": ["Not Available", "Return"],
        "System": ["Display", "Factory Reset", "Firmware Info", "Return"],
    }
    MAIN_DESTINATIONS = ["Playback", "Samples", "Crossfade", "Presets", "Inputs", "Output", "Diagnostics", "System"]

    def __init__(self, canvas: tk.Canvas, status_var: tk.StringVar):
        self.canvas = canvas
        self.status_var = status_var
        self.screen = "Perform"
        self.selected = 0
        self.mirror_enabled = False
        self.draw()

    def set_mirror_enabled(self, enabled: bool) -> None:
        self.mirror_enabled = enabled
        self.status_var.set("Mirror mode" if enabled else "Simulator mode")

    def move(self, delta: int) -> None:
        if self.mirror_enabled:
            return
        items = self.SCREEN_ITEMS[self.screen]
        if items:
            self.selected = (self.selected + delta) % len(items)
            self.draw()

    def activate(self) -> None:
        if self.mirror_enabled:
            return
        if self.screen == "Perform":
            self.screen, self.selected = "Menu", 0
        elif self.screen == "Menu":
            self.screen, self.selected = self.MAIN_DESTINATIONS[self.selected], 0
        elif self.SCREEN_ITEMS[self.screen][self.selected] == "Return":
            self.screen, self.selected = "Menu", 0
        self.draw()

    def back(self) -> None:
        if self.mirror_enabled:
            return
        self.screen, self.selected = ("Perform", 0) if self.screen == "Menu" else ("Menu", 0)
        self.draw()

    def consume_mirror_frame(self, line: str) -> bool:
        if not line.startswith("OLED|"):
            return False
        fields = line.split("|", 5)
        if len(fields) != 6:
            return True
        try:
            selected = int(fields[2])
        except ValueError:
            return True
        self.draw(title=fields[1], rows=fields[3:6], selected=selected)
        return True

    def draw(self, title: str | None = None, rows: list[str] | None = None, selected: int | None = None) -> None:
        title = title if title is not None else self.screen
        if rows is None:
            if self.screen == "Perform":
                rows = ["KICK       120 BPM", "kick.wav", "FSR: ready SD: ready"]
                selected = -1
            else:
                items = self.SCREEN_ITEMS[self.screen]
                rows = items[self.selected:self.selected + 3]
                rows += [""] * (3 - len(rows))
                selected = 0
        selected = -1 if selected is None else selected
        self.canvas.delete("all")
        self.canvas.create_rectangle(4, 4, 324, 180, fill="#0e251d", outline="#a8cf70", width=3)
        self.canvas.create_text(14, 18, text=title[:21], fill="#d8f5a2", anchor="w", font=("Courier New", 13, "bold"))
        self.canvas.create_line(12, 35, 316, 35, fill="#7faa5a")
        for index, row in enumerate(rows[:3]):
            y = 52 + index * 39
            if index == selected:
                self.canvas.create_rectangle(12, y - 13, 316, y + 14, fill="#d8f5a2", outline="")
            self.canvas.create_text(18, y, text=row[:21], fill="#0e251d" if index == selected else "#d8f5a2", anchor="w", font=("Courier New", 11, "bold"))


class DebugGui:
    TIMESTAMP_RE = re.compile(r"\[(\d+)\]")

    def __init__(self, root: tk.Tk):
        self.root = root
        self.root.title("Digital Stompbox Debug Console")
        self.root.geometry("1180x760")

        self.serial_port = None
        self.reader_thread = None
        self.reader_stop_event = threading.Event()
        self.line_queue: queue.Queue[str] = queue.Queue()

        self.capture_file = None
        self.last_detect_ts = None
        self.latencies_ms: list[float] = []

        self.hit_count = 0
        self.trigger_count = 0
        self.first_output_count = 0

        self._build_ui()
        self._refresh_ports()
        self._poll_queue()

    def _build_ui(self) -> None:
        self.main = ttk.Frame(self.root, padding=10)
        self.main.pack(fill=tk.BOTH, expand=True)

        self._build_connection_panel()
        self._build_control_panel()
        self._build_oled_panel()
        self._build_metrics_panel()
        self._build_log_panel()

    def _build_connection_panel(self) -> None:
        frame = ttk.LabelFrame(self.main, text="Connection", padding=10)
        frame.pack(fill=tk.X)

        self.port_var = tk.StringVar()
        self.baud_var = tk.StringVar(value="115200")
        self.status_var = tk.StringVar(value="Disconnected")

        ttk.Label(frame, text="Port").grid(row=0, column=0, padx=(0, 6), pady=2, sticky="w")
        self.port_combo = ttk.Combobox(frame, textvariable=self.port_var, width=20, state="readonly")
        self.port_combo.grid(row=0, column=1, padx=(0, 8), pady=2, sticky="w")

        ttk.Button(frame, text="Refresh", command=self._refresh_ports).grid(row=0, column=2, padx=4, pady=2)

        ttk.Label(frame, text="Baud").grid(row=0, column=3, padx=(12, 6), pady=2, sticky="w")
        ttk.Combobox(
            frame,
            textvariable=self.baud_var,
            values=["9600", "57600", "115200", "230400"],
            width=10,
            state="readonly",
        ).grid(row=0, column=4, padx=(0, 8), pady=2, sticky="w")

        ttk.Button(frame, text="Connect", command=self._connect).grid(row=0, column=5, padx=4, pady=2)
        ttk.Button(frame, text="Disconnect", command=self._disconnect).grid(row=0, column=6, padx=4, pady=2)

        ttk.Label(frame, text="Status:").grid(row=0, column=7, padx=(16, 4), pady=2, sticky="w")
        ttk.Label(frame, textvariable=self.status_var).grid(row=0, column=8, padx=4, pady=2, sticky="w")

    def _build_control_panel(self) -> None:
        frame = ttk.LabelFrame(self.main, text="Device Controls", padding=10)
        frame.pack(fill=tk.X, pady=(8, 0))

        self.tap_duration_var = tk.StringVar(value="20")
        self.tap_count_var = tk.StringVar(value="10")
        self.tap_interval_var = tk.StringVar(value="400")
        self.sample_profile_var = tk.StringVar(value="kick_22050_8bit")
        self.custom_cmd_var = tk.StringVar()

        ttk.Label(frame, text="Tap ms").grid(row=0, column=0, padx=(0, 4), pady=2, sticky="w")
        ttk.Entry(frame, textvariable=self.tap_duration_var, width=6).grid(row=0, column=1, padx=(0, 10), pady=2)
        ttk.Button(frame, text="Send Tap", command=self._send_single_tap).grid(row=0, column=2, padx=4, pady=2)

        ttk.Label(frame, text="Auto taps").grid(row=0, column=3, padx=(12, 4), pady=2, sticky="w")
        ttk.Entry(frame, textvariable=self.tap_count_var, width=6).grid(row=0, column=4, padx=(0, 6), pady=2)
        ttk.Label(frame, text="Interval ms").grid(row=0, column=5, padx=(0, 4), pady=2, sticky="w")
        ttk.Entry(frame, textvariable=self.tap_interval_var, width=7).grid(row=0, column=6, padx=(0, 10), pady=2)
        ttk.Button(frame, text="Run Auto Tap", command=self._run_auto_taps).grid(row=0, column=7, padx=4, pady=2)

        ttk.Label(frame, text="Sample profile").grid(row=1, column=0, padx=(0, 4), pady=(10, 2), sticky="w")
        ttk.Combobox(
            frame,
            textvariable=self.sample_profile_var,
            values=[
                "kick_22050_8bit",
                "kick_22050_16bit",
                "kick_44100_8bit",
                "kick_44100_16bit",
                "snare_22050_8bit",
                "snare_22050_16bit",
                "snare_44100_8bit",
                "snare_44100_16bit",
            ],
            width=22,
            state="readonly",
        ).grid(row=1, column=1, columnspan=2, padx=(0, 10), pady=(10, 2), sticky="w")

        ttk.Button(frame, text="Send Sample Cmd", command=self._send_sample_profile).grid(
            row=1, column=3, padx=4, pady=(10, 2)
        )

        ttk.Label(frame, text="Custom cmd").grid(row=1, column=4, padx=(12, 4), pady=(10, 2), sticky="w")
        ttk.Entry(frame, textvariable=self.custom_cmd_var, width=24).grid(row=1, column=5, columnspan=2, padx=(0, 8), pady=(10, 2))
        ttk.Button(frame, text="Send", command=self._send_custom_command).grid(row=1, column=7, padx=4, pady=(10, 2))

    def _build_oled_panel(self) -> None:
        frame = ttk.LabelFrame(self.main, text="OLED Emulator", padding=10)
        frame.pack(fill=tk.X, pady=(8, 0))

        self.oled_mode_var = tk.BooleanVar(value=False)
        self.oled_status_var = tk.StringVar(value="Simulator mode")

        self.oled_canvas = tk.Canvas(frame, width=328, height=184, highlightthickness=0, background="#1b1b1b")
        self.oled_canvas.grid(row=0, column=0, rowspan=2, padx=(0, 14))
        self.oled_emulator = OledEmulator(self.oled_canvas, self.oled_status_var)

        ttk.Button(frame, text="Up", command=lambda: self.oled_emulator.move(-1)).grid(row=0, column=1, padx=3, pady=2, sticky="ew")
        ttk.Button(frame, text="Down", command=lambda: self.oled_emulator.move(1)).grid(row=0, column=2, padx=3, pady=2, sticky="ew")
        ttk.Button(frame, text="Select", command=self.oled_emulator.activate).grid(row=0, column=3, padx=3, pady=2, sticky="ew")
        ttk.Button(frame, text="Back", command=self.oled_emulator.back).grid(row=0, column=4, padx=3, pady=2, sticky="ew")
        ttk.Checkbutton(
            frame,
            text="Mirror Pico frames",
            variable=self.oled_mode_var,
            command=lambda: self.oled_emulator.set_mirror_enabled(self.oled_mode_var.get()),
        ).grid(row=1, column=1, columnspan=2, padx=3, pady=(8, 2), sticky="w")
        ttk.Label(frame, textvariable=self.oled_status_var).grid(row=1, column=3, columnspan=2, padx=3, pady=(8, 2), sticky="w")

    def _build_metrics_panel(self) -> None:
        frame = ttk.LabelFrame(self.main, text="Live Metrics", padding=10)
        frame.pack(fill=tk.X, pady=(8, 0))

        self.hits_var = tk.StringVar(value="0")
        self.triggers_var = tk.StringVar(value="0")
        self.first_var = tk.StringVar(value="0")
        self.lat_mean_var = tk.StringVar(value="-")
        self.lat_min_var = tk.StringVar(value="-")
        self.lat_max_var = tk.StringVar(value="-")
        self.lat_std_var = tk.StringVar(value="-")

        labels = [
            ("Hits", self.hits_var),
            ("Audio Triggers", self.triggers_var),
            ("First Output Events", self.first_var),
            ("Latency Mean (ms)", self.lat_mean_var),
            ("Latency Min (ms)", self.lat_min_var),
            ("Latency Max (ms)", self.lat_max_var),
            ("Latency StdDev (ms)", self.lat_std_var),
        ]

        for idx, (title, var) in enumerate(labels):
            row = idx // 4
            col = (idx % 4) * 2
            ttk.Label(frame, text=f"{title}:").grid(row=row, column=col, padx=(0, 4), pady=2, sticky="w")
            ttk.Label(frame, textvariable=var).grid(row=row, column=col + 1, padx=(0, 14), pady=2, sticky="w")

        ttk.Button(frame, text="Reset Metrics", command=self._reset_metrics).grid(row=2, column=0, padx=4, pady=(8, 0), sticky="w")
        ttk.Button(frame, text="Analyze Log File", command=self._analyze_log_file).grid(row=2, column=1, padx=4, pady=(8, 0), sticky="w")

    def _build_log_panel(self) -> None:
        frame = ttk.LabelFrame(self.main, text="Serial Log", padding=10)
        frame.pack(fill=tk.BOTH, expand=True, pady=(8, 0))

        top = ttk.Frame(frame)
        top.pack(fill=tk.X)

        ttk.Button(top, text="Clear", command=self._clear_log).pack(side=tk.LEFT, padx=(0, 6))
        ttk.Button(top, text="Start Capture", command=self._start_capture).pack(side=tk.LEFT, padx=3)
        ttk.Button(top, text="Stop Capture", command=self._stop_capture).pack(side=tk.LEFT, padx=3)

        self.capture_path_var = tk.StringVar(value="No capture file")
        ttk.Label(top, textvariable=self.capture_path_var).pack(side=tk.LEFT, padx=(10, 0))

        self.log_text = tk.Text(frame, height=20, wrap=tk.NONE)
        self.log_text.pack(fill=tk.BOTH, expand=True, pady=(8, 0))

        xscroll = ttk.Scrollbar(frame, orient=tk.HORIZONTAL, command=self.log_text.xview)
        yscroll = ttk.Scrollbar(frame, orient=tk.VERTICAL, command=self.log_text.yview)
        self.log_text.configure(xscrollcommand=xscroll.set, yscrollcommand=yscroll.set)

        yscroll.place(relx=1.0, rely=0.08, relheight=0.92, anchor="ne")
        xscroll.pack(fill=tk.X)

    def _refresh_ports(self) -> None:
        if not SERIAL_AVAILABLE:
            self.port_combo["values"] = []
            self.status_var.set("pyserial not installed")
            return

        ports = [p.device for p in list_ports.comports()]
        self.port_combo["values"] = ports
        if ports and self.port_var.get() not in ports:
            self.port_var.set(ports[0])

    def _connect(self) -> None:
        if not SERIAL_AVAILABLE:
            messagebox.showerror("Missing dependency", "pyserial is not installed. Run pip install pyserial.")
            return

        port = self.port_var.get().strip()
        if not port:
            messagebox.showwarning("Port required", "Select a COM port first.")
            return

        try:
            baud = int(self.baud_var.get().strip())
        except ValueError:
            messagebox.showwarning("Invalid baud", "Baud must be a number.")
            return

        self._disconnect()

        try:
            self.serial_port = serial.Serial(port, baudrate=baud, timeout=0.1)
        except Exception as exc:
            messagebox.showerror("Connect failed", str(exc))
            return

        self.reader_stop_event.clear()
        self.reader_thread = SerialReader(self.serial_port, self.line_queue, self.reader_stop_event)
        self.reader_thread.start()
        self.status_var.set(f"Connected: {port} @ {baud}")
        self._append_log(f"[GUI] Connected to {port} @ {baud}")

    def _disconnect(self) -> None:
        if self.reader_thread and self.reader_thread.is_alive():
            self.reader_stop_event.set()
            self.reader_thread.join(timeout=1.0)
        self.reader_thread = None

        if self.serial_port:
            try:
                self.serial_port.close()
            except Exception:
                pass
        self.serial_port = None
        self.status_var.set("Disconnected")

    def _send_line(self, cmd: str) -> None:
        if not self.serial_port or not self.serial_port.is_open:
            messagebox.showwarning("Not connected", "Connect to device first.")
            return

        wire = (cmd.strip() + "\n").encode()
        try:
            self.serial_port.write(wire)
            self._append_log(f"[GUI->DEV] {cmd.strip()}")
        except Exception as exc:
            self._append_log(f"[GUI] Send failed: {exc}")

    def _send_single_tap(self) -> None:
        try:
            duration = int(self.tap_duration_var.get().strip())
        except ValueError:
            messagebox.showwarning("Invalid tap", "Tap duration must be an integer.")
            return

        self._send_line(f"T{duration}")

    def _run_auto_taps(self) -> None:
        try:
            duration = int(self.tap_duration_var.get().strip())
            count = int(self.tap_count_var.get().strip())
            interval_ms = int(self.tap_interval_var.get().strip())
        except ValueError:
            messagebox.showwarning("Invalid values", "Auto tap fields must be integers.")
            return

        def worker() -> None:
            for idx in range(count):
                if not self.serial_port or not self.serial_port.is_open:
                    self.line_queue.put("[GUI] Auto tap stopped: serial disconnected")
                    return
                self._send_line(f"T{duration}")
                self.line_queue.put(f"[GUI] Auto tap {idx + 1}/{count}")
                time.sleep(max(interval_ms, 10) / 1000.0)

        threading.Thread(target=worker, daemon=True).start()

    def _send_sample_profile(self) -> None:
        profile = self.sample_profile_var.get().strip()
        if not profile:
            return

        # Recommended firmware command shape for sample switch:
        # S<profile_name>
        self._send_line(f"S{profile}")

    def _send_custom_command(self) -> None:
        cmd = self.custom_cmd_var.get().strip()
        if not cmd:
            return
        self._send_line(cmd)
        self.custom_cmd_var.set("")

    def _start_capture(self) -> None:
        path = filedialog.asksaveasfilename(
            title="Select capture output file",
            defaultextension=".log",
            filetypes=[("Log files", "*.log"), ("Text files", "*.txt"), ("All files", "*.*")],
        )
        if not path:
            return

        self._stop_capture()
        self.capture_file = open(path, "w", encoding="utf-8")
        self.capture_path_var.set(path)
        self._append_log(f"[GUI] Capture started: {path}")

    def _stop_capture(self) -> None:
        if self.capture_file:
            self._append_log("[GUI] Capture stopped")
            self.capture_file.close()
            self.capture_file = None
        self.capture_path_var.set("No capture file")

    def _clear_log(self) -> None:
        self.log_text.delete("1.0", tk.END)

    def _extract_ts(self, line: str) -> int | None:
        match = self.TIMESTAMP_RE.search(line)
        if not match:
            return None
        try:
            return int(match.group(1))
        except ValueError:
            return None

    def _parse_event_line(self, line: str) -> None:
        if self.oled_mode_var.get() and self.oled_emulator.consume_mirror_frame(line):
            return

        ts = self._extract_ts(line)

        if "Hit detected" in line and "DETECTOR" in line:
            self.hit_count += 1
            self.hits_var.set(str(self.hit_count))
            if ts is not None:
                self.last_detect_ts = ts

        if "Triggered sample playback" in line and "AUDIO" in line:
            self.trigger_count += 1
            self.triggers_var.set(str(self.trigger_count))

        if "First sample output" in line and "AUDIO" in line:
            self.first_output_count += 1
            self.first_var.set(str(self.first_output_count))
            if ts is not None and self.last_detect_ts is not None and ts >= self.last_detect_ts:
                lat_ms = (ts - self.last_detect_ts) / 1000.0
                self.latencies_ms.append(lat_ms)
                self._update_latency_stats()

    def _update_latency_stats(self) -> None:
        if not self.latencies_ms:
            self.lat_mean_var.set("-")
            self.lat_min_var.set("-")
            self.lat_max_var.set("-")
            self.lat_std_var.set("-")
            return

        self.lat_mean_var.set(f"{statistics.mean(self.latencies_ms):.3f}")
        self.lat_min_var.set(f"{min(self.latencies_ms):.3f}")
        self.lat_max_var.set(f"{max(self.latencies_ms):.3f}")
        if len(self.latencies_ms) > 1:
            self.lat_std_var.set(f"{statistics.stdev(self.latencies_ms):.3f}")
        else:
            self.lat_std_var.set("0.000")

    def _reset_metrics(self) -> None:
        self.hit_count = 0
        self.trigger_count = 0
        self.first_output_count = 0
        self.last_detect_ts = None
        self.latencies_ms.clear()

        self.hits_var.set("0")
        self.triggers_var.set("0")
        self.first_var.set("0")
        self._update_latency_stats()

    def _append_log(self, line: str) -> None:
        self.log_text.insert(tk.END, line + "\n")
        self.log_text.see(tk.END)

        if self.capture_file:
            try:
                self.capture_file.write(line + "\n")
                self.capture_file.flush()
            except Exception as exc:
                self.log_text.insert(tk.END, f"[GUI] Capture write error: {exc}\n")
                self.log_text.see(tk.END)

    def _poll_queue(self) -> None:
        try:
            while True:
                line = self.line_queue.get_nowait()
                self._append_log(line)
                self._parse_event_line(line)
        except queue.Empty:
            pass

        self.root.after(40, self._poll_queue)

    def _analyze_log_file(self) -> None:
        path = filedialog.askopenfilename(
            title="Select latency log file",
            filetypes=[("Log files", "*.log;*.txt"), ("All files", "*.*")],
        )
        if not path:
            return

        tools_root = Path(__file__).resolve().parents[1]
        parser_path = tools_root / "parse_latency_logs.py"
        if not parser_path.exists():
            messagebox.showerror("Missing parser", "parse_latency_logs.py not found.")
            return

        import importlib.util

        spec = importlib.util.spec_from_file_location("lat_parser", str(parser_path))
        module = importlib.util.module_from_spec(spec)
        assert spec.loader is not None
        spec.loader.exec_module(module)

        measurements = module.parse_log_file(path)
        if not measurements:
            messagebox.showinfo("No data", "No latency measurements found in selected log.")
            return

        n = len(measurements)
        mean_v = statistics.mean(measurements)
        min_v = min(measurements)
        max_v = max(measurements)
        std_v = statistics.stdev(measurements) if n > 1 else 0.0

        summary = (
            f"File: {path}\n"
            f"Taps: {n}\n"
            f"Mean: {mean_v:.3f} ms\n"
            f"Min: {min_v:.3f} ms\n"
            f"Max: {max_v:.3f} ms\n"
            f"StdDev: {std_v:.3f} ms"
        )
        messagebox.showinfo("Latency Analysis", summary)

    def on_close(self) -> None:
        self._stop_capture()
        self._disconnect()
        self.root.destroy()


def main() -> None:
    root = tk.Tk()
    app = DebugGui(root)
    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()


if __name__ == "__main__":
    main()
