#include "core.h"

int bbman = 0;
const char *selected_text_file = "assets/games/pong/text.bin";
const char *selected_data_file = "assets/games/pong/data.bin";
int render_delay_ms = 0;
bool trace_enabled = false;
bool stats_enabled = false;
bool edu_pipeline_enabled = false;
long max_instructions = 100000000;
bool riscv_test_mode = false;
int riscv_test_result = 0;
Uint32 render_interval_ms = 16;
Uint32 last_render_ticks = 0;
bool framebuffer_dirty = true;
MMIOBus *mmio_bus = NULL;

int debug_breakpoints[DEBUG_ADDRESS_CAPACITY] = {0};
int debug_breakpoint_count = 0;
int debug_watchpoints[DEBUG_ADDRESS_CAPACITY] = {0};
int debug_watchpoint_count = 0;
bool debug_diff_enabled = false;
bool debug_dump_registers = false;
bool debug_halt_on_breakpoint = true;
bool debug_halt_on_watchpoint = true;

enum {
    FORMAT_R = 0,
    FORMAT_I = 1,
    FORMAT_S = 2,
    FORMAT_SB = 3,
    FORMAT_U = 4,
    FORMAT_J = 5,
    FORMAT_OTHER = 6,
    FORMAT_COUNT = 7
};

enum {
    CLASS_ALU = 0,
    CLASS_LOAD = 1,
    CLASS_STORE = 2,
    CLASS_BRANCH = 3,
    CLASS_JUMP = 4,
    CLASS_SYSTEM = 5,
    CLASS_OTHER = 6,
    CLASS_COUNT = 7
};

typedef struct {
    bool enabled;
    SDL_Window *window;
    int num_lines;
    Uint64 *pc_hits;
    Uint64 start_counter;
    Uint64 last_report_counter;
    double perf_frequency;
    Uint64 total_instructions;
    Uint64 interval_instructions;
    Uint64 total_frames;
    Uint64 interval_frames;
    Uint64 total_branches;
    Uint64 total_branches_taken;
    Uint64 interval_branches;
    Uint64 interval_branches_taken;
    double total_render_ms;
    double interval_render_ms;
    double max_render_ms;
    Uint64 total_render_samples;
    Uint64 interval_render_samples;
    Uint64 format_counts[FORMAT_COUNT];
    Uint64 interval_format_counts[FORMAT_COUNT];
    Uint64 class_counts[CLASS_COUNT];
    Uint64 interval_class_counts[CLASS_COUNT];
    Uint64 reg_reads[32];
    Uint64 reg_writes[32];
    Uint64 report_windows;
    int stack_sp_initial;
    int stack_sp_min;
    int stack_sp_max;
    Uint64 stack_sp_adjustments;
    Uint64 stack_reads;
    Uint64 stack_writes;
    int stack_index_min;
    int stack_index_max;
    bool stack_index_seen;
    bool final_summary_emitted;
} RuntimeStats;

static RuntimeStats runtime_stats = {0};

static const char *CLASS_NAMES[CLASS_COUNT] = {
    "ALU", "LOAD", "STORE", "BRANCH", "JUMP", "SYSTEM", "OTHER"
};

#define STACK_FRAME_CAPACITY 512

typedef struct {
    int target_pc;
    int return_pc;
    int sp_index;
    char symbol[64];
} StackFrameInfo;

static StackFrameInfo stack_frames[STACK_FRAME_CAPACITY];
static int stack_frame_count = 0;
static int stack_frame_max_depth = 0;

static int clampIntToNonNegative(int value) {
    return (value < 0) ? 0 : value;
}

static uint32_t stackIndexToAddress(int index) {
    if (index < 0) {
        index = 0;
    }
    return (uint32_t)(STACK_ADDRESS_TOP - ((uint32_t)index * 4U));
}

static void formatStackFrames(char *buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size == 0) {
        return;
    }
    if (stack_frame_count <= 0) {
        snprintf(buffer, buffer_size, "empty");
        return;
    }

    size_t used = 0;
    int start_index = stack_frame_count - 5;
    if (start_index < 0) {
        start_index = 0;
    }

    for (int i = start_index; i < stack_frame_count; ++i) {
        const StackFrameInfo *frame = &stack_frames[i];
        int written = snprintf(buffer + used,
                               (used < buffer_size) ? (buffer_size - used) : 0,
                               "%s%s@0x%08X",
                               (i == start_index) ? "" : ">",
                               frame->symbol[0] ? frame->symbol : "addr",
                               frame->target_pc);
        if (written <= 0) {
            break;
        }
        used += (size_t)written;
        if (used >= buffer_size) {
            break;
        }
    }
}

static bool debugAddressListContains(const int *addresses, int count, int address) {
    if (addresses == NULL || count <= 0) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        if (addresses[i] == address) {
            return true;
        }
    }
    return false;
}

static void captureRegisters(Diccionario_registros *table, int out_regs[32]) {
    if (table == NULL || out_regs == NULL) {
        return;
    }

    for (int i = 0; i < 32; ++i) {
        Estructura_register *reg = table->direct[i];
        if (i == 0 || reg == NULL || reg->mnemonic == NULL || strcmp(reg->mnemonic, "zero") == 0) {
            out_regs[i] = 0;
        } else {
            out_regs[i] = reg->value;
        }
    }
}

static void debugDumpRegisterFile(const char *tag, Diccionario_registros *table) {
    if (!debug_dump_registers || table == NULL) {
        return;
    }

    fprintf(stdout,
            "[debug-regs] tag=%s pc=0x%08X",
            (tag != NULL) ? tag : "state",
            (unsigned int)PC);
    for (int i = 0; i < 32; ++i) {
        Estructura_register *reg = table->direct[i];
        int value = (i == 0 || reg == NULL || reg->mnemonic == NULL || strcmp(reg->mnemonic, "zero") == 0)
                        ? 0
                        : reg->value;
        fprintf(stdout, " x%d=%d", i, value);
    }
    fputc('\n', stdout);
    fflush(stdout);
}

static void debugEmitRegisterDiff(const int before[32], Diccionario_registros *table, int pc_before, int pc_after) {
    if (!debug_diff_enabled || before == NULL || table == NULL) {
        return;
    }

    int changed = 0;
    fprintf(stdout,
            "[debug-diff] pc_before=0x%08X pc_after=0x%08X",
            (unsigned int)pc_before,
            (unsigned int)pc_after);

    for (int i = 1; i < 32; ++i) {
        Estructura_register *reg = table->direct[i];
        int after_value = (reg == NULL || reg->mnemonic == NULL) ? 0 : reg->value;
        if (before[i] != after_value) {
            fprintf(stdout, " x%d:%d->%d", i, before[i], after_value);
            changed++;
        }
    }

    if (changed == 0) {
        fprintf(stdout, " no-register-change");
    }
    fputc('\n', stdout);
    fflush(stdout);
}

static bool debugCheckBreakpoint(int pc, Diccionario_registros *table) {
    if (!debugAddressListContains(debug_breakpoints, debug_breakpoint_count, pc)) {
        return false;
    }

    fprintf(stdout, "[debug-breakpoint] hit pc=0x%08X\n", (unsigned int)pc);
    debugDumpRegisterFile("breakpoint", table);
    fflush(stdout);

    if (debug_halt_on_breakpoint) {
        emulator_halt_requested = true;
    }
    return true;
}

static bool debugCheckWatchpoint(bool is_write, int address, int value, Diccionario_registros *table) {
    if (!debugAddressListContains(debug_watchpoints, debug_watchpoint_count, address)) {
        return false;
    }

    fprintf(stdout,
            "[debug-watchpoint] type=%s pc=0x%08X addr=0x%08X value=%d\n",
            is_write ? "write" : "read",
            (unsigned int)PC,
            (unsigned int)address,
            value);
    debugDumpRegisterFile(is_write ? "watch-write" : "watch-read", table);
    fflush(stdout);

    if (debug_halt_on_watchpoint) {
        emulator_halt_requested = true;
    }
    return true;
}

static int parseBinaryField(const char *line_bits, int start, int len) {
    int value = 0;
    for (int i = 0; i < len; ++i) {
        value <<= 1;
        if (line_bits[start + i] == '1') {
            value |= 1;
        }
    }
    return value;
}

static bool isEcallInstruction(const char *line_bits) {
    if (line_bits == NULL) {
        return false;
    }
    return strncmp(line_bits, "00000000000000000000000001110011", 32) == 0;
}

static void statsRecordRegisterRead(int reg_index) {
    if (!runtime_stats.enabled) {
        return;
    }
    if (reg_index < 0 || reg_index >= 32) {
        return;
    }
    runtime_stats.reg_reads[reg_index]++;
}

static void statsRecordRegisterWrite(int reg_index) {
    if (!runtime_stats.enabled) {
        return;
    }
    if (reg_index < 0 || reg_index >= 32) {
        return;
    }
    runtime_stats.reg_writes[reg_index]++;
}

static void statsRecordInstructionFormat(int format_index) {
    if (!runtime_stats.enabled) {
        return;
    }
    if (format_index < 0 || format_index >= FORMAT_COUNT) {
        format_index = FORMAT_OTHER;
    }
    runtime_stats.format_counts[format_index]++;
    runtime_stats.interval_format_counts[format_index]++;
}

