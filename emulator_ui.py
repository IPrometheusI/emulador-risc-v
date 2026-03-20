#!/usr/bin/env python3
"""Desktop UI for launching and controlling the RISC-V emulator."""

from __future__ import annotations

import os
import queue
import re
import shlex
import signal
import subprocess
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

PROJECT_ROOT = Path(__file__).resolve().parent
EXECUTABLE = PROJECT_ROOT / "build" / "salida"

DEFAULT_GAME_FILES = {
    "pong": (
        PROJECT_ROOT / "assets" / "games" / "pong" / "text.bin",
        PROJECT_ROOT / "assets" / "games" / "pong" / "data.bin",
    ),
    "bomberman": (
        PROJECT_ROOT / "assets" / "games" / "bomberman" / "text.bin",
        PROJECT_ROOT / "assets" / "games" / "bomberman" / "data.bin",
    ),
}

STATS_LINE_RE = re.compile(
    r"^\[stats\] IPS: (?P<ips>\d+(?:\.\d+)?) \| "
    r"FPS: (?P<fps>\d+(?:\.\d+)?) \| "
    r"Branches tomados: (?P<branch_pct>\d+(?:\.\d+)?)% "
    r"\((?P<branches_taken>\d+)/(?P<branches_total>\d+)\) \| "
    r"Latencia render avg/max: (?P<render_avg_ms>\d+(?:\.\d+)?)/(?P<render_max_ms>\d+(?:\.\d+)?) ms \| "
    r"Hotspots: (?P<hotspots>.+?)(?: \| SP: (?P<sp_counter>-?\d+))?$"
)
STATS_FINAL_FORMATS_RE = re.compile(r"^\[stats-final\] formats (?P<body>.+)$")
STATS_FINAL_REGS_READ_RE = re.compile(r"^\[stats-final\] regs-read (?P<body>.+)$")
STATS_FINAL_REGS_WRITE_RE = re.compile(r"^\[stats-final\] regs-write (?P<body>.+)$")
STATS_FINAL_STACK_RE = re.compile(r"^\[stats-final\] stack (?P<body>.+)$")
REG_ABI_NAMES = [
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
    "s0/fp", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
    "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
    "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
]


