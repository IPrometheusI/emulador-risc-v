#!/usr/bin/env python3
"""Desktop UI for launching and controlling the RISC-V emulator."""

from __future__ import annotations

import os
import queue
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


class EmulatorUI:
    def __init__(self, root: tk.Tk) -> None:
        self.root = root
        self.root.title("RISC-V Emulator Launcher")
        self.root.geometry("1000x720")
        self.root.minsize(920, 640)
        self.root.configure(bg="#dfe7e8")

        self.process: subprocess.Popen[str] | None = None
        self.worker_thread: threading.Thread | None = None
        self.log_queue: "queue.Queue[tuple[str, str | int]]" = queue.Queue()
        self.running = False
        self.stop_requested = False

        self.mode_var = tk.StringVar(value="pong")
        self.fps_var = tk.StringVar(value="60")
        self.delay_var = tk.StringVar(value="0")
        self.text_var = tk.StringVar()
        self.data_var = tk.StringVar()
        self.trace_var = tk.BooleanVar(value=False)
        self.slow_var = tk.BooleanVar(value=False)
        self.build_var = tk.BooleanVar(value=True)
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
        self.slow_check.pack(side=tk.LEFT)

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
            run_rc = self._execute_command(cmd, heading="Run")
            if self.stop_requested:
                self.log_queue.put(("status", "Stopped"))
            elif run_rc == 0:
                self.log_queue.put(("status", "Run finished"))
            else:
                self.log_queue.put(("status", f"Run failed ({run_rc})"))
        except ValueError as exc:
            self._log_message(f"Invalid configuration: {exc}")
            self.log_queue.put(("status", "Invalid configuration"))
        finally:
            self.log_queue.put(("finished", ""))

    def _execute_command(self, cmd: list[str], heading: str) -> int:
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
            self._log_message(line.rstrip("\n"))

        return_code = process.wait()
        self.process = None
        self._log_message(f"[{heading}] exit code: {return_code}")
        return return_code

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