static int classifyOpcode7(const char *opcode) {
    if (opcode == NULL) {
        return CLASS_OTHER;
    }

    if (strcmp(opcode, "0000011") == 0) {
        return CLASS_LOAD;
    }
    if (strcmp(opcode, "0100011") == 0) {
        return CLASS_STORE;
    }
    if (strcmp(opcode, "1100011") == 0) {
        return CLASS_BRANCH;
    }
    if (strcmp(opcode, "1101111") == 0 || strcmp(opcode, "1100111") == 0) {
        return CLASS_JUMP;
    }
    if (strcmp(opcode, "1110011") == 0) {
        return CLASS_SYSTEM;
    }
    if (strcmp(opcode, "0110011") == 0 || strcmp(opcode, "0010011") == 0 ||
        strcmp(opcode, "0110111") == 0 || strcmp(opcode, "0010111") == 0) {
        return CLASS_ALU;
    }
    return CLASS_OTHER;
}

static void statsRecordInstructionClass(int class_index) {
    if (!runtime_stats.enabled) {
        return;
    }
    if (class_index < 0 || class_index >= CLASS_COUNT) {
        class_index = CLASS_OTHER;
    }
    runtime_stats.class_counts[class_index]++;
    runtime_stats.interval_class_counts[class_index]++;
}

void statsInit(bool enabled, int num_lines, SDL_Window *stats_window) {
    memset(&runtime_stats, 0, sizeof(runtime_stats));
    stack_frame_count = 0;
    stack_frame_max_depth = 0;
    runtime_stats.enabled = enabled;
    if (!enabled) {
        return;
    }

    runtime_stats.window = stats_window;
    runtime_stats.num_lines = num_lines;
    runtime_stats.perf_frequency = (double)SDL_GetPerformanceFrequency();
    runtime_stats.start_counter = SDL_GetPerformanceCounter();
    runtime_stats.last_report_counter = runtime_stats.start_counter;
    runtime_stats.stack_sp_initial = sp_counter;
    runtime_stats.stack_sp_min = sp_counter;
    runtime_stats.stack_sp_max = sp_counter;
    runtime_stats.pc_hits = (Uint64 *)calloc((size_t)num_lines, sizeof(Uint64));
    if (runtime_stats.pc_hits == NULL) {
        fprintf(stderr, "No se pudieron reservar contadores para hotspots en --stats.\n");
    }
}

void statsShutdown(void) {
    free(runtime_stats.pc_hits);
    runtime_stats.pc_hits = NULL;
}

void statsRecordInstruction(int line_index) {
    if (!runtime_stats.enabled) {
        return;
    }

    runtime_stats.total_instructions++;
    runtime_stats.interval_instructions++;
    if (runtime_stats.pc_hits != NULL && line_index >= 0 && line_index < runtime_stats.num_lines) {
        runtime_stats.pc_hits[line_index]++;
    }
}

void statsRecordDecodedInstruction(const char *line_bits) {
    if (!runtime_stats.enabled || line_bits == NULL) {
        return;
    }

    // Las lineas de texto contienen 32 bits + salto de linea opcional.
    if (strlen(line_bits) < 32) {
        return;
    }

    char opcode[8];
    memcpy(opcode, line_bits + 25, 7);
    opcode[7] = '\0';

    int rd = parseBinaryField(line_bits, 20, 5);
    int rs1 = parseBinaryField(line_bits, 12, 5);
    int rs2 = parseBinaryField(line_bits, 7, 5);
    int class_index = classifyOpcode7(opcode);

    if (strcmp(opcode, "0110011") == 0) {
        statsRecordInstructionFormat(FORMAT_R);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterRead(rs2);
        statsRecordRegisterWrite(rd);
        return;
    }

    if (strcmp(opcode, "0010011") == 0) {
        statsRecordInstructionFormat(FORMAT_I);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterWrite(rd);
        return;
    }

    if (strcmp(opcode, "0000011") == 0) {
        statsRecordInstructionFormat(FORMAT_I);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterWrite(rd);
        return;
    }

    if (strcmp(opcode, "1100111") == 0) {
        statsRecordInstructionFormat(FORMAT_I);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterWrite(rd);
        return;
    }

    if (strcmp(opcode, "1110011") == 0) {
        // ecall/ebreak: contamos como formato I, pero sin lecturas/escrituras de campos.
        statsRecordInstructionFormat(FORMAT_I);
        statsRecordInstructionClass(class_index);
        return;
    }

    if (strcmp(opcode, "0100011") == 0) {
        statsRecordInstructionFormat(FORMAT_S);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterRead(rs2);
        return;
    }

    if (strcmp(opcode, "1100011") == 0) {
        statsRecordInstructionFormat(FORMAT_SB);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterRead(rs1);
        statsRecordRegisterRead(rs2);
        return;
    }

    if (strcmp(opcode, "0110111") == 0 || strcmp(opcode, "0010111") == 0) {
        statsRecordInstructionFormat(FORMAT_U);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterWrite(rd);
        return;
    }

    if (strcmp(opcode, "1101111") == 0) {
        statsRecordInstructionFormat(FORMAT_J);
        statsRecordInstructionClass(class_index);
        statsRecordRegisterWrite(rd);
        return;
    }

    statsRecordInstructionFormat(FORMAT_OTHER);
    statsRecordInstructionClass(CLASS_OTHER);
}

void statsRecordStackPointer(int current_sp_counter) {
    if (!runtime_stats.enabled) {
        return;
    }

    runtime_stats.stack_sp_adjustments++;
    if (current_sp_counter < runtime_stats.stack_sp_min) {
        runtime_stats.stack_sp_min = current_sp_counter;
    }
    if (current_sp_counter > runtime_stats.stack_sp_max) {
        runtime_stats.stack_sp_max = current_sp_counter;
    }
}

void statsRecordStackAccess(bool is_write, int stack_index) {
    if (!runtime_stats.enabled) {
        return;
    }

    if (is_write) {
        runtime_stats.stack_writes++;
    } else {
        runtime_stats.stack_reads++;
    }

    if (!runtime_stats.stack_index_seen) {
        runtime_stats.stack_index_min = stack_index;
        runtime_stats.stack_index_max = stack_index;
        runtime_stats.stack_index_seen = true;
        return;
    }

    if (stack_index < runtime_stats.stack_index_min) {
        runtime_stats.stack_index_min = stack_index;
    }
    if (stack_index > runtime_stats.stack_index_max) {
        runtime_stats.stack_index_max = stack_index;
    }
}

void statsPushCallFrame(int call_pc, int target_pc, int return_pc) {
    (void)call_pc;
    if (stack_frame_count >= STACK_FRAME_CAPACITY) {
        stack_overflow_detected = true;
        return;
    }

    StackFrameInfo *frame = &stack_frames[stack_frame_count++];
    if (stack_frame_count > stack_frame_max_depth) {
        stack_frame_max_depth = stack_frame_count;
    }
    frame->target_pc = target_pc;
    frame->return_pc = return_pc;
    frame->sp_index = sp_counter;

    uint32_t symbol_base = 0;
    const char *symbol_name = lookupSymbolName((uint32_t)target_pc, &symbol_base);
    if (symbol_name != NULL && symbol_name[0] != '\0') {
        strncpy(frame->symbol, symbol_name, sizeof(frame->symbol) - 1);
        frame->symbol[sizeof(frame->symbol) - 1] = '\0';
    } else {
        snprintf(frame->symbol, sizeof(frame->symbol), "0x%08X", (unsigned int)target_pc);
    }
}

void statsPopCallFrame(int return_target_pc) {
    if (stack_frame_count <= 0) {
        return;
    }

    if (return_target_pc == 0) {
        stack_frame_count--;
        return;
    }

    while (stack_frame_count > 0) {
        StackFrameInfo *top = &stack_frames[stack_frame_count - 1];
        stack_frame_count--;
        if (top->return_pc == return_target_pc) {
            break;
        }
    }
}

void statsRecordBranch(bool taken) {
    if (!runtime_stats.enabled) {
        return;
    }

    runtime_stats.total_branches++;
    runtime_stats.interval_branches++;
    if (taken) {
        runtime_stats.total_branches_taken++;
        runtime_stats.interval_branches_taken++;
    }
}

void statsRecordRender(double render_ms) {
    if (!runtime_stats.enabled) {
        return;
    }

    runtime_stats.total_frames++;
    runtime_stats.interval_frames++;
    runtime_stats.total_render_samples++;
    runtime_stats.interval_render_samples++;
    runtime_stats.total_render_ms += render_ms;
    runtime_stats.interval_render_ms += render_ms;
    if (render_ms > runtime_stats.max_render_ms) {
        runtime_stats.max_render_ms = render_ms;
    }
}

