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
    r"Hotspots: (?P<hotspots>.+?)(?: \| SP: (?P<sp_counter>-?\d+))?"
    r"(?: \| PC: 0x(?P<pc>[0-9A-Fa-f]+) \| Func: (?P<func>.+?) \| Overflow: (?P<overflow>[01]))?$"
)
STATS_MEM_RE = re.compile(
    r"^\[stats-mem\] text=0x(?P<text_start>[0-9A-Fa-f]+)-0x(?P<text_end>[0-9A-Fa-f]+) "
    r"data=0x(?P<data_start>[0-9A-Fa-f]+)-0x(?P<data_end>[0-9A-Fa-f]+) "
    r"heap=0x(?P<heap_start>[0-9A-Fa-f]+)-0x(?P<heap_end>[0-9A-Fa-f]+) "
    r"stack=0x(?P<stack_start>[0-9A-Fa-f]+)-0x(?P<stack_end>[0-9A-Fa-f]+) "
    r"sp=0x(?P<sp_addr>[0-9A-Fa-f]+) sp_index=(?P<sp_index>-?\d+) overflow=(?P<overflow>[01])$"
)
STATS_FRAME_RE = re.compile(r"^\[stats-frame\] depth=(?P<depth>\d+) max_depth=(?P<max_depth>\d+) frames=(?P<frames>.+)$")
SYMBOL_LINE_RE = re.compile(r"^\[symbol\] addr=0x(?P<addr>[0-9A-Fa-f]+) type=(?P<symbol_type>\S+) name=(?P<name>.+)$")
STATS_FINAL_FORMATS_RE = re.compile(r"^\[stats-final\] formats (?P<body>.+)$")
STATS_FINAL_REGS_READ_RE = re.compile(r"^\[stats-final\] regs-read (?P<body>.+)$")
STATS_FINAL_REGS_WRITE_RE = re.compile(r"^\[stats-final\] regs-write (?P<body>.+)$")
STATS_FINAL_STACK_RE = re.compile(r"^\[stats-final\] stack (?P<body>.+)$")
STATS_WINDOW_RE = re.compile(
    r"^\[stats-window\] idx=(?P<idx>\d+) dt=(?P<dt>\d+(?:\.\d+)?) "
    r"formats (?P<formats>.+?) \| classes (?P<classes>.+)$"
)
EDU_PIPELINE_RE = re.compile(
    r"^\[edu-pipeline\] seq=(?P<seq>\d+) pc=(?P<pc>0x[0-9A-Fa-f]+) next=(?P<next_pc>0x[0-9A-Fa-f]+) "
    r"mnemonic=(?P<mnemonic>[^\s]+) type=(?P<instr_type>[^\s]+) class=(?P<instr_class>[^\s]+) "
    r"rd=(?P<rd>-?\d+) rs1=(?P<rs1>-?\d+) rs2=(?P<rs2>-?\d+)$"
)
EDU_PIPELINE_TRUNCATED_RE = re.compile(r"^\[edu-pipeline\] truncated max_events=(?P<max_events>\d+)$")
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
        self.run_window_stats: list[dict[str, object]] = []
        self.run_pipeline_events: list[dict[str, object]] = []
        self.run_pipeline_truncated: bool = False
        self.run_pipeline_max_events: int | None = None
        self.run_final_stats: dict[str, object] = {}
        self.latest_stats_snapshot: dict[str, float | int | str] = {}
        self.live_memory_state: dict[str, int] = {}
        self.live_frame_state: dict[str, object] = {"depth": 0, "max_depth": 0, "frames": "empty"}
        self.run_symbols: list[dict[str, object]] = []

        self.mode_var = tk.StringVar(value="pong")
        self.fps_var = tk.StringVar(value="60")
        self.delay_var = tk.StringVar(value="0")
        self.text_var = tk.StringVar()
        self.data_var = tk.StringVar()
        self.elf_var = tk.StringVar()
        self.trace_var = tk.BooleanVar(value=False)
        self.slow_var = tk.BooleanVar(value=False)
        self.build_var = tk.BooleanVar(value=True)
        self.stats_var = tk.BooleanVar(value=True)
        self.edu_pipeline_var = tk.BooleanVar(value=False)
        self.command_var = tk.StringVar(value="")
        self.status_var = tk.StringVar(value="Ready")
        self.live_pc_var = tk.StringVar(value="PC: -")
        self.live_func_var = tk.StringVar(value="Func: -")
        self.live_sp_var = tk.StringVar(value="SP idx: - | SP addr: -")
        self.live_overflow_var = tk.StringVar(value="Overflow: no")
        self.live_frames_var = tk.StringVar(value="Frames: empty")

        self.style = ttk.Style(self.root)
        self._configure_styles()
        self._build_layout()
        self._wire_variable_updates()
        self._update_mode_fields()
        self._refresh_command_preview()
        self._draw_live_memory_map({})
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
            values=("pong", "bomberman", "custom", "elf"),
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

        ttk.Label(controls_card, text="Program .elf", style="Field.TLabel").grid(row=4, column=0, sticky="w", padx=(0, 8), pady=4)
        self.elf_entry = ttk.Entry(controls_card, textvariable=self.elf_var)
        self.elf_entry.grid(row=4, column=1, sticky="ew", pady=4)
        self.elf_browse = ttk.Button(controls_card, text="Browse", command=self._browse_elf)
        self.elf_browse.grid(row=4, column=2, sticky="w", padx=(14, 0), pady=4)

        toggles = ttk.Frame(controls_card, style="Card.TFrame")
        toggles.grid(row=5, column=0, columnspan=4, sticky="w", pady=(8, 6))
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
        self.edu_pipeline_check = ttk.Checkbutton(
            toggles,
            text="Modo educativo pipeline (--edu-pipeline)",
            variable=self.edu_pipeline_var,
            command=self._refresh_command_preview,
        )
        self.edu_pipeline_check.pack(side=tk.LEFT, padx=(12, 0))

        ttk.Label(controls_card, text="Command preview", style="Section.TLabel").grid(
            row=6, column=0, columnspan=4, sticky="w", pady=(8, 4)
        )
        self.command_preview = ttk.Entry(controls_card, textvariable=self.command_var, state="readonly")
        self.command_preview.grid(row=7, column=0, columnspan=4, sticky="ew")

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

        live_card = ttk.Frame(container, style="Card.TFrame", padding=10)
        live_card.pack(fill=tk.X, pady=(0, 8))
        ttk.Label(live_card, text="Live Memory / Stack", style="Section.TLabel").pack(anchor=tk.W, pady=(0, 4))
        self.live_memory_canvas = tk.Canvas(live_card, bg="#f8fbfb", highlightthickness=0, width=980, height=94)
        self.live_memory_canvas.pack(fill=tk.X)
        status_line = ttk.Frame(live_card, style="Card.TFrame")
        status_line.pack(fill=tk.X, pady=(6, 0))
        ttk.Label(status_line, textvariable=self.live_pc_var, style="Hint.TLabel").pack(side=tk.LEFT, padx=(0, 10))
        ttk.Label(status_line, textvariable=self.live_func_var, style="Hint.TLabel").pack(side=tk.LEFT, padx=(0, 10))
        ttk.Label(status_line, textvariable=self.live_sp_var, style="Hint.TLabel").pack(side=tk.LEFT, padx=(0, 10))
        ttk.Label(status_line, textvariable=self.live_overflow_var, style="Hint.TLabel").pack(side=tk.LEFT)
        ttk.Label(live_card, textvariable=self.live_frames_var, style="Hint.TLabel", wraplength=960).pack(anchor=tk.W, pady=(4, 0))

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
        for variable in (self.mode_var, self.fps_var, self.delay_var, self.text_var, self.data_var, self.elf_var):
            variable.trace_add("write", self._on_options_changed)

    def _on_options_changed(self, *_: object) -> None:
        self._update_mode_fields()
        self._refresh_command_preview()

    def _update_mode_fields(self) -> None:
        mode = self.mode_var.get()
        is_custom = mode == "custom"
        is_elf = mode == "elf"

        controls_locked = self.running
        entry_state = tk.NORMAL if (is_custom and not controls_locked) else tk.DISABLED
        browse_state = tk.NORMAL if (is_custom and not controls_locked) else tk.DISABLED
        elf_entry_state = tk.NORMAL if (is_elf and not controls_locked) else tk.DISABLED
        elf_browse_state = tk.NORMAL if (is_elf and not controls_locked) else tk.DISABLED

        self.text_entry.configure(state=entry_state)
        self.data_entry.configure(state=entry_state)
        self.text_browse.configure(state=browse_state)
        self.data_browse.configure(state=browse_state)
        self.elf_entry.configure(state=elf_entry_state)
        self.elf_browse.configure(state=elf_browse_state)

        if mode in DEFAULT_GAME_FILES:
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
        elif mode == "elf":
            elf_file = self.elf_var.get().strip()
            if not elf_file:
                raise ValueError("Select an ELF file for elf mode.")
            cmd.extend(["--elf", elf_file])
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

        if self.edu_pipeline_var.get():
            cmd.append("--edu-pipeline")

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

    def _browse_elf(self) -> None:
        selected = filedialog.askopenfilename(
            title="Select program ELF",
            initialdir=str(PROJECT_ROOT),
            filetypes=(("ELF files", "*.elf"), ("Executable files", "*"), ("All files", "*.*")),
        )
        if selected:
            self.elf_var.set(selected)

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
        elif mode == "elf":
            elf_path = Path(self.elf_var.get().strip())
            if not elf_path.is_file():
                messagebox.showerror("Missing file", "Selected ELF file does not exist or is not a file.")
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
        self.edu_pipeline_check.configure(state=tk.DISABLED if running else tk.NORMAL)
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

    def _emit_live_update(self) -> None:
        payload: dict[str, object] = {
            "snapshot": dict(self.latest_stats_snapshot),
            "memory": dict(self.live_memory_state),
            "frames": dict(self.live_frame_state),
        }
        self.log_queue.put(("live", payload))

    def _draw_live_memory_map(self, memory: dict[str, int]) -> None:
        canvas = self.live_memory_canvas
        canvas.delete("all")
        width = int(canvas.cget("width"))
        height = int(canvas.cget("height"))
        if not memory:
            canvas.create_text(width // 2, height // 2, text="Sin mapa de memoria vivo", fill="#49616a")
            return

        left = 20
        right = 20
        top = 16
        bar_height = 30
        label_y = top + bar_height + 8
        usable_w = max(1, width - left - right)
        segment_w = usable_w / 4.0

        regions = [
            ("TEXT", "text_start", "text_end", "#2d7fb8"),
            ("DATA", "data_start", "data_end", "#1b9e77"),
            ("HEAP", "heap_start", "heap_end", "#d95f02"),
            ("STACK", "stack_start", "stack_end", "#5e3c99"),
        ]

        for idx, (name, start_key, end_key, color) in enumerate(regions):
            start = int(memory.get(start_key, 0))
            end = int(memory.get(end_key, 0))
            x1 = left + (idx * segment_w)
            x2 = left + ((idx + 1) * segment_w) - 6
            canvas.create_rectangle(x1, top, x2, top + bar_height, fill=color, outline=color)
            canvas.create_text((x1 + x2) / 2, top + (bar_height / 2), text=name, fill="#f8fbfb")
            canvas.create_text((x1 + x2) / 2, label_y, text=f"0x{start:08X}..0x{end:08X}", fill="#2b3f47")

            if name == "STACK":
                sp_addr = int(memory.get("sp_addr", 0))
                lo = min(start, end)
                hi = max(start, end)
                if hi > lo and lo <= sp_addr <= hi:
                    ratio = (sp_addr - lo) / (hi - lo)
                    marker_x = x1 + (ratio * (x2 - x1))
                    canvas.create_line(marker_x, top - 5, marker_x, top + bar_height + 5, fill="#c51616", width=2)
                    canvas.create_text(marker_x, top - 9, text="SP", fill="#c51616")

    def _update_live_panel(self, payload: dict[str, object]) -> None:
        snapshot = payload.get("snapshot", {})
        if isinstance(snapshot, dict):
            pc_raw = snapshot.get("pc")
            if isinstance(pc_raw, int):
                self.live_pc_var.set(f"PC: 0x{pc_raw:08X}")
            sp_counter = snapshot.get("sp_counter")
            if isinstance(sp_counter, int):
                sp_addr = self.live_memory_state.get("sp_addr")
                if isinstance(sp_addr, int):
                    self.live_sp_var.set(f"SP idx: {sp_counter} | SP addr: 0x{sp_addr:08X}")
                else:
                    self.live_sp_var.set(f"SP idx: {sp_counter}")
            func_name = snapshot.get("func")
            if isinstance(func_name, str) and func_name:
                self.live_func_var.set(f"Func: {func_name}")
            overflow = snapshot.get("overflow")
            if isinstance(overflow, int):
                self.live_overflow_var.set("Overflow: SI" if overflow else "Overflow: no")

        memory = payload.get("memory", {})
        if isinstance(memory, dict):
            self.live_memory_state = {k: int(v) for k, v in memory.items() if isinstance(v, int)}
            self._draw_live_memory_map(self.live_memory_state)
            sp_addr = self.live_memory_state.get("sp_addr")
            sp_index = self.live_memory_state.get("sp_index")
            if isinstance(sp_addr, int) and isinstance(sp_index, int):
                self.live_sp_var.set(f"SP idx: {sp_index} | SP addr: 0x{sp_addr:08X}")
            overflow_value = self.live_memory_state.get("overflow")
            if isinstance(overflow_value, int):
                self.live_overflow_var.set("Overflow: SI" if overflow_value else "Overflow: no")

        frames = payload.get("frames", {})
        if isinstance(frames, dict):
            depth = int(frames.get("depth", 0))
            max_depth = int(frames.get("max_depth", 0))
            frames_txt = str(frames.get("frames", "empty"))
            self.live_frames_var.set(f"Frames ({depth}/{max_depth}): {frames_txt}")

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
            elif event == "live":
                self._update_live_panel(payload if isinstance(payload, dict) else {})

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
        self.run_window_stats.clear()
        self.run_pipeline_events.clear()
        self.run_pipeline_truncated = False
        self.run_pipeline_max_events = None
        self.run_final_stats = {}
        self.latest_stats_snapshot = {}
        self.live_memory_state = {}
        self.live_frame_state = {"depth": 0, "max_depth": 0, "frames": "empty"}
        self.run_symbols.clear()
        self.live_pc_var.set("PC: -")
        self.live_func_var.set("Func: -")
        self.live_sp_var.set("SP idx: - | SP addr: -")
        self.live_overflow_var.set("Overflow: no")
        self.live_frames_var.set("Frames: empty")
        self._draw_live_memory_map({})
        self.log_queue.put(("live", {}))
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
            capture_runtime_meta = self.stats_var.get() or self.edu_pipeline_var.get() or (self.mode_var.get().strip() == "elf")
            run_rc = self._execute_command(cmd, heading="Run", capture_stats=capture_runtime_meta)
            if self.stop_requested:
                self.log_queue.put(("status", "Stopped"))
            elif run_rc == 0:
                self.log_queue.put(("status", "Run finished"))
            else:
                self.log_queue.put(("status", f"Run failed ({run_rc})"))
            if not self.stop_requested and (self.stats_var.get() or self.edu_pipeline_var.get() or (self.mode_var.get().strip() == "elf")):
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
        if self._collect_symbol_line(stripped):
            return
        if self._collect_stats_window(stripped):
            return
        if self._collect_pipeline_trace(stripped):
            return
        if self._collect_stats_snapshot(stripped):
            return
        if self._collect_stats_memory(stripped):
            return
        if self._collect_stats_frame(stripped):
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
        if groups.get("pc") is not None:
            snapshot["pc"] = int(groups["pc"], 16)
        if groups.get("func") is not None:
            snapshot["func"] = groups["func"].strip()
        if groups.get("overflow") is not None:
            snapshot["overflow"] = int(groups["overflow"])
        self.run_stats_snapshots.append(snapshot)
        self.latest_stats_snapshot = dict(snapshot)
        self._emit_live_update()
        return True

    def _collect_stats_memory(self, line: str) -> bool:
        match = STATS_MEM_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        self.live_memory_state = {
            "text_start": int(groups["text_start"], 16),
            "text_end": int(groups["text_end"], 16),
            "data_start": int(groups["data_start"], 16),
            "data_end": int(groups["data_end"], 16),
            "heap_start": int(groups["heap_start"], 16),
            "heap_end": int(groups["heap_end"], 16),
            "stack_start": int(groups["stack_start"], 16),
            "stack_end": int(groups["stack_end"], 16),
            "sp_addr": int(groups["sp_addr"], 16),
            "sp_index": int(groups["sp_index"]),
            "overflow": int(groups["overflow"]),
        }
        self._emit_live_update()
        return True

    def _collect_stats_frame(self, line: str) -> bool:
        match = STATS_FRAME_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        self.live_frame_state = {
            "depth": int(groups["depth"]),
            "max_depth": int(groups["max_depth"]),
            "frames": groups["frames"].strip(),
        }
        self._emit_live_update()
        return True

    def _collect_symbol_line(self, line: str) -> bool:
        match = SYMBOL_LINE_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        self.run_symbols.append(
            {
                "addr": int(groups["addr"], 16),
                "type": groups["symbol_type"],
                "name": groups["name"].strip(),
            }
        )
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

    def _collect_stats_window(self, line: str) -> bool:
        match = STATS_WINDOW_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        self.run_window_stats.append(
            {
                "idx": int(groups["idx"]),
                "dt": float(groups["dt"]),
                "formats": self._parse_numeric_pairs(groups["formats"]),
                "classes": self._parse_numeric_pairs(groups["classes"]),
            }
        )
        return True

    def _collect_pipeline_trace(self, line: str) -> bool:
        truncated_match = EDU_PIPELINE_TRUNCATED_RE.match(line)
        if truncated_match is not None:
            self.run_pipeline_truncated = True
            self.run_pipeline_max_events = int(truncated_match.group("max_events"))
            return True

        match = EDU_PIPELINE_RE.match(line)
        if match is None:
            return False

        groups = match.groupdict()
        event: dict[str, object] = {
            "seq": int(groups["seq"]),
            "pc": int(groups["pc"], 16),
            "next_pc": int(groups["next_pc"], 16),
            "mnemonic": groups["mnemonic"],
            "instr_type": groups["instr_type"],
            "instr_class": groups["instr_class"],
            "rd": int(groups["rd"]),
            "rs1": int(groups["rs1"]),
            "rs2": int(groups["rs2"]),
        }
        self.run_pipeline_events.append(event)
        if len(self.run_pipeline_events) > 3000:
            self.run_pipeline_events = self.run_pipeline_events[-3000:]
        return True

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

    def _event_writes_register(self, event: dict[str, object]) -> bool:
        rd = int(event.get("rd", -1))
        if rd <= 0:
            return False
        instr_class = str(event.get("instr_class", "OTHER"))
        mnemonic = str(event.get("mnemonic", ""))
        if instr_class in {"STORE", "BRANCH", "SYSTEM"}:
            return False
        if mnemonic == "ecall":
            return False
        return True

    def _event_reads_register(self, event: dict[str, object], reg: int) -> bool:
        if reg <= 0:
            return False
        rs1 = int(event.get("rs1", -1))
        rs2 = int(event.get("rs2", -1))
        instr_type = str(event.get("instr_type", "OTHER"))
        instr_class = str(event.get("instr_class", "OTHER"))
        mnemonic = str(event.get("mnemonic", ""))

        if instr_class in {"STORE", "BRANCH"}:
            return rs1 == reg or rs2 == reg
        if instr_class == "LOAD":
            return rs1 == reg
        if instr_class == "JUMP":
            if mnemonic == "jalr":
                return rs1 == reg
            return False
        if instr_type == "R":
            return rs1 == reg or rs2 == reg
        if instr_type == "I":
            return rs1 == reg
        if instr_type in {"S", "SB"}:
            return rs1 == reg or rs2 == reg
        return False

    def _event_is_control_taken(self, event: dict[str, object]) -> bool:
        instr_class = str(event.get("instr_class", "OTHER"))
        if instr_class not in {"BRANCH", "JUMP"}:
            return False
        pc = int(event.get("pc", 0))
        next_pc = int(event.get("next_pc", 0))
        return next_pc != (pc + 4)

    def _build_pipeline_model(self, max_instructions: int = 22) -> dict[str, object] | None:
        events = self.run_pipeline_events[-max_instructions:]
        if not events:
            return None

        rows: list[dict[str, object]] = []
        stall_markers: dict[int, list[str]] = {}
        next_if_cycle = 1
        data_stalls = 0
        control_stalls = 0
        forwarded_raw = 0

        for event in events:
            hazards: list[str] = []
            bubble_reasons: list[str] = []
            if rows:
                prev = rows[-1]
                prev_rd = int(prev.get("rd", -1))
                if (
                    bool(prev.get("writes_rd", False))
                    and prev_rd > 0
                    and self._event_reads_register(event, prev_rd)
                ):
                    if str(prev.get("instr_class", "OTHER")) == "LOAD":
                        bubble_reasons.append(f"RAW load-use x{prev_rd}")
                        data_stalls += 1
                    else:
                        hazards.append(f"RAW x{prev_rd} (forwarding)")
                        forwarded_raw += 1

                if bool(prev.get("control_taken", False)):
                    bubble_reasons.append(f"Control ({prev.get('mnemonic', 'branch')} tomado)")
                    control_stalls += 1

            if bubble_reasons:
                for offset, reason in enumerate(bubble_reasons):
                    cycle = next_if_cycle + offset
                    stall_markers.setdefault(cycle, []).append(reason)
                hazards.extend(bubble_reasons)

            if_cycle = next_if_cycle + len(bubble_reasons)
            active_stages = {"IF", "ID", "EX", "MEM", "WB"}
            instr_class = str(event.get("instr_class", "OTHER"))
            if instr_class == "SYSTEM":
                active_stages.discard("MEM")
                active_stages.discard("WB")
            elif instr_class in {"STORE", "BRANCH"}:
                active_stages.discard("WB")
            elif instr_class == "JUMP" and not self._event_writes_register(event):
                active_stages.discard("WB")

            row: dict[str, object] = {
                "seq": int(event.get("seq", 0)),
                "mnemonic": str(event.get("mnemonic", "unknown")),
                "instr_class": instr_class,
                "rd": int(event.get("rd", -1)),
                "writes_rd": self._event_writes_register(event),
                "control_taken": self._event_is_control_taken(event),
                "if_cycle": if_cycle,
                "id_cycle": if_cycle + 1,
                "ex_cycle": if_cycle + 2,
                "mem_cycle": if_cycle + 3,
                "wb_cycle": if_cycle + 4,
                "active_stages": active_stages,
                "hazards": hazards,
            }
            rows.append(row)
            next_if_cycle = if_cycle + 1

        max_cycle = 0
        for row in rows:
            max_cycle = max(
                max_cycle,
                int(row["if_cycle"]),
                int(row["id_cycle"]),
                int(row["ex_cycle"]),
                int(row["mem_cycle"]),
                int(row["wb_cycle"]),
            )

        return {
            "rows": rows,
            "stall_markers": stall_markers,
            "min_cycle": int(rows[0]["if_cycle"]),
            "max_cycle": max_cycle,
            "data_stalls": data_stalls,
            "control_stalls": control_stalls,
            "forwarded_raw": forwarded_raw,
        }

    def _build_pipeline_stage_snapshots(self, pipeline: dict[str, object], max_lines: int = 10) -> list[str]:
        rows = pipeline.get("rows", [])
        if not isinstance(rows, list) or not rows:
            return []
        stall_markers = pipeline.get("stall_markers", {})
        min_cycle = int(pipeline.get("min_cycle", 1))
        max_cycle = int(pipeline.get("max_cycle", min_cycle))
        lines: list[str] = []

        for cycle in range(min_cycle, max_cycle + 1):
            lanes = {"IF": "-", "ID": "-", "EX": "-", "MEM": "-", "WB": "-"}
            for row in rows:
                seq = int(row.get("seq", 0))
                mnemonic = str(row.get("mnemonic", "unk"))
                short = f"{seq}:{mnemonic}"
                if int(row.get("if_cycle", -1)) == cycle:
                    lanes["IF"] = short
                if int(row.get("id_cycle", -1)) == cycle:
                    lanes["ID"] = short
                if int(row.get("ex_cycle", -1)) == cycle:
                    lanes["EX"] = short
                if int(row.get("mem_cycle", -1)) == cycle and "MEM" in set(row.get("active_stages", set())):
                    lanes["MEM"] = short
                if int(row.get("wb_cycle", -1)) == cycle and "WB" in set(row.get("active_stages", set())):
                    lanes["WB"] = short

            hazard_text = ""
            if isinstance(stall_markers, dict) and cycle in stall_markers:
                reasons = stall_markers.get(cycle, [])
                if isinstance(reasons, list) and reasons:
                    hazard_text = " | HZ: " + "; ".join(str(r) for r in reasons)
            lines.append(
                f"C{cycle:03d} | IF {lanes['IF']:<14} ID {lanes['ID']:<14} "
                f"EX {lanes['EX']:<14} MEM {lanes['MEM']:<14} WB {lanes['WB']:<14}{hazard_text}"
            )

        return lines[-max_lines:]

    def _draw_pipeline_timeline(self, canvas: tk.Canvas, pipeline: dict[str, object] | None) -> None:
        canvas.delete("all")
        width = int(canvas.cget("width"))
        height = int(canvas.cget("height"))

        if not pipeline or "rows" not in pipeline or not pipeline["rows"]:
            canvas.create_text(width // 2, height // 2, text="Sin eventos de pipeline", fill="#49616a")
            return

        rows = pipeline["rows"]
        assert isinstance(rows, list)
        min_cycle = int(pipeline.get("min_cycle", 1))
        max_cycle = int(pipeline.get("max_cycle", min_cycle))
        cycle_count = max(1, max_cycle - min_cycle + 1)

        left = 212
        right = 24
        top = 34
        bottom = 24
        row_h = max(18, min(26, int((height - top - bottom) / max(1, len(rows)))))
        cell_w = max(14, min(34, int((width - left - right) / cycle_count)))
        stage_colors = {
            "IF": "#9bd3f2",
            "ID": "#79b7ff",
            "EX": "#8ed081",
            "MEM": "#f2c676",
            "WB": "#f29ca3",
        }

        for offset in range(cycle_count + 1):
            x = left + (offset * cell_w)
            canvas.create_line(x, top - 12, x, top + (len(rows) * row_h), fill="#dde7ea")
            if offset < cycle_count and (offset % 2 == 0):
                cycle = min_cycle + offset
                canvas.create_text(x + (cell_w // 2), top - 20, text=str(cycle), fill="#49616a", font=("SF Mono", 9))

        stage_map = [("IF", "if_cycle"), ("ID", "id_cycle"), ("EX", "ex_cycle"), ("MEM", "mem_cycle"), ("WB", "wb_cycle")]
        for row_idx, row in enumerate(rows):
            y1 = top + (row_idx * row_h)
            y2 = y1 + row_h
            seq = int(row.get("seq", 0))
            mnemonic = str(row.get("mnemonic", "unknown"))
            canvas.create_text(left - 8, (y1 + y2) / 2, text=f"{seq:>4} {mnemonic}", anchor=tk.E, fill="#2b3f47", font=("SF Mono", 9))

            active_stages = set(row.get("active_stages", set()))
            for stage_name, cycle_key in stage_map:
                cycle = int(row.get(cycle_key, min_cycle))
                x1 = left + (cycle - min_cycle) * cell_w
                x2 = x1 + cell_w
                is_active = stage_name in active_stages
                fill = stage_colors[stage_name] if is_active else "#e9eef0"
                canvas.create_rectangle(x1 + 1, y1 + 2, x2 - 1, y2 - 2, fill=fill, outline="#c4d0d5")
                label = stage_name if (is_active and cell_w >= 18) else (stage_name[0] if is_active else "")
                canvas.create_text((x1 + x2) / 2, (y1 + y2) / 2, text=label, fill="#173845", font=("SF Mono", 8, "bold"))

            hazards = row.get("hazards", [])
            if isinstance(hazards, list) and hazards:
                canvas.create_text(
                    left + (cycle_count * cell_w) + 8,
                    (y1 + y2) / 2,
                    text="; ".join(str(h) for h in hazards)[:52],
                    anchor=tk.W,
                    fill="#8f2b2b",
                    font=("SF Mono", 8),
                )

        stall_markers = pipeline.get("stall_markers", {})
        if isinstance(stall_markers, dict):
            for cycle, reasons in stall_markers.items():
                x1 = left + (int(cycle) - min_cycle) * cell_w
                x2 = x1 + cell_w
                canvas.create_rectangle(x1 + 1, top - 11, x2 - 1, top - 2, fill="#f8d7d5", outline="#d28d88")
                canvas.create_text((x1 + x2) / 2, top - 7, text="HZ", fill="#8f2b2b", font=("SF Mono", 7, "bold"))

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
            text=(
                f"Exit code: {exit_code} | Snapshots: {len(self.run_stats_snapshots)} | "
                f"Ventanas: {len(self.run_window_stats)} | Pipeline eventos: {len(self.run_pipeline_events)} | "
                f"Símbolos: {len(self.run_symbols)}"
            ),
            style="Hint.TLabel",
        ).pack(anchor=tk.W, pady=(2, 10))

        has_any_stats = summary is not None or bool(self.run_final_stats) or bool(self.run_window_stats)
        has_any_pipeline = bool(self.run_pipeline_events) or self.run_pipeline_truncated
        has_any_symbols = bool(self.run_symbols)
        if not has_any_stats and not has_any_pipeline and not has_any_symbols:
            ttk.Label(
                container,
                text="No se capturaron métricas ni eventos educativos en esta corrida.",
                style="Hint.TLabel",
            ).pack(anchor=tk.W)
            return

        notebook = ttk.Notebook(container)
        notebook.pack(fill=tk.BOTH, expand=True)

        if summary is not None:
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

        timeline_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(timeline_tab, text="Timeline")
        if not self.run_window_stats:
            ttk.Label(timeline_tab, text="Sin datos por ventana temporal.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            dt_values = [float(window.get("dt", 0.0)) for window in self.run_window_stats]
            avg_dt = (sum(dt_values) / len(dt_values)) if dt_values else 0.0
            ttk.Label(
                timeline_tab,
                text=f"Ventanas capturadas: {len(self.run_window_stats)} | Duración promedio ventana: {avg_dt:.3f}s",
                style="Hint.TLabel",
            ).pack(anchor=tk.W, pady=(0, 6))

            format_order = ["R", "I", "S", "SB", "U", "J", "OTHER"]
            format_colors = {
                "R": "#0e6ba8",
                "I": "#00a67e",
                "S": "#a15c00",
                "SB": "#cc4c44",
                "U": "#5e3c99",
                "J": "#d95f02",
                "OTHER": "#6c7a80",
            }
            format_series = [
                (
                    fmt,
                    [float(int(window.get("formats", {}).get(fmt, 0))) for window in self.run_window_stats],
                    format_colors[fmt],
                )
                for fmt in format_order
            ]
            timeline_format_canvas = tk.Canvas(timeline_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=240)
            timeline_format_canvas.pack(fill=tk.X, pady=(0, 8))
            self._draw_line_chart(timeline_format_canvas, format_series, y_label="Instrucciones/ventana")

            class_order = ["ALU", "LOAD", "STORE", "BRANCH", "JUMP", "SYSTEM", "OTHER"]
            class_colors = {
                "ALU": "#1f77b4",
                "LOAD": "#2ca02c",
                "STORE": "#bcbd22",
                "BRANCH": "#d62728",
                "JUMP": "#9467bd",
                "SYSTEM": "#8c564b",
                "OTHER": "#7f7f7f",
            }
            class_series = [
                (
                    name,
                    [float(int(window.get("classes", {}).get(name, 0))) for window in self.run_window_stats],
                    class_colors[name],
                )
                for name in class_order
            ]
            timeline_class_canvas = tk.Canvas(timeline_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=240)
            timeline_class_canvas.pack(fill=tk.X)
            self._draw_line_chart(timeline_class_canvas, class_series, y_label="Clases/ventana")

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
            self._build_metric_card(
                stack_cards,
                row=1,
                column=1,
                title="Frames / Overflow",
                value=f"{stack_stats.get('frames', 0)} / {stack_stats.get('overflow', 0)}",
                note="frames_max / overflow(1=si)",
            )

            sp_series = [float(s["sp_counter"]) for s in self.run_stats_snapshots if "sp_counter" in s]
            if sp_series:
                self._build_metric_card(
                    stack_cards,
                    row=2,
                    column=0,
                    title="SP final",
                    value=f"{int(sp_series[-1])}",
                    note=f"Min {int(min(sp_series))} | Max {int(max(sp_series))}",
                )
                stack_line = tk.Canvas(stack_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=260)
                stack_line.pack(fill=tk.X, pady=(10, 0))
                self._draw_line_chart(stack_line, [("SP", sp_series, "#5e3c99")], y_label="SP")

        symbols_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(symbols_tab, text="Símbolos")
        if not self.run_symbols:
            ttk.Label(symbols_tab, text="Sin símbolos cargados en esta corrida.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            sorted_symbols = sorted(self.run_symbols, key=lambda item: int(item.get("addr", 0)))
            ttk.Label(
                symbols_tab,
                text=f"Símbolos disponibles: {len(sorted_symbols)}",
                style="Hint.TLabel",
            ).pack(anchor=tk.W, pady=(0, 6))
            symbol_text = tk.Text(
                symbols_tab,
                bg="#f8fbfb",
                fg="#213640",
                wrap=tk.NONE,
                relief=tk.FLAT,
                height=18,
                font=("SF Mono", 10),
            )
            symbol_text.pack(fill=tk.BOTH, expand=True)
            for symbol in sorted_symbols:
                symbol_text.insert(
                    tk.END,
                    f"0x{int(symbol.get('addr', 0)):08X}  {symbol.get('type', 'LABEL'):>5}  {symbol.get('name', '')}\n",
                )
            symbol_text.configure(state=tk.DISABLED)

        pipeline_tab = ttk.Frame(notebook, style="App.TFrame", padding=10)
        notebook.add(pipeline_tab, text="Pipeline Edu")
        pipeline_model = self._build_pipeline_model(max_instructions=24)
        if pipeline_model is None:
            if self.run_pipeline_truncated and self.run_pipeline_max_events is not None:
                ttk.Label(
                    pipeline_tab,
                    text=f"No se pudieron reconstruir eventos del pipeline (truncado en {self.run_pipeline_max_events}).",
                    style="Hint.TLabel",
                ).pack(anchor=tk.W)
            else:
                ttk.Label(pipeline_tab, text="Sin eventos educativos de pipeline.", style="Hint.TLabel").pack(anchor=tk.W)
        else:
            rows = pipeline_model.get("rows", [])
            assert isinstance(rows, list)
            min_cycle = int(pipeline_model.get("min_cycle", 1))
            max_cycle = int(pipeline_model.get("max_cycle", min_cycle))
            cycles_modeled = max_cycle - min_cycle + 1
            pipeline_cards = ttk.Frame(pipeline_tab, style="App.TFrame")
            pipeline_cards.pack(fill=tk.X)
            pipeline_cards.columnconfigure(0, weight=1)
            pipeline_cards.columnconfigure(1, weight=1)

            self._build_metric_card(
                pipeline_cards,
                row=0,
                column=0,
                title="Instrucciones modeladas",
                value=str(len(rows)),
                note="Últimas instrucciones capturadas",
            )
            self._build_metric_card(
                pipeline_cards,
                row=0,
                column=1,
                title="Ciclos modelados",
                value=str(cycles_modeled),
                note=f"Rango C{min_cycle}..C{max_cycle}",
            )
            self._build_metric_card(
                pipeline_cards,
                row=1,
                column=0,
                title="Stalls",
                value=(
                    f"Data {int(pipeline_model.get('data_stalls', 0))} | "
                    f"Control {int(pipeline_model.get('control_stalls', 0))}"
                ),
                note=f"RAW con forwarding: {int(pipeline_model.get('forwarded_raw', 0))}",
            )
            trunc_note = "Sin truncamiento de eventos."
            if self.run_pipeline_truncated and self.run_pipeline_max_events is not None:
                trunc_note = f"Salida truncada por backend en {self.run_pipeline_max_events} eventos."
            self._build_metric_card(
                pipeline_cards,
                row=1,
                column=1,
                title="Estado captura",
                value="Pipeline educativo",
                note=trunc_note,
            )

            pipeline_canvas = tk.Canvas(pipeline_tab, bg="#f8fbfb", highlightthickness=0, width=1020, height=350)
            pipeline_canvas.pack(fill=tk.X, pady=(8, 8))
            self._draw_pipeline_timeline(pipeline_canvas, pipeline_model)

            ttk.Label(
                pipeline_tab,
                text="Snapshot por ciclo (IF/ID/EX/MEM/WB):",
                style="Section.TLabel",
            ).pack(anchor=tk.W, pady=(0, 4))
            snapshot_text = tk.Text(
                pipeline_tab,
                bg="#f8fbfb",
                fg="#213640",
                wrap=tk.NONE,
                relief=tk.FLAT,
                height=10,
                font=("SF Mono", 9),
            )
            snapshot_text.pack(fill=tk.BOTH, expand=True)
            snapshots = self._build_pipeline_stage_snapshots(pipeline_model, max_lines=10)
            snapshot_text.insert(tk.END, "\n".join(snapshots))
            snapshot_text.configure(state=tk.DISABLED)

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