class EmulatorUI:
    def __init__(self, root: tk.Tk) -> None:
        self.root = root
        self.root.title("RISC-V Emulator Launcher")
        self.root.geometry("1000x720")
        self.root.minsize(920, 640)
        self.root.configure(bg="#dfe7e8")

        self.process: subprocess.Popen[str] | None = None
        self.worker_thread: threading.Thread | None = None
        self.log_queue: "queue.Queue[tuple[str, object]]" = queue.Queue()
        self.running = False
        self.stop_requested = False
        self.run_stats_snapshots: list[dict[str, float | int | str]] = []
        self.run_final_stats: dict[str, object] = {}

        self.mode_var = tk.StringVar(value="pong")
        self.fps_var = tk.StringVar(value="60")
        self.delay_var = tk.StringVar(value="0")
        self.text_var = tk.StringVar()
        self.data_var = tk.StringVar()
        self.trace_var = tk.BooleanVar(value=False)
        self.slow_var = tk.BooleanVar(value=False)
        self.build_var = tk.BooleanVar(value=True)
        self.stats_var = tk.BooleanVar(value=True)
        self.command_var = tk.StringVar(value="")
        self.status_var = tk.StringVar(value="Ready")

        self.style = ttk.Style(self.root)
        self._configure_styles()
        self._build_layout()
        self._wire_variable_updates()
        self._update_mode_fields()
        self._refresh_command_preview()
        self.root.after(100, self._drain_log_queue)
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)

    def _configure_styles(self) -> None:
        try:
            self.style.theme_use("clam")
        except tk.TclError:
            pass

        self.style.configure("App.TFrame", background="#dfe7e8")
        self.style.configure("Card.TFrame", background="#f8fbfb")
        self.style.configure("Title.TLabel", background="#dfe7e8", foreground="#1d2d35", font=("Avenir Next", 20, "bold"))
        self.style.configure("Hint.TLabel", background="#dfe7e8", foreground="#475b63", font=("Avenir Next", 10))
        self.style.configure("Section.TLabel", background="#f8fbfb", foreground="#1f323b", font=("Avenir Next", 11, "bold"))
        self.style.configure("Field.TLabel", background="#f8fbfb", foreground="#2d434c", font=("Avenir Next", 10))
        self.style.configure("Status.TLabel", background="#dfe7e8", foreground="#153646", font=("Avenir Next", 10, "bold"))
        self.style.configure("Run.TButton", font=("Avenir Next", 10, "bold"), padding=(14, 8))
        self.style.configure("MetricValue.TLabel", background="#f8fbfb", foreground="#0e3d52", font=("Avenir Next", 22, "bold"))
        self.style.configure("MetricNote.TLabel", background="#f8fbfb", foreground="#2d434c", font=("Avenir Next", 10))

    def _build_layout(self) -> None:
        container = ttk.Frame(self.root, style="App.TFrame", padding=18)
        container.pack(fill=tk.BOTH, expand=True)

        ttk.Label(container, text="RISC-V Emulator Control Panel", style="Title.TLabel").pack(anchor=tk.W)
        ttk.Label(
            container,
            text="Compile, launch and manage emulator runs from one place.",
            style="Hint.TLabel",
        ).pack(anchor=tk.W, pady=(2, 12))

        controls_card = ttk.Frame(container, style="Card.TFrame", padding=14)
        controls_card.pack(fill=tk.X)

        controls_card.columnconfigure(1, weight=1)
        controls_card.columnconfigure(3, weight=1)

        ttk.Label(controls_card, text="Launch Setup", style="Section.TLabel").grid(
            row=0, column=0, columnspan=4, sticky="w", pady=(0, 10)
        )

        ttk.Label(controls_card, text="Mode", style="Field.TLabel").grid(row=1, column=0, sticky="w", padx=(0, 8), pady=4)
        self.mode_combo = ttk.Combobox(
            controls_card,
            textvariable=self.mode_var,
            values=("pong", "bomberman", "custom"),
            state="readonly",
            width=18,
        )
        self.mode_combo.grid(row=1, column=1, sticky="ew", pady=4)

        ttk.Label(controls_card, text="FPS (0-1000)", style="Field.TLabel").grid(row=1, column=2, sticky="w", padx=(14, 8), pady=4)
        self.fps_entry = ttk.Entry(controls_card, textvariable=self.fps_var)
        self.fps_entry.grid(row=1, column=3, sticky="ew", pady=4)

        ttk.Label(controls_card, text="Text .bin", style="Field.TLabel").grid(row=2, column=0, sticky="w", padx=(0, 8), pady=4)
        self.text_entry = ttk.Entry(controls_card, textvariable=self.text_var)
        self.text_entry.grid(row=2, column=1, sticky="ew", pady=4)
        self.text_browse = ttk.Button(controls_card, text="Browse", command=self._browse_text)
        self.text_browse.grid(row=2, column=2, sticky="w", padx=(14, 0), pady=4)

        ttk.Label(controls_card, text="Data .bin", style="Field.TLabel").grid(row=3, column=0, sticky="w", padx=(0, 8), pady=4)
        self.data_entry = ttk.Entry(controls_card, textvariable=self.data_var)
        self.data_entry.grid(row=3, column=1, sticky="ew", pady=4)
        self.data_browse = ttk.Button(controls_card, text="Browse", command=self._browse_data)
        self.data_browse.grid(row=3, column=2, sticky="w", padx=(14, 0), pady=4)

        ttk.Label(controls_card, text="Render delay (ms)", style="Field.TLabel").grid(row=3, column=2, sticky="e", padx=(0, 8), pady=4)
        self.delay_entry = ttk.Entry(controls_card, textvariable=self.delay_var)
        self.delay_entry.grid(row=3, column=3, sticky="ew", pady=4)

        toggles = ttk.Frame(controls_card, style="Card.TFrame")
        toggles.grid(row=4, column=0, columnspan=4, sticky="w", pady=(8, 6))
        self.build_check = ttk.Checkbutton(
            toggles,
            text="Build before run",
            variable=self.build_var,
            command=self._refresh_command_preview,
        )
        self.build_check.pack(side=tk.LEFT, padx=(0, 12))
        self.trace_check = ttk.Checkbutton(
            toggles,
            text="Enable trace",
            variable=self.trace_var,
            command=self._refresh_command_preview,
        )
        self.trace_check.pack(side=tk.LEFT, padx=(0, 12))
        self.slow_check = ttk.Checkbutton(
            toggles,
            text="Slow mode (--slow)",
            variable=self.slow_var,
            command=self._refresh_command_preview,
        )
        self.slow_check.pack(side=tk.LEFT, padx=(0, 12))
        self.stats_check = ttk.Checkbutton(
            toggles,
            text="Stats dashboard (--stats)",
            variable=self.stats_var,
            command=self._refresh_command_preview,
        )
        self.stats_check.pack(side=tk.LEFT)

        ttk.Label(controls_card, text="Command preview", style="Section.TLabel").grid(
            row=5, column=0, columnspan=4, sticky="w", pady=(8, 4)
        )
        self.command_preview = ttk.Entry(controls_card, textvariable=self.command_var, state="readonly")
        self.command_preview.grid(row=6, column=0, columnspan=4, sticky="ew")

        actions = ttk.Frame(container, style="App.TFrame")
        actions.pack(fill=tk.X, pady=(12, 8))
        self.build_button = ttk.Button(actions, text="Build", command=self._build_only)
        self.build_button.pack(side=tk.LEFT)
        self.run_button = ttk.Button(actions, text="Run Emulator", style="Run.TButton", command=self._run_requested)
        self.run_button.pack(side=tk.LEFT, padx=(8, 8))
        self.stop_button = ttk.Button(actions, text="Stop", command=self._stop_requested, state=tk.DISABLED)
        self.stop_button.pack(side=tk.LEFT)

        status_frame = ttk.Frame(container, style="App.TFrame")
        status_frame.pack(fill=tk.X, pady=(0, 8))
        ttk.Label(status_frame, text="Status:", style="Status.TLabel").pack(side=tk.LEFT)
        ttk.Label(status_frame, textvariable=self.status_var, style="Hint.TLabel").pack(side=tk.LEFT, padx=(6, 0))

        logs_card = ttk.Frame(container, style="Card.TFrame", padding=10)
        logs_card.pack(fill=tk.BOTH, expand=True)
        ttk.Label(logs_card, text="Runtime Logs", style="Section.TLabel").pack(anchor=tk.W, pady=(0, 6))

        self.log_text = tk.Text(
            logs_card,
            bg="#132027",
            fg="#d7e5e7",
            insertbackground="#d7e5e7",
            wrap=tk.WORD,
            font=("SF Mono", 11),
            relief=tk.FLAT,
            height=15,
        )
        self.log_text.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        self.log_text.configure(state=tk.DISABLED)

        scrollbar = ttk.Scrollbar(logs_card, orient=tk.VERTICAL, command=self.log_text.yview)
        scrollbar.pack(side=tk.RIGHT, fill=tk.Y)
        self.log_text.configure(yscrollcommand=scrollbar.set)

    def _wire_variable_updates(self) -> None:
        for variable in (self.mode_var, self.fps_var, self.delay_var, self.text_var, self.data_var):
            variable.trace_add("write", self._on_options_changed)

    def _on_options_changed(self, *_: object) -> None:
        self._update_mode_fields()
        self._refresh_command_preview()

    def _update_mode_fields(self) -> None:
        mode = self.mode_var.get()
        is_custom = mode == "custom"

        controls_locked = self.running
        entry_state = tk.NORMAL if (is_custom and not controls_locked) else tk.DISABLED
        browse_state = tk.NORMAL if (is_custom and not controls_locked) else tk.DISABLED

        self.text_entry.configure(state=entry_state)
        self.data_entry.configure(state=entry_state)
        self.text_browse.configure(state=browse_state)
        self.data_browse.configure(state=browse_state)

        if not is_custom and mode in DEFAULT_GAME_FILES:
            text_file, data_file = DEFAULT_GAME_FILES[mode]
            text_value = str(text_file)
            data_value = str(data_file)
            if self.text_var.get() != text_value:
                self.text_var.set(text_value)
            if self.data_var.get() != data_value:
                self.data_var.set(data_value)

    def _refresh_command_preview(self) -> None:
        try:
            cmd = self._build_emulator_command(include_executable=True)
            build_prefix = "make Build && " if self.build_var.get() else ""
            self.command_var.set(build_prefix + shlex.join(cmd))
        except ValueError as exc:
            self.command_var.set(str(exc))

    def _build_emulator_command(self, include_executable: bool) -> list[str]:
        mode = self.mode_var.get().strip()
        fps = self.fps_var.get().strip() or "60"
        delay = self.delay_var.get().strip() or "0"

        cmd: list[str] = [str(EXECUTABLE)] if include_executable else []

        if mode in {"pong", "bomberman"}:
            cmd.extend(["--game", mode])
        elif mode == "custom":
            text_file = self.text_var.get().strip()
            data_file = self.data_var.get().strip()
            if not text_file or not data_file:
                raise ValueError("Select both text and data files for custom mode.")
            cmd.extend(["--text", text_file, "--data", data_file])
        else:
            raise ValueError("Invalid mode selected.")

        cmd.extend(["--fps", fps])

        if self.trace_var.get():
            cmd.append("--trace")

        if self.slow_var.get():
            cmd.append("--slow")
        else:
            cmd.extend(["--render-delay-ms", delay])

        if self.stats_var.get():
            cmd.append("--stats")

        return cmd

    def _browse_text(self) -> None:
        selected = filedialog.askopenfilename(
            title="Select text.bin",
            initialdir=str(PROJECT_ROOT),
            filetypes=(("Binary files", "*.bin"), ("All files", "*.*")),
        )
        if selected:
            self.text_var.set(selected)

    def _browse_data(self) -> None:
        selected = filedialog.askopenfilename(
            title="Select data.bin",
            initialdir=str(PROJECT_ROOT),
            filetypes=(("Binary files", "*.bin"), ("All files", "*.*")),
        )
        if selected:
            self.data_var.set(selected)

    def _validate_inputs(self) -> bool:
        mode = self.mode_var.get().strip()

        try:
            fps = int(self.fps_var.get().strip())
        except ValueError:
            messagebox.showerror("Invalid value", "FPS must be a number between 0 and 1000.")
            return False

        if fps < 0 or fps > 1000:
            messagebox.showerror("Invalid value", "FPS must be between 0 and 1000.")
            return False

        if not self.slow_var.get():
            try:
                delay = int(self.delay_var.get().strip())
            except ValueError:
                messagebox.showerror("Invalid value", "Render delay must be a number between 0 and 1000.")
                return False
            if delay < 0 or delay > 1000:
                messagebox.showerror("Invalid value", "Render delay must be between 0 and 1000.")
                return False

        if mode == "custom":
            text_path = Path(self.text_var.get().strip())
            data_path = Path(self.data_var.get().strip())
            if not text_path.is_file():
                messagebox.showerror("Missing file", "Custom text file does not exist or is not a file.")
                return False
            if not data_path.is_file():
                messagebox.showerror("Missing file", "Custom data file does not exist or is not a file.")
                return False

        return True

    def _set_running_state(self, running: bool) -> None:
        self.running = running
        self.run_button.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.build_button.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.stop_button.configure(state=tk.NORMAL if running else tk.DISABLED)
        self.mode_combo.configure(state=tk.DISABLED if running else "readonly")
        self.fps_entry.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.delay_entry.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.build_check.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.trace_check.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.slow_check.configure(state=tk.DISABLED if running else tk.NORMAL)
        self.stats_check.configure(state=tk.DISABLED if running else tk.NORMAL)
        self._update_mode_fields()
        if running:
            self.status_var.set("Running")
        else:
            self.status_var.set("Ready")

    def _append_log(self, text: str) -> None:
        self.log_text.configure(state=tk.NORMAL)
        self.log_text.insert(tk.END, text)
        self.log_text.see(tk.END)
        self.log_text.configure(state=tk.DISABLED)

    def _log_message(self, message: str) -> None:
        if not message.endswith("\n"):
            message = message + "\n"
        self.log_queue.put(("log", message))

    def _drain_log_queue(self) -> None:
        pending_dashboard: dict[str, object] | None = None

        while True:
            try:
                event, payload = self.log_queue.get_nowait()
            except queue.Empty:
                break

            if event == "log":
                self._append_log(str(payload))
            elif event == "status":
                self.status_var.set(str(payload))
            elif event == "finished":
                self._set_running_state(False)
            elif event == "dashboard":
                pending_dashboard = payload if isinstance(payload, dict) else {}

        if pending_dashboard is not None:
            self._show_stats_dashboard(pending_dashboard)

        self.root.after(120, self._drain_log_queue)

    def _build_only(self) -> None:
        if self.running:
            return
        self.stop_requested = False
        self._set_running_state(True)
        self.worker_thread = threading.Thread(target=self._build_thread, daemon=True)
        self.worker_thread.start()

    def _run_requested(self) -> None:
        if self.running:
            return

        if not self._validate_inputs():
            return

        self.stop_requested = False
        self.run_stats_snapshots.clear()
        self.run_final_stats = {}
        self._set_running_state(True)
        self.worker_thread = threading.Thread(target=self._run_thread, daemon=True)
        self.worker_thread.start()

    def _stop_requested(self) -> None:
        self.stop_requested = True
        self._log_message("Stop requested. Terminating process...")
        self._terminate_process()

    def _build_thread(self) -> None:
        try:
            self.log_queue.put(("status", "Building"))
            rc = self._execute_command(["make", "Build"], heading="Build")
            if self.stop_requested:
                self.log_queue.put(("status", "Stopped"))
            elif rc == 0:
                self.log_queue.put(("status", "Build completed"))
            else:
                self.log_queue.put(("status", f"Build failed ({rc})"))
        finally:
            self.log_queue.put(("finished", ""))

    def _run_thread(self) -> None:
        try:
            if self.build_var.get():
                self.log_queue.put(("status", "Building"))
                build_rc = self._execute_command(["make", "Build"], heading="Build")
                if build_rc != 0:
                    if self.stop_requested:
                        self.log_queue.put(("status", "Stopped"))
                    else:
                        self.log_queue.put(("status", f"Build failed ({build_rc})"))
                    return
                if self.stop_requested:
                    self.log_queue.put(("status", "Stopped"))
                    return

            if not EXECUTABLE.exists():
                self._log_message("Executable not found: run Build first or enable build-before-run.")
                self.log_queue.put(("status", "Missing executable"))
                return

            cmd = self._build_emulator_command(include_executable=True)
            self.log_queue.put(("status", "Running emulator"))
            run_rc = self._execute_command(cmd, heading="Run", capture_stats=self.stats_var.get())
            if self.stop_requested:
                self.log_queue.put(("status", "Stopped"))
            elif run_rc == 0:
                self.log_queue.put(("status", "Run finished"))
            else:
                self.log_queue.put(("status", f"Run failed ({run_rc})"))
            if not self.stop_requested and self.stats_var.get():
                self.log_queue.put(("dashboard", {"exit_code": run_rc}))
        except ValueError as exc:
            self._log_message(f"Invalid configuration: {exc}")
            self.log_queue.put(("status", "Invalid configuration"))
        finally:
            self.log_queue.put(("finished", ""))

    def _execute_command(self, cmd: list[str], heading: str, capture_stats: bool = False) -> int:
        self._log_message(f"[{heading}] {shlex.join(cmd)}")

        try:
            process = subprocess.Popen(
                cmd,
                cwd=PROJECT_ROOT,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1,
                start_new_session=True,
            )
        except OSError as exc:
            self._log_message(f"[{heading}] failed to start: {exc}")
            return 127
        self.process = process

        assert process.stdout is not None
        for line in process.stdout:
            log_line = line.rstrip("\n")
            if capture_stats:
                self._collect_stats_line(log_line)
            self._log_message(log_line)

        return_code = process.wait()
        self.process = None
        self._log_message(f"[{heading}] exit code: {return_code}")
        return return_code

    def _collect_stats_line(self, line: str) -> None:
        stripped = line.strip()
        if not stripped:
            return
        if self._collect_stats_snapshot(stripped):
            return
        self._collect_stats_final(stripped)

    def _collect_stats_snapshot(self, line: str) -> bool:
        match = STATS_LINE_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        snapshot: dict[str, float | int | str] = {
            "ips": float(groups["ips"]),
            "fps": float(groups["fps"]),
            "branch_pct": float(groups["branch_pct"]),
            "branches_taken": int(groups["branches_taken"]),
            "branches_total": int(groups["branches_total"]),
            "render_avg_ms": float(groups["render_avg_ms"]),
            "render_max_ms": float(groups["render_max_ms"]),
            "hotspots": groups["hotspots"].strip(),
        }
        if groups.get("sp_counter") is not None:
            snapshot["sp_counter"] = int(groups["sp_counter"])
        self.run_stats_snapshots.append(snapshot)
        return True

    def _parse_numeric_pairs(self, body: str) -> dict[str, int]:
        parsed: dict[str, int] = {}
        for token in body.split():
            if "=" not in token:
                continue
            key, raw_value = token.split("=", 1)
            try:
                parsed[key.strip()] = int(raw_value.strip())
            except ValueError:
                continue
        return parsed

    def _parse_register_pairs(self, body: str) -> list[int]:
        counts = [0] * 32
        for token in body.split():
            if "=" not in token:
                continue
            key, raw_value = token.split("=", 1)
            if not key.startswith("x"):
                continue
            try:
                reg_index = int(key[1:])
                reg_count = int(raw_value)
            except ValueError:
                continue
            if 0 <= reg_index < 32:
                counts[reg_index] = reg_count
        return counts

    def _collect_stats_final(self, line: str) -> bool:
        formats_match = STATS_FINAL_FORMATS_RE.match(line)
        if formats_match is not None:
            self.run_final_stats["formats"] = self._parse_numeric_pairs(formats_match.group("body"))
            return True

        regs_read_match = STATS_FINAL_REGS_READ_RE.match(line)
        if regs_read_match is not None:
            self.run_final_stats["reg_reads"] = self._parse_register_pairs(regs_read_match.group("body"))
            return True

        regs_write_match = STATS_FINAL_REGS_WRITE_RE.match(line)
        if regs_write_match is not None:
            self.run_final_stats["reg_writes"] = self._parse_register_pairs(regs_write_match.group("body"))
            return True

        stack_match = STATS_FINAL_STACK_RE.match(line)
        if stack_match is not None:
            self.run_final_stats["stack"] = self._parse_numeric_pairs(stack_match.group("body"))
            return True

        return False

    def _summarize_stats(self) -> dict[str, float | int | str] | None:
        if not self.run_stats_snapshots:
            return None

        ips_values = [float(sample["ips"]) for sample in self.run_stats_snapshots]
        fps_values = [float(sample["fps"]) for sample in self.run_stats_snapshots]
        render_avg_values = [float(sample["render_avg_ms"]) for sample in self.run_stats_snapshots]
        render_max_values = [float(sample["render_max_ms"]) for sample in self.run_stats_snapshots]
        latest = self.run_stats_snapshots[-1]

        branches_taken = int(latest["branches_taken"])
        branches_total = int(latest["branches_total"])
        branch_pct_final = ((branches_taken * 100.0) / branches_total) if branches_total > 0 else 0.0

        summary: dict[str, float | int | str] = {
            "samples": len(self.run_stats_snapshots),
            "ips_last": float(latest["ips"]),
            "ips_avg": sum(ips_values) / len(ips_values),
            "ips_peak": max(ips_values),
            "fps_last": float(latest["fps"]),
            "fps_avg": sum(fps_values) / len(fps_values),
            "fps_peak": max(fps_values),
            "branch_pct_final": branch_pct_final,
            "branches_taken": branches_taken,
            "branches_total": branches_total,
            "render_last_avg_ms": float(latest["render_avg_ms"]),
            "render_avg_ms": sum(render_avg_values) / len(render_avg_values),
            "render_peak_ms": max(render_max_values),
            "hotspots": str(latest["hotspots"]),
        }
        if "sp_counter" in latest:
            summary["sp_last"] = int(latest["sp_counter"])
        return summary

    def _build_metric_card(self, parent: ttk.Frame, row: int, column: int, title: str, value: str, note: str) -> None:
        card = ttk.Frame(parent, style="Card.TFrame", padding=12)
        card.grid(row=row, column=column, sticky="nsew", padx=6, pady=6)
        ttk.Label(card, text=title, style="Section.TLabel").pack(anchor=tk.W)
        ttk.Label(card, text=value, style="MetricValue.TLabel").pack(anchor=tk.W, pady=(2, 1))
        ttk.Label(card, text=note, style="MetricNote.TLabel").pack(anchor=tk.W)

    def _draw_line_chart(self, canvas: tk.Canvas, series: list[tuple[str, list[float], str]], y_label: str) -> None:
        canvas.delete("all")
        width = int(canvas.cget("width"))
        height = int(canvas.cget("height"))

        left = 52
        right = 22
        top = 20
        bottom = 30
        plot_w = max(1, width - left - right)
        plot_h = max(1, height - top - bottom)

        canvas.create_line(left, top, left, top + plot_h, fill="#7f8f96")
        canvas.create_line(left, top + plot_h, left + plot_w, top + plot_h, fill="#7f8f96")
        canvas.create_text(8, top + (plot_h // 2), text=y_label, fill="#3a4f58", anchor=tk.W)

        all_values = [value for _, values, _ in series for value in values]
        max_value = max(all_values) if all_values else 0.0
        if max_value <= 0:
            max_value = 1.0

        for series_index, (name, values, color) in enumerate(series):
            if not values:
                continue

            points: list[float] = []
            denom = max(1, len(values) - 1)
            for index, value in enumerate(values):
                x = left + (index / denom) * plot_w
                y = top + (1.0 - (value / max_value)) * plot_h
                points.extend([x, y])

            if len(points) >= 4:
                canvas.create_line(*points, fill=color, width=2, smooth=True)
            else:
                canvas.create_oval(points[0] - 2, points[1] - 2, points[0] + 2, points[1] + 2, fill=color, outline=color)

            legend_y = top + 8 + (series_index * 18)
            canvas.create_rectangle(width - 140, legend_y, width - 128, legend_y + 12, fill=color, outline=color)
            canvas.create_text(width - 122, legend_y + 6, text=name, anchor=tk.W, fill="#2b3f47")

        canvas.create_text(left, top + plot_h + 14, text="inicio", anchor=tk.W, fill="#49616a")
        canvas.create_text(left + plot_w, top + plot_h + 14, text="fin", anchor=tk.E, fill="#49616a")
        canvas.create_text(left + plot_w, top + 2, text=f"max {max_value:.1f}", anchor=tk.NE, fill="#49616a")

    def _draw_horizontal_bar_chart(
        self,
        canvas: tk.Canvas,
        labels: list[str],
        values: list[float],
        color: str,
        value_fmt: str = "{:.0f}",
    ) -> None:
        canvas.delete("all")
        width = int(canvas.cget("width"))
        height = int(canvas.cget("height"))

        if not labels or not values:
            canvas.create_text(width // 2, height // 2, text="Sin datos", fill="#49616a")
            return

        left = 148
        right = 26
        top = 18
        bottom = 18
        plot_w = max(1, width - left - right)
        plot_h = max(1, height - top - bottom)
        row_h = plot_h / max(1, len(labels))
        max_value = max(values)
        if max_value <= 0:
            max_value = 1.0

        for idx, (label, value) in enumerate(zip(labels, values)):
            y1 = top + (idx * row_h) + (row_h * 0.15)
            y2 = y1 + (row_h * 0.7)
            bar_w = (value / max_value) * plot_w
            canvas.create_text(left - 8, (y1 + y2) / 2, text=label, anchor=tk.E, fill="#2b3f47")
            canvas.create_rectangle(left, y1, left + bar_w, y2, fill=color, outline=color)
            canvas.create_text(left + bar_w + 6, (y1 + y2) / 2, text=value_fmt.format(value), anchor=tk.W, fill="#2b3f47")

    def _top_registers(self, counts: list[int], limit: int = 10) -> list[tuple[str, int]]:
        indexed = [(idx, value) for idx, value in enumerate(counts)]
        indexed.sort(key=lambda item: item[1], reverse=True)
        top = [(idx, value) for idx, value in indexed if value > 0][:limit]
        return [(f"x{idx} ({REG_ABI_NAMES[idx]})", value) for idx, value in top]

    def _show_stats_dashboard(self, payload: dict[str, object]) -> None:
        summary = self._summarize_stats()
        exit_code = int(payload.get("exit_code", 0))

        dashboard = tk.Toplevel(self.root)
        dashboard.title("Execution Stats Dashboard")
        dashboard.geometry("1120x760")
        dashboard.minsize(980, 680)
        dashboard.configure(bg="#dfe7e8")
        dashboard.transient(self.root)

        container = ttk.Frame(dashboard, style="App.TFrame", padding=18)
        container.pack(fill=tk.BOTH, expand=True)

        ttk.Label(container, text="Execution Stats Dashboard", style="Title.TLabel").pack(anchor=tk.W)
        ttk.Label(
            container,
            text=f"Exit code: {exit_code} | Samples captured: {len(self.run_stats_snapshots)}",
            style="Hint.TLabel",
        ).pack(anchor=tk.W, pady=(2, 10))

        if summary is None:
            ttk.Label(
                container,
                text="No se capturaron metricas. Ejecuta con --stats para mostrar el dashboard.",
                style="Hint.TLabel",
            ).pack(anchor=tk.W)
            return

        notebook = ttk.Notebook(container)
        notebook.pack(fill=tk.BOTH, expand=True)

        # Tab 1: rendimiento
        perf_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(perf_tab, text="Rendimiento")
        perf_cards = ttk.Frame(perf_tab, style="App.TFrame")
        perf_cards.pack(fill=tk.X)
        perf_cards.columnconfigure(0, weight=1)
        perf_cards.columnconfigure(1, weight=1)

        self._build_metric_card(
            perf_cards,
            row=0,
            column=0,
            title="IPS",
            value=f"{float(summary['ips_last']):.0f}",
            note=f"Promedio {float(summary['ips_avg']):.0f} | Pico {float(summary['ips_peak']):.0f}",
        )
        self._build_metric_card(
            perf_cards,
            row=0,
            column=1,
            title="FPS",
            value=f"{float(summary['fps_last']):.1f}",
            note=f"Promedio {float(summary['fps_avg']):.1f} | Pico {float(summary['fps_peak']):.1f}",
        )
        self._build_metric_card(
            perf_cards,
            row=1,
            column=0,
            title="Branches tomados",
            value=f"{float(summary['branch_pct_final']):.2f}%",
            note=f"{int(summary['branches_taken'])}/{int(summary['branches_total'])}",
        )
        render_note = f"Promedio {float(summary['render_avg_ms']):.3f} | Pico {float(summary['render_peak_ms']):.3f}"
        if "sp_last" in summary:
            render_note = render_note + f" | SP final {int(summary['sp_last'])}"
        self._build_metric_card(
            perf_cards,
            row=1,
            column=1,
            title="Render (ms)",
            value=f"{float(summary['render_last_avg_ms']):.3f}",
            note=render_note,
        )

        chart_1 = tk.Canvas(perf_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=220)
        chart_1.pack(fill=tk.X, pady=(10, 8))
        self._draw_line_chart(
            chart_1,
            [
                ("IPS", [float(s["ips"]) for s in self.run_stats_snapshots], "#0e6ba8"),
                ("FPS", [float(s["fps"]) for s in self.run_stats_snapshots], "#00a67e"),
            ],
            y_label="IPS/FPS",
        )

        chart_2 = tk.Canvas(perf_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=180)
        chart_2.pack(fill=tk.X)
        self._draw_line_chart(
            chart_2,
            [("Render avg (ms)", [float(s["render_avg_ms"]) for s in self.run_stats_snapshots], "#a15c00")],
            y_label="ms",
        )

        hotspots_card = ttk.Frame(perf_tab, style="Card.TFrame", padding=12)
        hotspots_card.pack(fill=tk.X, pady=(8, 0))
        ttk.Label(hotspots_card, text="Hotspots (ultimo snapshot)", style="Section.TLabel").pack(anchor=tk.W)
        ttk.Label(
            hotspots_card,
            text=str(summary["hotspots"]),
            style="Field.TLabel",
            justify=tk.LEFT,
            wraplength=980,
        ).pack(anchor=tk.W, pady=(4, 0))

        # Tab 2: formatos de instrucciones
        format_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(format_tab, text="Formatos")
        format_counts = self.run_final_stats.get("formats", {})
        if not isinstance(format_counts, dict) or not format_counts:
            ttk.Label(format_tab, text="Sin resumen final de formatos.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            ordered_formats = ["R", "I", "S", "SB", "U", "J", "OTHER"]
            labels = ordered_formats
            values = [float(int(format_counts.get(label, 0))) for label in ordered_formats]
            total_format = int(sum(values))
            ttk.Label(
                format_tab,
                text=f"Total instrucciones clasificadas: {total_format}",
                style="Hint.TLabel",
            ).pack(anchor=tk.W, pady=(0, 8))
            format_canvas = tk.Canvas(format_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=320)
            format_canvas.pack(fill=tk.X)
            self._draw_horizontal_bar_chart(format_canvas, labels, values, color="#2d7fb8")

        # Tab 3: registros
        reg_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(reg_tab, text="Registros")
        reg_reads = self.run_final_stats.get("reg_reads", [])
        reg_writes = self.run_final_stats.get("reg_writes", [])
        if not isinstance(reg_reads, list) or not isinstance(reg_writes, list) or len(reg_reads) != 32 or len(reg_writes) != 32:
            ttk.Label(reg_tab, text="Sin resumen final de uso de registros.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            top_reads = self._top_registers([int(v) for v in reg_reads], limit=10)
            top_writes = self._top_registers([int(v) for v in reg_writes], limit=10)

            ttk.Label(reg_tab, text="Top registros leidos", style="Section.TLabel").pack(anchor=tk.W, pady=(0, 4))
            read_canvas = tk.Canvas(reg_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=260)
            read_canvas.pack(fill=tk.X, pady=(0, 10))
            self._draw_horizontal_bar_chart(
                read_canvas,
                [label for label, _ in top_reads],
                [float(value) for _, value in top_reads],
                color="#1b9e77",
            )

            ttk.Label(reg_tab, text="Top registros escritos", style="Section.TLabel").pack(anchor=tk.W, pady=(0, 4))
            write_canvas = tk.Canvas(reg_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=260)
            write_canvas.pack(fill=tk.X)
            self._draw_horizontal_bar_chart(
                write_canvas,
                [label for label, _ in top_writes],
                [float(value) for _, value in top_writes],
                color="#d95f02",
            )

        # Tab 4: stack
        stack_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(stack_tab, text="Stack")
        stack_stats = self.run_final_stats.get("stack", {})
        if not isinstance(stack_stats, dict) or not stack_stats:
            ttk.Label(stack_tab, text="Sin resumen final de stack.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            stack_cards = ttk.Frame(stack_tab, style="App.TFrame")
            stack_cards.pack(fill=tk.X)
            stack_cards.columnconfigure(0, weight=1)
            stack_cards.columnconfigure(1, weight=1)

            self._build_metric_card(
                stack_cards,
                row=0,
                column=0,
                title="Profundidad maxima (words)",
                value=str(stack_stats.get("max_depth", 0)),
                note=f"SP inicial {stack_stats.get('sp_initial', 0)} | SP actual {stack_stats.get('sp_current', 0)}",
            )
            self._build_metric_card(
                stack_cards,
                row=0,
                column=1,
                title="Rango de SP",
                value=f"{stack_stats.get('sp_min', 0)} .. {stack_stats.get('sp_max', 0)}",
                note=f"Ajustes de SP: {stack_stats.get('adjusts', 0)}",
            )
            self._build_metric_card(
                stack_cards,
                row=1,
                column=0,
                title="Accesos stack",
                value=f"R {stack_stats.get('reads', 0)} / W {stack_stats.get('writes', 0)}",
                note=f"Indices usados {stack_stats.get('idx_min', 0)} .. {stack_stats.get('idx_max', 0)}",
            )

            sp_series = [float(s["sp_counter"]) for s in self.run_stats_snapshots if "sp_counter" in s]
            if sp_series:
                self._build_metric_card(
                    stack_cards,
                    row=1,
                    column=1,
                    title="SP final",
                    value=f"{int(sp_series[-1])}",
                    note=f"Min {int(min(sp_series))} | Max {int(max(sp_series))}",
                )
                stack_line = tk.Canvas(stack_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=260)
                stack_line.pack(fill=tk.X, pady=(10, 0))
                self._draw_line_chart(stack_line, [("SP", sp_series, "#5e3c99")], y_label="SP")

    def _terminate_process(self) -> None:
        if self.process is None:
            return

        if self.process.poll() is not None:
            return

        try:
            if os.name == "nt":
                self.process.terminate()
            else:
                os.killpg(self.process.pid, signal.SIGTERM)
        except ProcessLookupError:
            return
        except PermissionError:
            self.process.terminate()

    def _on_close(self) -> None:
        if self.running:
            if not messagebox.askyesno("Exit", "A process is running. Stop and exit?"):
                return
            self.stop_requested = True
            self._terminate_process()

        self.root.destroy()


def main() -> None:
    root = tk.Tk()
    EmulatorUI(root)
    root.mainloop()


if __name__ == "__main__":
    main()