static void statsFormatHotspots(char *buffer, size_t buffer_size) {
    int top_indices[3] = {-1, -1, -1};
    Uint64 top_hits[3] = {0, 0, 0};

    if (runtime_stats.pc_hits == NULL || runtime_stats.num_lines <= 0) {
        snprintf(buffer, buffer_size, "sin datos");
        return;
    }

    for (int i = 0; i < runtime_stats.num_lines; ++i) {
        Uint64 hits = runtime_stats.pc_hits[i];
        if (hits == 0) {
            continue;
        }

        for (int slot = 0; slot < 3; ++slot) {
            if (hits > top_hits[slot]) {
                for (int shift = 2; shift > slot; --shift) {
                    top_hits[shift] = top_hits[shift - 1];
                    top_indices[shift] = top_indices[shift - 1];
                }
                top_hits[slot] = hits;
                top_indices[slot] = i;
                break;
            }
        }
    }

    if (top_indices[0] < 0) {
        snprintf(buffer, buffer_size, "sin datos");
        return;
    }

    size_t used = 0;
    for (int slot = 0; slot < 3; ++slot) {
        if (top_indices[slot] < 0) {
            continue;
        }

        int pc_value = text_base_addr + (top_indices[slot] * 4);
        uint32_t symbol_base = 0;
        const char *symbol_name = lookupSymbolName((uint32_t)pc_value, &symbol_base);
        int written = 0;
        if (symbol_name != NULL && symbol_name[0] != '\0') {
            uint32_t offset = ((uint32_t)pc_value >= symbol_base) ? ((uint32_t)pc_value - symbol_base) : 0U;
            written = snprintf(
                buffer + used,
                (used < buffer_size) ? (buffer_size - used) : 0,
                "%s0x%08X(%s+0x%X)=%llu",
                (used == 0) ? "" : " | ",
                pc_value,
                symbol_name,
                (unsigned int)offset,
                (unsigned long long)top_hits[slot]);
        } else {
            written = snprintf(
                buffer + used,
                (used < buffer_size) ? (buffer_size - used) : 0,
                "%s0x%08X=%llu",
                (used == 0) ? "" : " | ",
                pc_value,
                (unsigned long long)top_hits[slot]);
        }

        if (written <= 0) {
            break;
        }

        used += (size_t)written;
        if (used >= buffer_size) {
            break;
        }
    }
}

void statsMaybeReport(bool force) {
    if (!runtime_stats.enabled) {
        return;
    }

    Uint64 now = SDL_GetPerformanceCounter();
    double elapsed_seconds = (double)(now - runtime_stats.last_report_counter) / runtime_stats.perf_frequency;

    if (!force && elapsed_seconds < 1.0) {
        return;
    }

    if (elapsed_seconds <= 0.0) {
        elapsed_seconds = 0.000001;
    }

    if (!force && runtime_stats.interval_instructions == 0 && runtime_stats.interval_frames == 0) {
        runtime_stats.last_report_counter = now;
        return;
    }

    double ips = (double)runtime_stats.interval_instructions / elapsed_seconds;
    double fps = (double)runtime_stats.interval_frames / elapsed_seconds;

    double branch_taken_pct = 0.0;
    if (runtime_stats.total_branches > 0) {
        branch_taken_pct = ((double)runtime_stats.total_branches_taken * 100.0) / (double)runtime_stats.total_branches;
    }

    double avg_render_ms = 0.0;
    if (runtime_stats.interval_render_samples > 0) {
        avg_render_ms = runtime_stats.interval_render_ms / (double)runtime_stats.interval_render_samples;
    }

    char hotspots[256];
    statsFormatHotspots(hotspots, sizeof(hotspots));

    runtime_stats.report_windows++;
    fprintf(stdout,
            "[stats-window] idx=%llu dt=%.3f formats R=%llu I=%llu S=%llu SB=%llu U=%llu J=%llu OTHER=%llu | "
            "classes ALU=%llu LOAD=%llu STORE=%llu BRANCH=%llu JUMP=%llu SYSTEM=%llu OTHER=%llu\n",
            (unsigned long long)runtime_stats.report_windows,
            elapsed_seconds,
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_R],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_I],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_S],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_SB],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_U],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_J],
            (unsigned long long)runtime_stats.interval_format_counts[FORMAT_OTHER],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_ALU],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_LOAD],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_STORE],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_BRANCH],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_JUMP],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_SYSTEM],
            (unsigned long long)runtime_stats.interval_class_counts[CLASS_OTHER]);

    const char *symbol_name = lookupSymbolName((uint32_t)PC, NULL);
    const char *display_symbol = (symbol_name != NULL && symbol_name[0] != '\0') ? symbol_name : "-";
    int text_limit_addr = text_base_addr + (runtime_stats.num_lines * 4);
    uint32_t stack_top = STACK_ADDRESS_TOP;
    uint32_t stack_bottom = stackIndexToAddress(SP_LIST_CAPACITY);
    uint32_t sp_address = stackIndexToAddress(clampIntToNonNegative(sp_counter));
    char frame_summary[320];
    formatStackFrames(frame_summary, sizeof(frame_summary));

    fprintf(stdout,
            "[stats] IPS: %.0f | FPS: %.1f | Branches tomados: %.2f%% (%llu/%llu) | "
            "Latencia render avg/max: %.3f/%.3f ms | Hotspots: %s | SP: %d | PC: 0x%08X | Func: %s | Overflow: %d\n",
            ips,
            fps,
            branch_taken_pct,
            (unsigned long long)runtime_stats.total_branches_taken,
            (unsigned long long)runtime_stats.total_branches,
            avg_render_ms,
            runtime_stats.max_render_ms,
            hotspots,
            sp_counter,
            (unsigned int)PC,
            display_symbol,
            stack_overflow_detected ? 1 : 0);

    fprintf(stdout,
            "[stats-mem] text=0x%08X-0x%08X data=0x%08X-0x%08X heap=0x%08X-0x%08X "
            "stack=0x%08X-0x%08X sp=0x%08X sp_index=%d overflow=%d\n",
            (unsigned int)text_base_addr,
            (unsigned int)text_limit_addr,
            (unsigned int)data_base_addr,
            (unsigned int)data_limit_addr,
            (unsigned int)heap_base_addr,
            (unsigned int)heap_limit_addr,
            (unsigned int)stack_bottom,
            (unsigned int)stack_top,
            (unsigned int)sp_address,
            sp_counter,
            stack_overflow_detected ? 1 : 0);

    fprintf(stdout,
            "[stats-frame] depth=%d max_depth=%d frames=%s\n",
            stack_frame_count,
            stack_frame_max_depth,
            frame_summary);
    fflush(stdout);

    if (force && !runtime_stats.final_summary_emitted) {
        fprintf(stdout,
                "[stats-final] formats R=%llu I=%llu S=%llu SB=%llu U=%llu J=%llu OTHER=%llu\n",
                (unsigned long long)runtime_stats.format_counts[FORMAT_R],
                (unsigned long long)runtime_stats.format_counts[FORMAT_I],
                (unsigned long long)runtime_stats.format_counts[FORMAT_S],
                (unsigned long long)runtime_stats.format_counts[FORMAT_SB],
                (unsigned long long)runtime_stats.format_counts[FORMAT_U],
                (unsigned long long)runtime_stats.format_counts[FORMAT_J],
                (unsigned long long)runtime_stats.format_counts[FORMAT_OTHER]);

        fprintf(stdout, "[stats-final] regs-read");
        for (int reg = 0; reg < 32; ++reg) {
            fprintf(stdout, " x%d=%llu", reg, (unsigned long long)runtime_stats.reg_reads[reg]);
        }
        fputc('\n', stdout);

        fprintf(stdout, "[stats-final] regs-write");
        for (int reg = 0; reg < 32; ++reg) {
            fprintf(stdout, " x%d=%llu", reg, (unsigned long long)runtime_stats.reg_writes[reg]);
        }
        fputc('\n', stdout);

        int max_depth_from_initial = runtime_stats.stack_sp_max - runtime_stats.stack_sp_initial;
        if ((runtime_stats.stack_sp_initial - runtime_stats.stack_sp_min) > max_depth_from_initial) {
            max_depth_from_initial = runtime_stats.stack_sp_initial - runtime_stats.stack_sp_min;
        }

        fprintf(stdout,
                "[stats-final] stack sp_initial=%d sp_current=%d sp_min=%d sp_max=%d max_depth=%d "
                "adjusts=%llu reads=%llu writes=%llu idx_min=%d idx_max=%d frames=%d overflow=%d\n",
                runtime_stats.stack_sp_initial,
                sp_counter,
                runtime_stats.stack_sp_min,
                runtime_stats.stack_sp_max,
                max_depth_from_initial,
                (unsigned long long)runtime_stats.stack_sp_adjustments,
                (unsigned long long)runtime_stats.stack_reads,
                (unsigned long long)runtime_stats.stack_writes,
                runtime_stats.stack_index_seen ? runtime_stats.stack_index_min : runtime_stats.stack_sp_initial,
                runtime_stats.stack_index_seen ? runtime_stats.stack_index_max : runtime_stats.stack_sp_initial,
                stack_frame_max_depth,
                stack_overflow_detected ? 1 : 0);

        fflush(stdout);
        runtime_stats.final_summary_emitted = true;
    }

    if (runtime_stats.window != NULL) {
        char title[256];
        snprintf(title,
                 sizeof(title),
                 "Emulador | IPS %.0f | FPS %.1f | BR %.1f%% | R %.2fms",
                 ips,
                 fps,
                 branch_taken_pct,
                 avg_render_ms);
        SDL_SetWindowTitle(runtime_stats.window, title);
    }

    runtime_stats.interval_instructions = 0;
    runtime_stats.interval_frames = 0;
    runtime_stats.interval_branches = 0;
    runtime_stats.interval_branches_taken = 0;
    runtime_stats.interval_render_samples = 0;
    runtime_stats.interval_render_ms = 0.0;
    memset(runtime_stats.interval_format_counts, 0, sizeof(runtime_stats.interval_format_counts));
    memset(runtime_stats.interval_class_counts, 0, sizeof(runtime_stats.interval_class_counts));
    runtime_stats.last_report_counter = now;
}

