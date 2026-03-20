#include "core.h"

typedef struct {
    const char *snapshot_load_path;
    const char *snapshot_save_path;
    DifftestBackend difftest_backend;
    const char *difftest_reference_path;
    const char *difftest_local_trace_path;
    const char *elf_path;
    bool difftest_compare_registers;
} RuntimeCliConfig;

static RuntimeCliConfig runtime_cli_config = {
    .snapshot_load_path = NULL,
    .snapshot_save_path = NULL,
    .difftest_backend = DIFFTEST_BACKEND_NONE,
    .difftest_reference_path = NULL,
    .difftest_local_trace_path = NULL,
    .elf_path = NULL,
    .difftest_compare_registers = true,
};

static void destroyDetachedDevice(MMIODevice *device) {
    if (device == NULL) {
        return;
    }
    if (device->destroy != NULL) {
        device->destroy(device);
        return;
    }
    free(device);
}

static bool initializeMmioRuntime(void) {
    mmio_bus = mmioCreateBus();
    if (mmio_bus == NULL) {
        fprintf(stderr, "No se pudo crear el bus MMIO.\n");
        return false;
    }

    MMIODevice *keyboard = mmioCreateKeyboardDevice(MMIO_KEYBOARD_BASE);
    if (keyboard == NULL) {
        fprintf(stderr, "No se pudo crear el dispositivo MMIO de teclado.\n");
        return false;
    }
    if (!mmioRegisterDevice(mmio_bus, keyboard)) {
        fprintf(stderr, "No se pudo registrar el dispositivo MMIO de teclado.\n");
        destroyDetachedDevice(keyboard);
        return false;
    }

    MMIODevice *framebuffer = mmioCreateFramebufferDevice(MMIO_FRAMEBUFFER_BASE, colores_guardados, FRAMEBUFFER_SIZE);
    if (framebuffer == NULL) {
        fprintf(stderr, "No se pudo crear el dispositivo MMIO de framebuffer.\n");
        return false;
    }
    if (!mmioRegisterDevice(mmio_bus, framebuffer)) {
        fprintf(stderr, "No se pudo registrar el dispositivo MMIO de framebuffer.\n");
        destroyDetachedDevice(framebuffer);
        return false;
    }

    return true;
}

static void initializeStackPointerRegister(Diccionario_registros *register_table) {
    if (register_table == NULL) {
        return;
    }

    Estructura_register *sp_reg = find_register(register_table, "00010");
    if (sp_reg == NULL || sp_reg->mnemonic == NULL || strcmp(sp_reg->mnemonic, "sp") != 0) {
        return;
    }

    int64_t sp_value = (int64_t)STACK_ADDRESS_TOP - ((int64_t)sp_counter * 4LL);
    if (sp_value < INT32_MIN) {
        sp_value = INT32_MIN;
    } else if (sp_value > INT32_MAX) {
        sp_value = INT32_MAX;
    }
    sp_reg->value = (int32_t)sp_value;
}

