#include "core.h"

static void printUsage(const char *program_name) {
    fprintf(stderr,
        "Uso: %s [--game pong|bomberman] [--text archivo] [--data archivo] [--fps n] [--trace] [--stats] [--render-delay-ms n] [--slow]\n"
        "  --game pong         Usa assets/games/pong/text.bin y assets/games/pong/data.bin\n"
        "  --game bomberman    Usa assets/games/bomberman/text.bin y assets/games/bomberman/data.bin\n"
        "  --text archivo      Sobrescribe el archivo .text a cargar\n"
        "  --data archivo      Sobrescribe el archivo .data a cargar\n"
        "  --fps n             Limita el render a n FPS (0 = sin limite, por defecto 60)\n"
        "  --trace             Habilita logs detallados de ejecucion (mas lento)\n"
        "  --stats             Muestra metricas en tiempo real (IPS/FPS/branches/render/hotspots)\n"
        "  --render-delay-ms n Retrasa cada pintado n milisegundos\n"
        "  --slow              Atajo para --render-delay-ms 30\n"
        "  --help              Muestra esta ayuda\n",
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

        if (strcmp(argv[i], "--trace") == 0) {
            trace_enabled = true;
            continue;
        }

        if (strcmp(argv[i], "--stats") == 0) {
            stats_enabled = true;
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

        fprintf(stderr, "Argumento no reconocido: %s\n", argv[i]);
        return false;
    }

    return true;
}

static bool validateSelectedFiles(void) {
    if (access(selected_text_file, R_OK) != 0) {
        fprintf(stderr, "No se puede leer el archivo .text seleccionado: %s\n", selected_text_file);
        return false;
    }

    if (access(selected_data_file, R_OK) != 0) {
        fprintf(stderr, "No se puede leer el archivo .data seleccionado: %s\n", selected_data_file);
        return false;
    }

    return true;
}

int main(int argc, char **argv) {
    if (!parseArguments(argc, argv)) {
        return 1;
    }

    if (!validateSelectedFiles()) {
        return 1;
    }

     if (initSDL(&window, &renderer) != 0) {
        return 1;
    }

    char lineas[MAX_LINES][MAX_LINE_LENGTH];
    int num_lineas = 0;
    num_lineas = leerArchivo(lineas);
    if (num_lineas == -1) {
        return 1;
    }

    char data[MAX_DATA][MAX_DATA_LENGTH];
    int num_data = leerData(data);

    if (num_data == -1) {
        return 1;  // Error al leer el archivo
    }

    statsInit(stats_enabled, num_lineas, window);


    // Crear un diccionario
    DiccionarioData *diccionario_data = createHashTable_data(4096);

    int data_limit = (num_data < 1020) ? num_data : 1020;
    for (int i = 0; i < data_limit; i++) {
    // Verificar la condición para crear datos
    if (create_data == 0 && i<1020) {
        // Convertir cada línea leída a un valor entero
        int valor = (int) strtol(data[i], NULL, 2);
        int line = 1;

        // Insertar valores en el diccionario
        insert_data(diccionario_data, data_init_dir + (4*i), valor, line + i);  // Pasar el número de línea (i + 1)
    } else {
        create_data = 1;
    }
}

    Coordenada *diccionario_coordenadas = crearDiccionarioCoordenadas(size_coord);


    Diccionario_registros *bank_register = createHashTable_register(32);  // Crear la tabla hash con tamaño adecuado
    fillRegisterTable(bank_register);  // Llenar la tabla hash con los datos necesarios


    InstructionDiccionario *banco_instrucciones = createInstructionTable(128);  // Un tamaño mayor para manejar todas las instrucciones
    fillInstructionTable(banco_instrucciones);


    bool quit = false;

    validator(lineas, num_lineas, banco_instrucciones, bank_register, diccionario_data, diccionario_coordenadas, &quit);
    


    // Liberar los recursos
    
    freeInstructionTable(banco_instrucciones);

    freeHashTable_register(bank_register);  

    freeHashTable_data(diccionario_data);

    liberarDiccionarioCoordenadas(diccionario_coordenadas);
    statsShutdown();



    //limpio los sdl
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();


    return 0;
}