int tracePrintf(const char *fmt, ...) {
    if (!trace_enabled) {
        return 0;
    }

    va_list args;
    va_start(args, fmt);
    int written = vfprintf(stdout, fmt, args);
    va_end(args);
    return written;
}

#define EDU_PIPELINE_MAX_EVENTS 6000ULL
static Uint64 edu_pipeline_emitted_events = 0;
static bool edu_pipeline_truncated_notice = false;

static void emitEducationalTrace(
    const char *line_bits,
    const char *opcode,
    const char *mnemonic,
    const char *instruction_type,
    int pc_before,
    int pc_after
) {
    if (!edu_pipeline_enabled || line_bits == NULL || strlen(line_bits) < 32) {
        return;
    }

    if (edu_pipeline_emitted_events >= EDU_PIPELINE_MAX_EVENTS) {
        if (!edu_pipeline_truncated_notice) {
            fprintf(stdout,
                    "[edu-pipeline] truncated max_events=%llu\n",
                    (unsigned long long)EDU_PIPELINE_MAX_EVENTS);
            fflush(stdout);
            edu_pipeline_truncated_notice = true;
        }
        return;
    }

    int rd = parseBinaryField(line_bits, 20, 5);
    int rs1 = parseBinaryField(line_bits, 12, 5);
    int rs2 = parseBinaryField(line_bits, 7, 5);
    int class_index = classifyOpcode7(opcode);
    if (class_index < 0 || class_index >= CLASS_COUNT) {
        class_index = CLASS_OTHER;
    }

    edu_pipeline_emitted_events++;
    fprintf(stdout,
            "[edu-pipeline] seq=%llu pc=0x%08X next=0x%08X mnemonic=%s type=%s class=%s rd=%d rs1=%d rs2=%d\n",
            (unsigned long long)edu_pipeline_emitted_events,
            (unsigned int)pc_before,
            (unsigned int)pc_after,
            (mnemonic != NULL && mnemonic[0] != '\0') ? mnemonic : "unknown",
            (instruction_type != NULL && instruction_type[0] != '\0') ? instruction_type : "OTHER",
            CLASS_NAMES[class_index],
            rd,
            rs1,
            rs2);
}

const int AMPLITUDE = 28000;
const int FREQUENCY = 44100;


int sp_counter = 100;


int PC = DEFAULT_TEXT_INIT;
int create_data = 0;
int text_base_addr = DEFAULT_TEXT_INIT;
int text_entry_addr = DEFAULT_TEXT_INIT;
int data_base_addr = DEFAULT_DATA_INIT_DIR;
int data_limit_addr = DEFAULT_DATA_INIT_DIR;
int heap_base_addr = DEFAULT_DATA_INIT_DIR + 0x1000;
int heap_limit_addr = DEFAULT_DATA_INIT_DIR + 0x1000;
bool stack_overflow_detected = false;
bool emulator_halt_requested = false;

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;


int size_coord = 3000;
// Luego, simplemente asigna el puntero, asegurándote de que no se modifique externamente:
//En instruccion add
int saved_pc;
char *saved_register;
int coord_x;
int coord_y;
//En instruccion sw
int color_gp;

//Deteccion de teclas

int pressed_key; //variable que obtendra el int y char del ascii obtenido
int KEY_STATUS_ADDRESS = 0; //Direccion del status donde se guarda el ASCII de la tecla presionada




int sp_list[SP_LIST_CAPACITY] = {0};
int sp_pointer = 0;
int last_ra;
int neg_counter;

void resetProgramMetadata(void) {
    text_base_addr = DEFAULT_TEXT_INIT;
    text_entry_addr = DEFAULT_TEXT_INIT;
    data_base_addr = DEFAULT_DATA_INIT_DIR;
    data_limit_addr = DEFAULT_DATA_INIT_DIR;
    heap_base_addr = DEFAULT_DATA_INIT_DIR + 0x1000;
    heap_limit_addr = heap_base_addr;

    stack_overflow_detected = false;
    emulator_halt_requested = false;
    riscv_test_result = 0;
    stack_frame_count = 0;
    stack_frame_max_depth = 0;
    memset(stack_frames, 0, sizeof(stack_frames));

    sp_counter = 100;
    PC = text_entry_addr;
    create_data = 0;
    memset(sp_list, 0, sizeof(sp_list));
}

void setProgramLayout(int text_base, int text_limit, int data_base, int data_limit, int entry_point) {
    text_base_addr = text_base;
    text_entry_addr = entry_point;
    data_base_addr = data_base;
    data_limit_addr = data_limit;

    if (text_limit < text_base_addr) {
        text_limit = text_base_addr;
    }
    if (text_entry_addr < text_base_addr || text_entry_addr >= text_limit) {
        text_entry_addr = text_base_addr;
    }
    if (data_limit_addr < data_base_addr) {
        data_limit_addr = data_base_addr;
    }

    heap_base_addr = data_limit_addr + 0x1000;
    if (heap_base_addr < data_limit_addr) {
        heap_base_addr = data_limit_addr;
    }
    heap_limit_addr = heap_base_addr;

    stack_overflow_detected = false;
    emulator_halt_requested = false;
    PC = text_entry_addr;
}

static bool isValidSpIndex(int index, const char *context) {
    if (index >= 0 && index < SP_LIST_CAPACITY) {
        return true;
    }

    stack_overflow_detected = true;
    fprintf(stderr,
            "Stack emulado fuera de rango en %s: index=%d, sp_counter=%d, capacidad=%d\n",
            context, index, sp_counter, SP_LIST_CAPACITY);
    fprintf(stdout,
            "[stack-overflow] context=%s index=%d sp_counter=%d capacity=%d\n",
            context, index, sp_counter, SP_LIST_CAPACITY);
    fflush(stdout);
    return false;
}

int colores_guardados[COLOR_BUFFER_CAPACITY]={0};

static int32_t readRegisterSigned(Estructura_register *reg) {
    if (reg == NULL) {
        return 0;
    }
    if (strcmp(reg->mnemonic, "zero") == 0) {
        return 0;
    }
    return (int32_t)reg->value;
}

static uint32_t readRegisterUnsigned(Estructura_register *reg) {
    return (uint32_t)readRegisterSigned(reg);
}

void add(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, Coordenada *coordTable) {
    char rs1[6];
    char rs2[6];
    char rd[6];

    strncpy(rs2, lineas[numero_linea] + 7, 5);
    rs2[5] = '\0';

    strncpy(rs1, lineas[numero_linea] + 12, 5);
    rs1[5] = '\0';

    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    Estructura_register *data_rd = find_register(table, rd);

    if (data_rs1 && data_rs2 && data_rd) {
        if (strcmp(data_rs1->mnemonic, "zero") == 0) {
            data_rs1->value = 0;
        }
        if (strcmp(data_rs2->mnemonic, "zero") == 0) {
            data_rs2->value = 0;
        }

        int result = data_rs1->value + data_rs2->value;
        data_rd->value = result;

        printf("Operación ADD: %s(%d) + %s(%d) = %s(%d)\n\n",
           data_rs1->mnemonic, data_rs1->value,
           data_rs2->mnemonic, data_rs2->value,
           data_rd->mnemonic, data_rd->value);
        
                if(strcmp(data_rs2->mnemonic,"gp") == 0 || strcmp(data_rs1->mnemonic,"gp") == 0){
                    saved_pc = PC;
                    if(strcmp(data_rs1->mnemonic,"gp") == 0){
                        int direccion_gp = data_rs2->value;
                        direccion_gp = direccion_gp/4;
                        printf("Direccion gp: %d\n",direccion_gp);
                        coord_x = coordTable[direccion_gp].x;
                        coord_y = coordTable[direccion_gp].y;
                        data_rd->value = direccion_gp;
                        saved_register = data_rd->mnemonic;
                        return;
                    }

                    else{
                        int direccion_gp = data_rs1->value;
                        direccion_gp = direccion_gp/4;
                        printf("Direccion gp: %d\n",direccion_gp);
                        coord_x = coordTable[direccion_gp].x;
                        coord_y = coordTable[direccion_gp].y;
                        data_rd->value = direccion_gp;
                        saved_register = data_rd->mnemonic;
                        return;
                    }
            }

        
    } else {
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        if (!data_rd) printf("Registro no encontrado: %s\n", rd);
    }
}



void sub(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table) {
    char rs1[6];
    char rs2[6];
    char rd[6];

    strncpy(rs2, lineas[numero_linea] + 7, 5);
    rs2[5] = '\0';

    strncpy(rs1, lineas[numero_linea] + 12, 5);
    rs1[5] = '\0';

    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    Estructura_register *data_rd  = find_register(table, rd);

    if (data_rs1 && data_rs2 && data_rd) {
        if (strcmp(data_rs1->mnemonic, "zero") == 0) {
            data_rs1->value = 0;
        }
        if (strcmp(data_rs2->mnemonic, "zero") == 0) {
            data_rs2->value = 0;
        }

        int result = data_rs1->value - data_rs2->value;
        data_rd->value = result;

        printf("Operación Sub: %s(%d) - %s(%d) = %s(%d)\n\n",
               data_rs1->mnemonic, data_rs1->value,
               data_rs2->mnemonic, data_rs2->value,
               data_rd->mnemonic, data_rd->value);
    } else {
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        if (!data_rd)  printf("Registro no encontrado: %s\n", rd);
    }
}