static bool appendDebugAddresses(const char *list_text,
                                 int output[DEBUG_ADDRESS_CAPACITY],
                                 int *count,
                                 const char *flag_name) {
    if (list_text == NULL || output == NULL || count == NULL || flag_name == NULL) {
        return false;
    }

    char buffer[1024];
    strncpy(buffer, list_text, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    char *token = strtok(buffer, ",");
    while (token != NULL) {
        while (*token == ' ' || *token == '\t') {
            token++;
        }
        if (*token == '\0') {
            token = strtok(NULL, ",");
            continue;
        }

        int parsed_address = 0;
        char *endptr = NULL;
        if (token[0] == '-') {
            long long parsed = strtoll(token, &endptr, 0);
            if (endptr == token || *endptr != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
                fprintf(stderr, "Direccion fuera de rango para %s: %s\n", flag_name, token);
                return false;
            }
            parsed_address = (int)parsed;
        } else {
            unsigned long long parsed = strtoull(token, &endptr, 0);
            if (endptr == token || *endptr != '\0' || parsed > UINT32_MAX) {
                fprintf(stderr, "Direccion fuera de rango para %s: %s\n", flag_name, token);
                return false;
            }
            parsed_address = (int)(int32_t)((uint32_t)parsed);
        }

        if (*count >= DEBUG_ADDRESS_CAPACITY) {
            fprintf(stderr,
                    "Se excedio la capacidad de %s (%d direcciones maximo).\n",
                    flag_name,
                    DEBUG_ADDRESS_CAPACITY);
            return false;
        }

        output[*count] = parsed_address;
        (*count)++;
        token = strtok(NULL, ",");
    }

    return true;
}

static void printUsage(const char *program_name) {
    fprintf(stderr,
        "Uso: %s [--game pong|bomberman] [--text archivo] [--data archivo] [--elf archivo] [--fps n] [--max-instructions n] [--trace] [--stats] [--edu-pipeline] [--render-delay-ms n] [--slow] [--save-snapshot archivo] [--load-snapshot archivo] [--difftest backend] [--difftest-ref archivo]\n"
        "  --game pong               Usa assets/games/pong/text.bin y assets/games/pong/data.bin\n"
        "  --game bomberman          Usa assets/games/bomberman/text.bin y assets/games/bomberman/data.bin\n"
        "  --text archivo            Sobrescribe el archivo .text a cargar\n"
        "  --data archivo            Sobrescribe el archivo .data a cargar\n"
        "  --elf archivo             Carga un ejecutable ELF RISC-V (sobrescribe --text/--data)\n"
        "  --fps n                   Limita el render a n FPS (0 = sin limite, por defecto 60)\n"
        "  --max-instructions n      Limita el total de instrucciones ejecutadas\n"
        "  --riscv-tests             Activa salida por ecall(a7=93, a0=exit_code)\n"
        "  --breakpoint lista        Breakpoints por direccion (ej: 0x80000000,4194304)\n"
        "  --watch lista             Watchpoints de memoria (ej: 0x10010000,268500992)\n"
        "  --debug-diff              Emite diff de registros por instruccion ejecutada\n"
        "  --dump-registers          Emite dump completo de registros en hit/final\n"
        "  --continue-on-breakpoint  No detiene ejecucion al tocar breakpoint\n"
        "  --continue-on-watchpoint  No detiene ejecucion al tocar watchpoint\n"
        "  --trace                   Habilita logs detallados de ejecucion (mas lento)\n"
        "  --stats                   Muestra metricas en tiempo real (IPS/FPS/branches/render/hotspots)\n"
        "  --edu-pipeline            Emite traza educativa por instruccion (IF/ID/EX/MEM/WB, hazards)\n"
        "  --render-delay-ms n       Retrasa cada pintado n milisegundos\n"
        "  --slow                    Atajo para --render-delay-ms 30\n"
        "  --save-snapshot archivo   Guarda estado completo (CPU/memoria/IO) al terminar\n"
        "  --load-snapshot archivo   Carga estado completo (CPU/memoria/IO) al iniciar\n"
        "  --difftest backend        Activa differential testing: canonical|spike|qemu\n"
        "  --difftest-ref archivo    Traza de referencia para differential testing\n"
        "  --difftest-local-trace archivo Vuelca traza local normalizada para inspeccion\n"
        "  --difftest-pc-only        Compara solo PC (ignora registros de referencia)\n"
        "  --help                    Muestra esta ayuda\n",
        program_name);
}

static bool parseArguments(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printUsage(argv[0]);
            return false;
        }

        if (strcmp(argv[i], "--game") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --game\n");
                return false;
            }

            ++i;
            if (strcmp(argv[i], "pong") == 0) {
                bbman = 0;
                selected_text_file = "assets/games/pong/text.bin";
                selected_data_file = "assets/games/pong/data.bin";
                continue;
            }

            if (strcmp(argv[i], "bomberman") == 0 || strcmp(argv[i], "bbman") == 0) {
                bbman = 1;
                selected_text_file = "assets/games/bomberman/text.bin";
                selected_data_file = "assets/games/bomberman/data.bin";
                continue;
            }

            fprintf(stderr, "Juego no soportado: %s\n", argv[i]);
            return false;
        }

        if (strcmp(argv[i], "--text") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --text\n");
                return false;
            }

            selected_text_file = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--data") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --data\n");
                return false;
            }

            selected_data_file = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--elf") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --elf\n");
                return false;
            }

            runtime_cli_config.elf_path = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--trace") == 0) {
            trace_enabled = true;
            continue;
        }

        if (strcmp(argv[i], "--stats") == 0) {
            stats_enabled = true;
            continue;
        }

        if (strcmp(argv[i], "--edu-pipeline") == 0) {
            edu_pipeline_enabled = true;
            continue;
        }

        if (strcmp(argv[i], "--fps") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --fps\n");
                return false;
            }

            char *endptr = NULL;
            long parsed = strtol(argv[++i], &endptr, 10);
            if (endptr == argv[i] || *endptr != '\0' || parsed < 0 || parsed > 1000) {
                fprintf(stderr, "Valor invalido para --fps: %s (usa 0..1000)\n", argv[i]);
                return false;
            }

            if (parsed == 0) {
                render_interval_ms = 0;
            } else {
                render_interval_ms = (Uint32)(1000 / parsed);
            }
            continue;
        }

        if (strcmp(argv[i], "--max-instructions") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --max-instructions\n");
                return false;
            }

            char *endptr = NULL;
            long parsed = strtol(argv[++i], &endptr, 10);
            if (endptr == argv[i] || *endptr != '\0' || parsed <= 0 || parsed > 1000000000L) {
                fprintf(stderr, "Valor invalido para --max-instructions: %s (usa 1..1000000000)\n", argv[i]);
                return false;
            }

            max_instructions = parsed;
            continue;
        }

        if (strcmp(argv[i], "--riscv-tests") == 0) {
            riscv_test_mode = true;
            continue;
        }

        if (strcmp(argv[i], "--breakpoint") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --breakpoint\n");
                return false;
            }
            if (!appendDebugAddresses(argv[++i], debug_breakpoints, &debug_breakpoint_count, "--breakpoint")) {
                return false;
            }
            continue;
        }

        if (strcmp(argv[i], "--watch") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --watch\n");
                return false;
            }
            if (!appendDebugAddresses(argv[++i], debug_watchpoints, &debug_watchpoint_count, "--watch")) {
                return false;
            }
            continue;
        }

        if (strcmp(argv[i], "--debug-diff") == 0) {
            debug_diff_enabled = true;
            continue;
        }

        if (strcmp(argv[i], "--dump-registers") == 0) {
            debug_dump_registers = true;
            continue;
        }

        if (strcmp(argv[i], "--continue-on-breakpoint") == 0) {
            debug_halt_on_breakpoint = false;
            continue;
        }

        if (strcmp(argv[i], "--continue-on-watchpoint") == 0) {
            debug_halt_on_watchpoint = false;
            continue;
        }

        if (strcmp(argv[i], "--render-delay-ms") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --render-delay-ms\n");
                return false;
            }

            char *endptr = NULL;
            long parsed = strtol(argv[++i], &endptr, 10);
            if (endptr == argv[i] || *endptr != '\0' || parsed < 0 || parsed > 1000) {
                fprintf(stderr, "Valor invalido para --render-delay-ms: %s (usa 0..1000)\n", argv[i]);
                return false;
            }

            render_delay_ms = (int)parsed;
            continue;
        }

        if (strcmp(argv[i], "--slow") == 0) {
            render_delay_ms = 30;
            continue;
        }

        if (strcmp(argv[i], "--save-snapshot") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --save-snapshot\n");
                return false;
            }
            runtime_cli_config.snapshot_save_path = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--load-snapshot") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --load-snapshot\n");
                return false;
            }
            runtime_cli_config.snapshot_load_path = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--difftest") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --difftest\n");
                return false;
            }

            DifftestBackend backend = DIFFTEST_BACKEND_NONE;
            if (!parseDifftestBackend(argv[++i], &backend)) {
                fprintf(stderr, "Backend de difftest no soportado: %s (usa canonical|spike|qemu)\n", argv[i]);
                return false;
            }
            runtime_cli_config.difftest_backend = backend;
            continue;
        }

        if (strcmp(argv[i], "--difftest-ref") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --difftest-ref\n");
                return false;
            }
            runtime_cli_config.difftest_reference_path = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--difftest-local-trace") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta el valor para --difftest-local-trace\n");
                return false;
            }
            runtime_cli_config.difftest_local_trace_path = argv[++i];
            continue;
        }

        if (strcmp(argv[i], "--difftest-pc-only") == 0) {
            runtime_cli_config.difftest_compare_registers = false;
            continue;
        }

        fprintf(stderr, "Argumento no reconocido: %s\n", argv[i]);
        return false;
    }

    return true;
}