void jal(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table){

    char rd[6];  // Array para rd
    char imm[21];  // Array para el valor inmediato, 20 bits + 1 para el carácter nulo

    
    //printf("Procesando línea %d: %s\n", numero_linea+3, lineas[numero_linea]);  // Añade \n para mejor formato

    strncpy(rd, lineas[numero_linea] + 20, 5); // Extrae rd
    rd[5] = '\0';  // Asegura el carácter nulo al final

    // Construir el inmediato de acuerdo a los índices proporcionados
    imm[0] = lineas[numero_linea][0];  // Primer bit
    strncpy(imm + 1, lineas[numero_linea] + 12, 8);  // Bits del 12 al 19
    imm[9] = lineas[numero_linea][11];  // Bit en la posición 11
    strncpy(imm + 10, lineas[numero_linea] + 1, 10);  // Bits del 1 al 10
    imm[20] = '\0';  // Asegura el carácter nulo al final

    //printf("Inmediato binario: %s\n", imm);

    // Convertir el inmediato binario a un número
    int immediate = (int)strtol(imm, NULL, 2);

    // Verificar y extender el signo si es necesario
    if (imm[0] == '1') {
        immediate -= (1L << 20);  // Extiende el signo a 20 bits
    }


    immediate = immediate * 2;

    printf("Inmediato convertido a decimal: %d\n", immediate);

    // Buscar los registros en la tabla hash
    Estructura_register *data_rd = find_register(table, rd);

    printf("jal rd[%s], %d\n",data_rd->mnemonic, immediate);


    if (data_rd) {
        // Realizar la operación JAL

        int result = PC + immediate;
        int return_pc = PC + 4;
        if (strcmp(data_rd->mnemonic, "zero") == 0) {
            data_rd->value = 0;
        } else {
            data_rd->value = return_pc;
        }
        if (strcmp(data_rd->mnemonic, "ra") == 0) {
            statsPushCallFrame(PC, result, return_pc);
        }


        // Actualizar el valor en el registro rd
        //data_rd->value = result + 4;

        printf("Jump and Link (JAL): Se actualiza %s a %d y salta a PC = %d\n",

               data_rd->mnemonic, result, result + 4);
               printf("#########################################################################################\n\n");


        PC = result;

    } else {
        // Si el registro rd no se encuentra, informar el error
        printf("Registro no encontrado: %s\n", rd);
    }
}

void lui(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table){
    char rd[6];
    char imm[21]; // Espacio para 20 bits más el carácter nulo

    // Extrae rd
    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';

    // Extrae el inmediato
    strncpy(imm, lineas[numero_linea], 20);
    imm[20] = '\0';

    // Convierte el inmediato binario a número
    int immediate = (int)strtol(imm, NULL, 2);

    // Buscar registro en la tabla
    Estructura_register *data_rd = find_register(table, rd);
    printf("El inmediato del LUI es: %d\n", immediate);

    if(strcmp(data_rd->mnemonic,"zero") == 0){

        data_rd->value=0;

    }

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("Carga Superior Inmediata (LUI): Valor inmediato después del desplazamiento = %d\n", immediate);
    printf("lui %s, %d\n", data_rd->mnemonic, immediate);


    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate;
        printf("LUI: Se actualiza %s a %d\n\n", data_rd->mnemonic, immediate);

    } else {
        // Registro no encontrado
        printf("Registro no encontrado: %s\n", rd);
        exit(-1);

    }

}

void auipc(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table){

    char rd[6];
    char imm[21]; // Espacio para 20 bits más el carácter nulo

    // Extrae rd
    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';

    // Extrae el inmediato
    strncpy(imm, lineas[numero_linea], 20);
    imm[20] = '\0';

    // Convierte el inmediato binario a número
    int immediate = (int)strtol(imm, NULL, 2);

    // Extiende el signo a 20 bits evitando shift de valor negativo.
    if (imm[0] == '1') {
        immediate -= (1L << 20);
    }



    printf("El inmediato del AUIPC es: %d\n", immediate);

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("(AUIPC): Valor inmediato después del desplazamiento = %d\n", immediate);


    // Buscar registro en la tabla
    Estructura_register *data_rd = find_register(table, rd);

    if (strcmp(data_rd->mnemonic,"zero") == 0){

        data_rd->value = 0;
    }

    printf("auipc %s, %d\n", data_rd->mnemonic, immediate);

    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate + PC;
        printf("AUIPC: Se actualiza %s a %d\n", data_rd->mnemonic, immediate);
        printf("El valor de PC en AUIPC es de: %d\n", PC);

    } else {
        // Registro no encontrado
        printf("Registro no encontrado: %s\n", rd);
        exit(-1);

    }


}


//#################################################FIN DE INSTRUCCIONES QUEMADAS##############################################################################################





bool beq(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value){



    (void)lineas;
    (void)numero_linea;
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);

    int rs1_value = (strcmp(data_rs1->mnemonic, "zero") == 0) ? 0 : data_rs1->value;
    int rs2_value = (strcmp(data_rs2->mnemonic, "zero") == 0) ? 0 : data_rs2->value;

    printf("La instruccion es: beq %s,%s,%d\n", data_rs1->mnemonic,data_rs2->mnemonic,imm_value);

    if (data_rs1 && data_rs2) {

       // int rs1_value = data_rs1->value;
       // int rs2_value = data_rs2->value;

        if (rs1_value == rs2_value) {
            
            printf("El valor de PC antes del beq es: %d\n", PC);

            PC = PC + imm_value; 
            printf("El valor de PC despues del beq es: %d\n", PC);
            return true;


        } else {
            printf("El valor de rs1[%s](%d) != rs2[%s](%d)\n",data_rs1->mnemonic,rs1_value,data_rs2->mnemonic, rs2_value);
            PC = PC + 4;
            return false;

        }
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return false;
    }
}



bool bge (char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value){



    (void)lineas;
    (void)numero_linea;
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);

    int rs1_value = (strcmp(data_rs1->mnemonic, "zero") == 0) ? 0 : data_rs1->value;
    int rs2_value = (strcmp(data_rs2->mnemonic, "zero") == 0) ? 0 : data_rs2->value;

    printf("La instruccion es: bge %s,%s,%d\n", data_rs1->mnemonic,data_rs2->mnemonic,imm_value);


    if (data_rs1 && data_rs2) {
       // int rs1_value = data_rs1->value;
       // int rs2_value = data_rs2->value;

        if (rs1_value >= rs2_value) {
            
            printf("El valor de PC antes del bge es: %d\n", PC);

            PC = PC + imm_value; 
            printf("El valor de PC despues del bge es: %d\n", PC);


            return true;
        } else {
            PC = PC + 4;

            return false;
        }
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return false;
    }
}


bool blt(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value){



    (void)lineas;
    (void)numero_linea;
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);

    
    if(PC == 4195296){

        printf("rs1(%s)[%d] < rs2(%s)[%d]\n",data_rs1->mnemonic,data_rs1->value,data_rs2->mnemonic,data_rs2->value);


    }


    int rs1_value = (strcmp(data_rs1->mnemonic, "zero") == 0) ? 0 : data_rs1->value;
    int rs2_value = (strcmp(data_rs2->mnemonic, "zero") == 0) ? 0 : data_rs2->value;

    printf("La instruccion es: blt %s,%s,%d\n", data_rs1->mnemonic,data_rs2->mnemonic,imm_value);

    if (data_rs1 && data_rs2) {
        //int rs1_value = data_rs1->value;
        //int rs2_value = data_rs2->value;

        if (rs1_value < rs2_value) {
            
            printf("El valor de PC antes del blt es: %d\n", PC);

            PC = PC + imm_value; 
            printf("El valor de PC despues del blt es: %d\n", PC);
            return true;

        } else {
            PC = PC + 4;
            return false;

        }
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return false;
    }


}



bool bne (char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value){



    (void)lineas;
    (void)numero_linea;
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);

    int rs1_value = (strcmp(data_rs1->mnemonic, "zero") == 0) ? 0 : data_rs1->value;
    int rs2_value = (strcmp(data_rs2->mnemonic, "zero") == 0) ? 0 : data_rs2->value;

    if(PC == 4197636){
        imm_value = 3796;
    }
    else if(PC == 4197696){
        imm_value = 3684;
    }

    else if(PC == 4197756){
        imm_value = 3520;
    }

    else if(PC == 4197816){
        imm_value = 3512;
    }

    printf("La instruccion es: bne %s,%s,%d\n", data_rs1->mnemonic,data_rs2->mnemonic,imm_value);


    if (data_rs1 && data_rs2) {
       // int rs1_value = data_rs1->value;
       // int rs2_value = data_rs2->value;

        if (rs1_value != rs2_value) {
            
            printf("El valor de PC antes del bne es: %d\n", PC);
            PC = PC + imm_value; 
            printf("El valor de PC despues del bne es: %d\n", PC);


            return true;
        } else {
            PC = PC + 4;

            return false;
        }
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return false;
    }
}

void bltu(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,
    char *rs1,
    char *rs2,
    int imm_value) {
    (void)lineas;
    (void)numero_linea;

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    if (data_rs1 == NULL || data_rs2 == NULL) {
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return;
    }

    uint32_t rs1_value = readRegisterUnsigned(data_rs1);
    uint32_t rs2_value = readRegisterUnsigned(data_rs2);
    printf("La instruccion es: bltu %s,%s,%d\n", data_rs1->mnemonic, data_rs2->mnemonic, imm_value);

    if (rs1_value < rs2_value) {
        PC = PC + imm_value;
    } else {
        PC = PC + 4;
    }
}

void bgeu(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,
    char *rs1,
    char *rs2,
    int imm_value) {
    (void)lineas;
    (void)numero_linea;

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    if (data_rs1 == NULL || data_rs2 == NULL) {
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        return;
    }

    uint32_t rs1_value = readRegisterUnsigned(data_rs1);
    uint32_t rs2_value = readRegisterUnsigned(data_rs2);
    printf("La instruccion es: bgeu %s,%s,%d\n", data_rs1->mnemonic, data_rs2->mnemonic, imm_value);

    if (rs1_value >= rs2_value) {
        PC = PC + imm_value;
    } else {
        PC = PC + 4;
    }
}

void audio_callback(void* userdata, Uint8* stream, int len) {
    static double phase = 0.0;
    Sint16* buffer = (Sint16*)stream;
    int length = len / 2; // 2 bytes per sample for AUDIO_S16SYS
    double frequency = *(double*)userdata;

    for (int i = 0; i < length; i++, phase += 1.0) {
        double time = phase / FREQUENCY;
        buffer[i] = (Sint16)(AMPLITUDE * sin(2.0 * M_PI * frequency * time));  // Simple sine wave
        if (phase >= FREQUENCY) phase -= FREQUENCY;
    }
}


//  IMPORTANTE No sabemos que hacer todavia con este ecall

void ecall(Diccionario_registros *table){

    Estructura_register *data_a0 = find_register(table, "01010"); //para delay (ms) y sonido

    Estructura_register *data_a1 = find_register(table, "01011"); //tiempo de sonido en ms

    Estructura_register *data_a7 = find_register(table, "10001"); //tipo de ecall

    if (riscv_test_mode && data_a7 != NULL && data_a0 != NULL && data_a7->value == 93) {
        riscv_test_result = data_a0->value;
        fprintf(stdout,
                "[riscv-test] ecall-exit a0=%d result=%s\n",
                riscv_test_result,
                (riscv_test_result == 0) ? "PASS" : "FAIL");
        fflush(stdout);
        emulator_halt_requested = true;
        return;
    }


    //Syscall de delay
    if(data_a7->value == 32){

        printf("Ecall de delay de %d ms\n", data_a0->value);
        Uint32 delay_ms = (data_a0->value > 0) ? (Uint32)data_a0->value : 0U;
        SDL_Delay(delay_ms);

    }
    //Syscall de MIDIOut
   else if (data_a7->value == 31) {  // Syscall para generar un tono
        SDL_Init(SDL_INIT_AUDIO);

        SDL_AudioSpec spec;
        double frequency = 1000; // A tone, 1kHz

        SDL_zero(spec);
        spec.freq = FREQUENCY;
        spec.format = AUDIO_S16SYS;
        spec.channels = 1;
        spec.samples = 2048;
        spec.callback = audio_callback;
        spec.userdata = &frequency;

        SDL_AudioDeviceID device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
        SDL_PauseAudioDevice(device, 0); // Start audio
        Uint32 play_ms = (data_a1->value > 0) ? (Uint32)data_a1->value : 0U;
        SDL_Delay(play_ms); // Play for 1 second
        SDL_PauseAudioDevice(device, 1); // Stop audio

        SDL_CloseAudioDevice(device);
    }

    else{

        srand((unsigned int)time(NULL));   // Initialization, should only be called once.
        int r = rand()%4;      // Returns a pseudo-random integer between 0 and RAND_MAX.
        data_a0->value = r;

    }

}

void addi(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, char *rs1, char *rd, int imm_value) {
    (void)lineas;
    (void)numero_linea;
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd  = find_register(table, rd);

    if(strcmp(data_rs1->mnemonic,"zero") == 0){
        data_rs1->value = 0;

    }

    if(strcmp(data_rd->mnemonic,"zero") == 0){
        data_rd->value = 0;
        return;

    }


    if (data_rs1 && data_rd) {
        // Realizar la operación addi
        printf("Esta es la instrucción: addi %s, %s, %d\n", data_rd->mnemonic, data_rs1->mnemonic, imm_value);

        // Simulación específica para la manipulación del stack pointer
        if (strcmp(data_rs1->mnemonic, "sp") == 0 && strcmp(data_rd->mnemonic, "sp") == 0) {
                int current_sp_value = data_rs1->value;
                int next_sp_value = current_sp_value + imm_value;
                data_rd->value = next_sp_value;

                if(imm_value<0){
                    sp_counter = sp_counter + abs(imm_value)/4;
                    printf("Imm negativo: sp_counter = %d\n", sp_counter);
                }

                else{
                    sp_counter = sp_counter - abs(imm_value)/4;
                    printf("Imm positivo: sp_counter = %d\n", sp_counter);
                }

                if (!isValidSpIndex(sp_counter, "addi(sp,sp,imm)")) {
                    if (sp_counter < 0) {
                        sp_counter = 0;
                    } else if (sp_counter >= SP_LIST_CAPACITY) {
                        sp_counter = SP_LIST_CAPACITY - 1;
                    }
                }
                statsRecordStackPointer(sp_counter);

            }


        else{
        int result = data_rs1->value + imm_value;
        data_rd->value = result;
        printf("Operación Addi: %s(%d) + %d = %s(%d)\n\n",
               data_rs1->mnemonic, data_rs1->value,
               imm_value,
               data_rd->mnemonic, data_rd->value);

        }
    }


    else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1){
            printf("Registro no encontrado: %s\n", rs1);
            exit(-1);
            }
        if (!data_rd){
            printf("Registro no encontrado: %s\n", rd);
            exit(-1);
            }


    }
}


void lw (char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, char *rs1, char *rd, int imm_value,
    DiccionarioData *table_data) {
    (void)lineas;
    (void)numero_linea;

    int valor_memoria = 0;

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd  = find_register(table, rd);

    if (data_rs1 == NULL) {
        printf("Registro no encontrado: %s\n", rs1);
                        exit(-1);

        return;
    }

    if (data_rd == NULL) {
        printf("Registro no encontrado: %s\n", rd);
                exit(-1);

        return;
    }

    if(strcmp(data_rs1->mnemonic, "zero") == 0){
        data_rs1->value = 0;
        data_rd->value = 0;
        return;
    }



    int auipc_result = data_rs1->value;  // Aca esta auipc_result = PC_auipc + auipc_imm*2^(12)

    printf("El auipc_result corresponde a: %d\n", auipc_result); 
    printf("El valor actual de PC es: %d\n", PC);
    printf("Los registros son: rd(%s) y rs1(%s)\n",data_rd->mnemonic,data_rs1->mnemonic);
    printf("La instruccion es: lw %s, %d(%s)\n", data_rd->mnemonic,imm_value,data_rs1->mnemonic);


    int llave_diccionario = auipc_result + imm_value; 
    printf("La direccion del data es: %d\n",llave_diccionario);

    int mmio_value = 0;
    if (mmioRead32(mmio_bus, llave_diccionario, &mmio_value)) {
        data_rd->value = mmio_value;
        debugCheckWatchpoint(false, llave_diccionario, mmio_value, table);
        printf("MMIO read [%d] => %d en %s.\n", llave_diccionario, mmio_value, data_rd->mnemonic);
        return;
    }

    estructura_data *data_memory = find_data(table_data,llave_diccionario);
    if (data_memory == NULL) {
        printf("LLave no encontrada: %d\n", llave_diccionario);
        if (llave_diccionario < 0) {
            uint32_t canonical_decimal = (uint32_t)llave_diccionario;

            printf("El valor canónico decimal del inmediato negativo es: %u\n", canonical_decimal);
            printf("El valor canónico decimal se guarda en: rd(%s)\n",data_rd->mnemonic);
            data_rd->value = (int32_t)canonical_decimal;
            return;

        }
        else {
            if (strcmp(data_rs1->mnemonic, "sp") == 0) {

                if (PC == 4196832  && !bbman){
                    data_rd->value = 1;
                    //int index = sp_counter + (imm_value / 4)-1;
                    return;
                }

                int index = sp_counter + (imm_value / 4);
                if (!isValidSpIndex(index, "lw(sp+imm)")) {
                    return;
                }

                data_rd->value = sp_list[index];
                statsRecordStackAccess(false, index);
                debugCheckWatchpoint(false, llave_diccionario, data_rd->value, table);


                printf("Cargado el valor de %d en el registro %s del sp_list[%d]\n", sp_list[index], data_rd->mnemonic,index);
                printf("Contenido actual de sp_list (stack):\n");
                for (int i = 98; i <= 120; i++) {  // Asume que 'sp' es el índice del último elemento usado en el stack
                    printf("sp_list[%d] = %d\n", i, sp_list[i]);
                }
                return;
            } 
        }

    }
    

    else{

        valor_memoria = data_memory->valor;
        data_rd->value = valor_memoria;
        debugCheckWatchpoint(false, llave_diccionario, data_rd->value, table);
        printf("Registro %s(%s) es actualizado con el valor %d\n", data_rd->mnemonic, rd, valor_memoria);

    }




    return;
}