static bool validateSelectedFiles(void) {
    if (runtime_cli_config.elf_path != NULL) {
        if (access(runtime_cli_config.elf_path, R_OK) != 0) {
            fprintf(stderr, "No se puede leer el ELF seleccionado: %s\n", runtime_cli_config.elf_path);
            return false;
        }
    } else {
        if (access(selected_text_file, R_OK) != 0) {
            fprintf(stderr, "No se puede leer el archivo .text seleccionado: %s\n", selected_text_file);
            return false;
        }

        if (access(selected_data_file, R_OK) != 0) {
            fprintf(stderr, "No se puede leer el archivo .data seleccionado: %s\n", selected_data_file);
            return false;
        }
    }

    if (runtime_cli_config.snapshot_load_path != NULL && access(runtime_cli_config.snapshot_load_path, R_OK) != 0) {
        fprintf(stderr, "No se puede leer el snapshot de entrada: %s\n", runtime_cli_config.snapshot_load_path);
        return false;
    }

    if (runtime_cli_config.difftest_backend != DIFFTEST_BACKEND_NONE) {
        if (runtime_cli_config.difftest_reference_path == NULL) {
            fprintf(stderr, "Debes indicar --difftest-ref cuando usas --difftest.\n");
            return false;
        }
        if (access(runtime_cli_config.difftest_reference_path, R_OK) != 0) {
            fprintf(stderr, "No se puede leer la referencia de difftest: %s\n", runtime_cli_config.difftest_reference_path);
            return false;
        }
    } else {
        if (runtime_cli_config.difftest_reference_path != NULL || runtime_cli_config.difftest_local_trace_path != NULL) {
            fprintf(stderr, "--difftest-ref/--difftest-local-trace requieren --difftest.\n");
            return false;
        }
    }

    return true;
}