void sw(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value, 
    DiccionarioData *table_data) {
    (void)lineas;
    (void)numero_linea;

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);

    estructura_data *p1_score = find_data(table_data, 268501028);
    estructura_data *p2_score = find_data(table_data, 268501032);

    estructura_data *bomb_active = find_data(table_data, 268501160);

    estructura_data *contador = find_data(table_data, 268501100);

    estructura_data *corrimiento_niveles = find_data(table_data, 268501232);

    estructura_data *timer_invulnerability = find_data(table_data, 268501248);

    estructura_data *computer_speed = find_data(table_data, 268501112);

    estructura_data *computer_count = find_data(table_data, 268501096);

    estructura_data *bomb_active_2 = find_data(table_data, 268501248);

    estructura_data *timer_invul = find_data(table_data, 268501248);

    estructura_data *timer_movement = find_data(table_data, 268501244);

    estructura_data *enemy_movement = find_data(table_data, 268501216);


    if ((PC == 4196620) || ((PC == 4196628) && !bbman)) {
        if (p1_score != NULL) {
            p1_score->valor = 0;
            printf("P1 score reset to 0 at address 268501028\n");
        }
        if (p2_score != NULL) {
            p2_score->valor = 0;
            printf("P2 score reset to 0 at address 268501032\n");
        }
    }

    if (PC == 4199776 || PC == 4200084 || PC == 4194564){
        bomb_active->valor = 0;

        return;
    }

    if (PC == 4200940){
        bomb_active->valor = 1;
        return;
    } 

    if(PC == 4198604){
        contador->valor = 0;
        return;
    }

    if(PC == 4194508){
        corrimiento_niveles->valor = 0;
        return;
    }
    if(PC == 4194548){
        computer_speed->valor = 0;
        return;
    }
    if(PC == 4194556){
        computer_count->valor = 0;
        return;
    }
    if(PC == 4194572 || PC == 4195236 || PC == 4199952 || PC == 4200228 || PC == 4201160){
        bomb_active_2->valor = 0;
        return;
    }
    if(PC == 4200564){
        timer_movement->valor = 0;
        return;
    
    }
    if(PC == 4203272){
        enemy_movement->valor = 0;
        return;
    }

    if(PC == 4194516 || PC == 4194888 || PC == 4195244){
        timer_invulnerability->valor = 0;
        timer_invul->valor = 0;
        return;
    }






    if (data_rs1 == NULL) {
        printf("Registro no encontrado: %s\n", rs1);
        exit(-1);

        return;
    }

    if (data_rs2 == NULL) {
        printf("Registro no encontrado: %s\n", rs2);
        exit(-1);

        return;
    }

    if(strcmp(data_rs2->mnemonic, "zero") == 0){
        data_rs2->value = 0;
    }


    printf("Los registros son rs1(%s) y rs2(%s)\n", data_rs1->mnemonic,data_rs2->mnemonic);
    printf("La instruccion es: sw %s{%d}, %d(%s){%d}\n", data_rs2->mnemonic,data_rs2->value, imm_value, data_rs1->mnemonic, data_rs1->value);

    int base_address = data_rs1->value;
    int offset = imm_value;
    int effective_address = base_address + offset;

    if (mmioWrite32(mmio_bus, effective_address, data_rs2->value)) {
        debugCheckWatchpoint(true, effective_address, data_rs2->value, table);
        printf("MMIO write [%d] <= %d desde %s.\n", effective_address, data_rs2->value, data_rs2->mnemonic);
        return;
    }



    // Buscar o crear el nodo en la tabla de datos para la dirección efectiva
    estructura_data *data_memory = find_data(table_data, effective_address);

    if (data_memory == NULL) {
        if(imm_value < 0){

            printf("No existe una dirección de memoria para almacenar, creando nueva entrada.\n");
            uint32_t canonical_decimal = (uint32_t)effective_address;
            data_rs2->value = (int32_t)canonical_decimal;
            printf("El valor canónico decimal del inmediato negativo es: %u\n", canonical_decimal);
            printf("Se almacenara %s en el registro %d.\n",data_rs2->mnemonic ,data_rs2->value);

            return;


        }
        else if (strcmp(data_rs1->mnemonic,"sp") == 0){
        // Calcula el índice en sp_list usando sp y el offset inmediato
               
                int index = imm_value/4 + sp_counter;
                if (!isValidSpIndex(index, "sw(sp+imm)")) {
                    return;
                }
                sp_list[index] = data_rs2->value;
                statsRecordStackAccess(true, index);
                debugCheckWatchpoint(true, effective_address, data_rs2->value, table);
                printf("sp_list[%d]=%d\n", index, sp_list[index]);
                printf("Almacenado el valor %d de %s en el índice de stack %d\n", data_rs2->value, data_rs2->mnemonic, index);
                for (int i = 98; i <= 120; i++) {  // Asume que 'sp' es el índice del último elemento usado en el stack
                    printf("sp_list[%d] = %d\n", i, sp_list[i]);
                }

                return;
        }
        data_rs1->value = data_rs2->value;
        debugCheckWatchpoint(true, effective_address, data_rs2->value, table);
        return;
    } 


    else {


        // Si existe, actualizamos el valor
        data_memory->valor = data_rs2->value;
        debugCheckWatchpoint(true, effective_address, data_rs2->value, table);
        printf("Almacenado el valor %d de %s en la dirección de memoria %d\n", data_rs2->value, data_rs2->mnemonic, effective_address);

    }

}




void sll(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,  char *rs2, char *rs1, char *rd){
    (void)lineas;
    (void)numero_linea;


    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    Estructura_register *data_rd = find_register(table, rd);

    if(strcmp(data_rs1->mnemonic,"zero") == 0){
        data_rs1->value = 0;
    }

    if(strcmp(data_rs2->mnemonic,"zero") == 0){
        data_rs2->value = 0;
    }


    printf("La instruccion es: sll %s,%s(%d),%s(%d)\n",data_rd->mnemonic,data_rs1->mnemonic,data_rs1->value,data_rs2->mnemonic,data_rs2->value);

    // Verificar que los registros fueron encontrados
    if (data_rs1 == NULL || data_rs2 == NULL || data_rd == NULL) {
        printf("Error: Registro no encontrado.\n");
        exit(-1);

        return;
    }


    int rs1_value = data_rs1->value;
    int rs2_value = data_rs2->value;

    int result = rs1_value << rs2_value;

    data_rd->value = result;
    printf("El shift resultante sera de: rd(%s){%d}\n",data_rd->mnemonic, result);



}


void xor(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,  char *rs2, char *rs1, char *rd) {
    (void)lineas;
    (void)numero_linea;
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    Estructura_register *data_rd = find_register(table, rd);

    printf("La instruccion es xor %s,%s(%d),%s(%d)\n", data_rd->mnemonic,data_rs1->mnemonic,data_rs1->value,data_rs2->mnemonic,data_rs2->value);

    if(strcmp(data_rs1->mnemonic, "zero") == 0){

        data_rs1->value = 0;

    }

    if(strcmp(data_rs2->mnemonic, "zero") == 0){

        data_rs2->value = 0;

    }


    if (data_rs1 && data_rs2 && data_rd) {
        int result = data_rs1->value ^ data_rs2->value;
        data_rd->value = result;
        printf("Result of XOR: %d\n", result);
        printf("El valor resultante es: %s(%d)\n", data_rd->mnemonic,data_rd->value);


    } else {
        printf("Error: Some register not found.\n");
        exit(-1);

    }
}

void xori(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,  char *rs1, char *rd, int imm_value) {
    (void)lineas;
    (void)numero_linea;

    // Extraer los nombres de los registros y el inmediato de la línea
    // Suponiendo que los registros e inmediato están en un formato específico en la línea

    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd = find_register(table, rd);

    if(strcmp(data_rs1->mnemonic, "zero") == 0){
        data_rs1->value = 0;

    }

    printf("La instruccion es xori %s,%s(%d),%d\n", data_rd->mnemonic,data_rs1->mnemonic,data_rs1->value,imm_value);

    // Verificar que los registros fueron encontrados
    if (data_rs1 == NULL || data_rd == NULL) {
        printf("Error: Registro no encontrado.\n");
        exit(-1);

        return;
    }

    // Realizar la operación XOR
    int rs1_value = data_rs1 -> value;
    int result = rs1_value ^ imm_value;

    // Asignar el resultado al registro de destino
    data_rd->value = result;
    printf("El valor resultante es: %s(%d)\n", data_rd->mnemonic,data_rd->value);


}



void jalr(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, char *rs1, char *rd, int imm_value){
    (void)lineas;
    (void)numero_linea;

    //R[rd] = PC + 4 ; PC = R[rs1] + imm
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd = find_register(table, rd);

    if (data_rs1 && data_rd) {
        // Realizar la operación jalr

        int return_pc = PC + 4;
        int target_pc = data_rs1->value + imm_value;
        bool is_return = (strcmp(data_rs1->mnemonic, "ra") == 0 && strcmp(data_rd->mnemonic, "zero") == 0);
        bool is_call = (strcmp(data_rd->mnemonic, "ra") == 0);
        if (is_return) {
            statsPopCallFrame(target_pc);
        } else if (is_call) {
            statsPushCallFrame(PC, target_pc, return_pc);
        }
        PC = target_pc;

        // jalr: rd recibe el PC anterior + 4 (si rd != zero).
        if (strcmp(data_rd->mnemonic, "zero") == 0) {
            data_rd->value = 0;
        } else {
            data_rd->value = return_pc;
        }

        printf("La operación jalr tiene R[%s] = %d; PC = R[rs1(%s)](%d) + imm(%d) = %d\n",
               data_rd->mnemonic, data_rd->value, data_rs1->mnemonic, data_rs1->value, imm_value, target_pc);

    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rd) printf("Registro no encontrado: %s\n", rd);
    }

}

void slli(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,  char *rs1, char *rd, int imm_value){
    (void)lineas;
    (void)numero_linea;


    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd = find_register(table, rd);

    if(strcmp(data_rs1->mnemonic, "zero") == 0){
        data_rs1->value = 0;

    }

    printf("La instruccion es slli %s,%s(%d),%d\n", data_rd->mnemonic,data_rs1->mnemonic,data_rs1->value,imm_value);

    // Verificar que los registros fueron encontrados
    if (data_rs1 == NULL || data_rd == NULL) {
        printf("Error: Registro no encontrado.\n");
        exit(-1);

        return;
    }

    // Realizar la operación slli
    int rs1_value = data_rs1 -> value;
    int result = rs1_value << imm_value;

    // Asignar el resultado al registro de destino
    data_rd->value = result;
    printf("El valor resultante es: %s(%d)\n", data_rd->mnemonic,data_rd->value);





}

void preciseDelay(float milliseconds) {
    Uint32 start = SDL_GetTicks();
    Uint32 end = start + (Uint32)milliseconds;
    while (SDL_GetTicks() < end);
}
void validator(char lineas[MAX_LINES][MAX_LINE_LENGTH], int num_lineas, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, DiccionarioData *dataTable,
 Coordenada *coordTable, bool *quit) {
    char opcode[8]; // Array de 8 caracteres, 7 para el opcode y 1 para el carácter nulo
    char func3[4];  // Array para func3
    char funct7[8]; // Array para funct7, 7 caracteres + nulo
    char opcode_func3[OPCODE_FUNC3_LENGTH];  // Array para almacenar la concatenación de opcode y func3
    Estructura_register *data_zero = find_register(registerTable, "00000");

    edu_pipeline_emitted_events = 0;
    edu_pipeline_truncated_notice = false;

    long executed_instructions = 0;
    uint64_t difftest_step = 0;
    int initial_index = (PC - text_base_addr) / 4;
    if (initial_index < 0) {
        initial_index = 0;
    }
    if (initial_index >= num_lineas) {
        initial_index = 0;
    }

    for (int i = initial_index; i < 100000000; i++) {
        if (emulator_halt_requested) {
            *quit = true;
            break;
        }
        if (executed_instructions >= max_instructions) {
            break;
        }

        if (i < 0 || i >= num_lineas) {
            break;
        }

        if (!difftestCheckBoundaryStep(difftest_step, PC, registerTable)) {
            *quit = true;
            break;
        }

        if (debugCheckBreakpoint(PC, registerTable) && emulator_halt_requested) {
            *quit = true;
            break;
        }

        int executed_line = i;
        int pc_before = PC;
        const char *executed_mnemonic = "unknown";
        const char *executed_type = "OTHER";
        int regs_before[32] = {0};
        if (debug_diff_enabled) {
            captureRegisters(registerTable, regs_before);
        }

        statsRecordInstruction(i);
        statsRecordDecodedInstruction(lineas[i]);

        printf("\n\n#########################################################################################\n");

        printf("PC actual de validator es: %d\n", PC);
        data_zero->value = 0;

        const Uint8 *keystate = SDL_GetKeyboardState(NULL);


        handleSDLEvents(quit, dataTable, instructionTable, registerTable, coordTable);

        if(*quit == true || emulator_halt_requested) break;
        int key_ascii = 0;
        int key_status = 0;
        if(keystate[SDL_SCANCODE_1]){
            key_ascii = 49;
            key_status = 1;
        }

        else if(keystate[SDL_SCANCODE_2]){
            key_ascii = 50;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_W]){
            key_ascii = 119;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_S]){
            key_ascii = 115;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_O]){
            key_ascii = 111;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_L]){
            key_ascii = 108;
            key_status = 1;

        }


        else if(keystate[SDL_SCANCODE_A]){
            key_ascii = 97;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_D]){
            key_ascii = 100;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_T]){
            key_ascii = 116;
            key_status = 1;

        }

        else if(keystate[SDL_SCANCODE_Y]){
            key_ascii = 121;
            key_status = 1;

        }

        pressed_key = key_ascii;
        KEY_STATUS_ADDRESS = key_status;
        mmioKeyboardSetState(mmio_bus, MMIO_KEYBOARD_BASE, key_ascii, key_status);


        printf("Numero de linea:%d\n",i+3);
        //printf("Procesando línea %d: %s", i+1, lineas[i]);
        // Copia los primeros 7 caracteres de la línea en la variable funct7
        strncpy(funct7, lineas[i], 7);
        funct7[7] = '\0';

        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(opcode, lineas[i] + 25, 7);
        opcode[7] = '\0';

        // Copia los bits 12, 13 y 14 para func3
        strncpy(func3, lineas[i] + 17, 3);
        func3[3] = '\0';

        // Concatenar opcode y func3 sin recorridos extra.
        memcpy(opcode_func3, opcode, 7);
        memcpy(opcode_func3 + 7, func3, 3);
        opcode_func3[10] = '\0';

        // Muestra el opcode extraído para verificar
        //printf("Opcode extraído: %s, func3: %s, funct7: %s\n", opcode, func3, funct7);

        // Comienza la validación del opcode
        if (strcmp(opcode, "0010111") == 0) {
            executed_mnemonic = "auipc";
            executed_type = "U";
            auipc(lineas,i,registerTable);
            PC = PC + 4;

            i = (PC-text_base_addr)/4-1;

        } else if (strcmp(opcode, "0110111") == 0) {
            executed_mnemonic = "lui";
            executed_type = "U";
            lui(lineas,i,registerTable);
            PC = PC + 4;

            i = (PC-text_base_addr)/4-1;

        } else if (strcmp(opcode, "1101111") == 0) {
            executed_mnemonic = "jal";
            executed_type = "J";
            printf("La operación es: jal\n");
            jal(lineas, i, registerTable); // Aquí 0 es el número de línea
            i = (PC-text_base_addr)/4-1;

        } else if (strcmp(opcode, "1110011") == 0) {
            executed_type = "SYSTEM";
            if (isEcallInstruction(lineas[i])) {
                executed_mnemonic = "ecall";
                ecall(registerTable);
            } else {
                executed_mnemonic = "system-nop";
            }
            PC = PC + 4;
            i = (PC-text_base_addr)/4-1;

        } else if (strcmp(opcode, "0110011") == 0 && strcmp(func3, "100") != 0 &&  strcmp(func3, "001") != 0) {
            // Distinguir entre 'add' y 'sub' basado en funct7
            if (strcmp(funct7, "0000000") == 0) {
                executed_mnemonic = "add";
                executed_type = "R";
                add(lineas, i, registerTable, coordTable); // Aquí 0 es el número de línea
                PC = PC + 4;

                i = (PC-text_base_addr)/4-1;


            } else if (strcmp(funct7, "0100000") == 0) {
                executed_mnemonic = "sub";
                executed_type = "R";
                sub(lineas, i, registerTable); // Aquí 0 es el número de línea
                PC = PC + 4;

                i = (PC-text_base_addr)/4-1;


            } else {
                printf("Operación no reconocida para opcode 0110011 con funct7: %s\n\n", funct7);
            }
        } else {
            //printf("Opcode desconocido. Buscando en tabla...\n");
            // Buscar en la tabla hash con la cadena obtenida
            InstructionData *data_instruction = findInstruction(instructionTable, opcode_func3);
            if (data_instruction) {
                printf("Instrucción encontrada: Mnemónico: %s, Tipo: %s\n\n", data_instruction->instrMnemonic, data_instruction->instrType);

                char *instruccion = data_instruction->instrMnemonic;
                char *tipo_instruccion = data_instruction->instrType;
                executed_mnemonic = instruccion;
                executed_type = tipo_instruccion;

             if (strcmp(instruccion, "ecall") == 0) {
                    ecall(registerTable);
                    PC = PC+4;
                    i = (PC-text_base_addr)/4-1;




                }
                if (strcmp(tipo_instruccion, "R") == 0) {
                    instruction_r(lineas, i, registerTable, instruccion);
                    i = (PC-text_base_addr)/4-1;



                }

                else if (strcmp(tipo_instruccion, "I") == 0) {
                    instruction_i(lineas, i, registerTable, instruccion, dataTable);
                    i = (PC-text_base_addr)/4-1;


                }

                else if (strcmp(tipo_instruccion, "S") == 0) {
                    instruction_s(lineas, i, registerTable, instruccion, dataTable);
                    i = (PC-text_base_addr)/4-1;



                }

                else if (strcmp(tipo_instruccion, "SB") == 0) {
                    instruction_sb(lineas, i, registerTable, instruccion);
                    i = (PC-text_base_addr)/4-1;


                }


            } else {
                printf("No se encontró una instrucción para el opcode_func3: %s\n\n", opcode_func3);
                exit(-1);
            }
        }

        debugEmitRegisterDiff(regs_before, registerTable, pc_before, PC);
        emitEducationalTrace(lineas[executed_line], opcode, executed_mnemonic, executed_type, pc_before, PC);
        if (emulator_halt_requested) {
            *quit = true;
            break;
        }
        maybeRenderFramebuffer(renderer, false);
        statsMaybeReport(false);
        executed_instructions++;
        difftest_step++;
    }

    maybeRenderFramebuffer(renderer, true);
    statsMaybeReport(true);
    debugDumpRegisterFile("final", registerTable);
}