int main(int argc, char **argv) {
    int exit_code = 1;
    bool difftest_initialized = false;

    DiccionarioData *diccionario_data = NULL;
    Coordenada *diccionario_coordenadas = NULL;
    Diccionario_registros *bank_register = NULL;
    InstructionDiccionario *banco_instrucciones = NULL;

    if (!parseArguments(argc, argv)) {
        return 1;
    }

    if (!validateSelectedFiles()) {
        return 1;
    }

    if (initSDL(&window, &renderer) != 0) {
        return 1;
    }

    if (!initializeMmioRuntime()) {
        goto cleanup;
    }

    char lineas[MAX_LINES][MAX_LINE_LENGTH];
    int num_lineas = 0;
    diccionario_data = createHashTable_data(4096);
    if (diccionario_data == NULL) {
        fprintf(stderr, "No se pudo crear la tabla de datos.\n");
        goto cleanup;
    }

    resetProgramMetadata();
    if (runtime_cli_config.elf_path != NULL) {
        char elf_error[256] = {0};
        if (!loadElfProgram(runtime_cli_config.elf_path,
                            lineas,
                            &num_lineas,
                            diccionario_data,
                            elf_error,
                            sizeof(elf_error))) {
            fprintf(stderr, "No se pudo cargar ELF: %s\n", elf_error[0] != '\0' ? elf_error : "error desconocido");
            goto cleanup;
        }
        emitLoadedSymbols();
    } else {
        num_lineas = leerArchivo(lineas);
        if (num_lineas == -1) {
            goto cleanup;
        }

        char data[MAX_DATA][MAX_DATA_LENGTH];
        int num_data = leerData(data);
        if (num_data == -1) {
            goto cleanup;
        }

        int data_limit = (num_data < 1020) ? num_data : 1020;
        for (int i = 0; i < data_limit; i++) {
            if (create_data == 0 && i < 1020) {
                int valor = (int)strtol(data[i], NULL, 2);
                int line = 1;
                insert_data(diccionario_data, data_init_dir + (4 * i), valor, line + i);
            } else {
                create_data = 1;
            }
        }

        int data_limit_addr_runtime = data_init_dir + (4 * data_limit);
        setProgramLayout(text_init,
                         text_init + (num_lineas * 4),
                         data_init_dir,
                         data_limit_addr_runtime,
                         text_init);
    }

    statsInit(stats_enabled, num_lineas, window);

    diccionario_coordenadas = crearDiccionarioCoordenadas(size_coord);
    if (diccionario_coordenadas == NULL) {
        fprintf(stderr, "No se pudo crear el diccionario de coordenadas.\n");
        goto cleanup;
    }

    bank_register = createHashTable_register(32);
    if (bank_register == NULL) {
        fprintf(stderr, "No se pudo crear la tabla de registros.\n");
        goto cleanup;
    }
    fillRegisterTable(bank_register);
    initializeStackPointerRegister(bank_register);

    banco_instrucciones = createInstructionTable(128);
    if (banco_instrucciones == NULL) {
        fprintf(stderr, "No se pudo crear la tabla de instrucciones.\n");
        goto cleanup;
    }
    fillInstructionTable(banco_instrucciones);

    if (runtime_cli_config.snapshot_load_path != NULL) {
        if (!loadEmulatorSnapshot(runtime_cli_config.snapshot_load_path, bank_register, diccionario_data)) {
            goto cleanup;
        }
    }

    if (runtime_cli_config.difftest_backend != DIFFTEST_BACKEND_NONE) {
        if (!difftestInitialize(runtime_cli_config.difftest_backend,
                                runtime_cli_config.difftest_reference_path,
                                runtime_cli_config.difftest_local_trace_path,
                                runtime_cli_config.difftest_compare_registers)) {
            goto cleanup;
        }
        difftest_initialized = true;
    }

    bool quit = false;
    validator(lineas, num_lineas, banco_instrucciones, bank_register, diccionario_data, diccionario_coordenadas, &quit);

    if (difftest_initialized) {
        difftestFinalize();
    }

    if (runtime_cli_config.snapshot_save_path != NULL) {
        if (!saveEmulatorSnapshot(runtime_cli_config.snapshot_save_path, bank_register, diccionario_data)) {
            goto cleanup;
        }
    }

    if (difftestHasDiverged()) {
        exit_code = 2;
    } else if (riscv_test_mode) {
        exit_code = (riscv_test_result == 0) ? 0 : 3;
    } else {
        exit_code = 0;
    }

cleanup:
    if (difftest_initialized) {
        difftestShutdown();
    }

    if (mmio_bus != NULL) {
        mmioDestroyBus(mmio_bus);
        mmio_bus = NULL;
    }

    if (banco_instrucciones != NULL) {
        freeInstructionTable(banco_instrucciones);
    }

    if (bank_register != NULL) {
        freeHashTable_register(bank_register);
    }

    if (diccionario_data != NULL) {
        freeHashTable_data(diccionario_data);
    }

    if (diccionario_coordenadas != NULL) {
        liberarDiccionarioCoordenadas(diccionario_coordenadas);
    }

    statsShutdown();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return exit_code;
}
