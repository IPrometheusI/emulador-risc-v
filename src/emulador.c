#include <stdio.h>
#include <stdlib.h>
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#elif __has_include(<SDL.h>)
#include <SDL.h>
#else
#error "SDL2 headers not found"
#endif
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>
#include <stdarg.h>
#include <stdint.h>

//gcc -g -o a.out emulador.c -lSDL2 -lm
//valgrind ./a.out
//gdb a.out


void updateGraphics(SDL_Renderer *renderer, int x, int y, int color);
static void maybeRenderFramebuffer(SDL_Renderer *renderer, bool force);
int bbman = 0;
static const char *selected_text_file = "assets/games/pong/text.bin";
static const char *selected_data_file = "assets/games/pong/data.bin";
static int render_delay_ms = 0;
static bool trace_enabled = false;
static bool stats_enabled = false;
static Uint32 render_interval_ms = 16;
static Uint32 last_render_ticks = 0;
static bool framebuffer_dirty = true;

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
} RuntimeStats;

static RuntimeStats runtime_stats = {0};

static void statsInit(bool enabled, int num_lines, SDL_Window *window) {
    memset(&runtime_stats, 0, sizeof(runtime_stats));
    runtime_stats.enabled = enabled;
    if (!enabled) {
        return;
    }

    runtime_stats.window = window;
    runtime_stats.num_lines = num_lines;
    runtime_stats.perf_frequency = (double)SDL_GetPerformanceFrequency();
    runtime_stats.start_counter = SDL_GetPerformanceCounter();
    runtime_stats.last_report_counter = runtime_stats.start_counter;
    runtime_stats.pc_hits = (Uint64 *)calloc((size_t)num_lines, sizeof(Uint64));
    if (runtime_stats.pc_hits == NULL) {
        fprintf(stderr, "No se pudieron reservar contadores para hotspots en --stats.\n");
    }
}

static void statsShutdown(void) {
    free(runtime_stats.pc_hits);
    runtime_stats.pc_hits = NULL;
}

static void statsRecordInstruction(int line_index) {
    if (!runtime_stats.enabled) {
        return;
    }

    runtime_stats.total_instructions++;
    runtime_stats.interval_instructions++;
    if (runtime_stats.pc_hits != NULL && line_index >= 0 && line_index < runtime_stats.num_lines) {
        runtime_stats.pc_hits[line_index]++;
    }
}

static void statsRecordBranch(bool taken) {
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

static void statsRecordRender(double render_ms) {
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

        int pc_value = 4194304 + (top_indices[slot] * 4);
        int written = snprintf(
            buffer + used,
            (used < buffer_size) ? (buffer_size - used) : 0,
            "%s0x%08X=%llu",
            (used == 0) ? "" : " | ",
            pc_value,
            (unsigned long long)top_hits[slot]);

        if (written <= 0) {
            break;
        }

        used += (size_t)written;
        if (used >= buffer_size) {
            break;
        }
    }
}

static void statsMaybeReport(bool force) {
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

    fprintf(stdout,
            "[stats] IPS: %.0f | FPS: %.1f | Branches tomados: %.2f%% (%llu/%llu) | "
            "Latencia render avg/max: %.3f/%.3f ms | Hotspots: %s\n",
            ips,
            fps,
            branch_taken_pct,
            (unsigned long long)runtime_stats.total_branches_taken,
            (unsigned long long)runtime_stats.total_branches,
            avg_render_ms,
            runtime_stats.max_render_ms,
            hotspots);
    fflush(stdout);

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
    runtime_stats.last_report_counter = now;
}

static int tracePrintf(const char *fmt, ...) {
    if (!trace_enabled) {
        return 0;
    }

    va_list args;
    va_start(args, fmt);
    int written = vfprintf(stdout, fmt, args);
    va_end(args);
    return written;
}

#define printf(...) tracePrintf(__VA_ARGS__)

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


//codigo sdl 
// Definir el número de celdas en la cuadrícula
#define GRID_WIDTH 64
#define GRID_HEIGHT 32
#define CELL_SIZE 20  // Tamaño de cada celda
#define WIDTH_MATRIX 64
#define HEIGHT_MATRIX 32
#define FRAMEBUFFER_SIZE (GRID_WIDTH * GRID_HEIGHT)
//fin sdl


#define SCREEN_WIDTH 64 //window height
#define SCREEN_HEIGHT 32    //window width

#define MAX_LINE_LENGTH 100
#define MAX_LINES 10000
#define text_init 4194304

#define MAX_DATA_LENGTH 100
#define MAX_DATA 10000
#define data_init_dir 268500992

#define OPCODE_FUNC3_LENGTH 11  // 7 bits de opcode + 3 bits de func3 + 1 para el carácter nulo

//Ecall de sonido
const int AMPLITUDE = 28000;
const int FREQUENCY = 44100;


#define STACK_SIZE 100

// Array global que simula el stack
//int sp_list[STACK_SIZE];
// Stack pointer, inicializado para apuntar al inicio del stack (el fondo)
int sp_counter = 100;


int PC = 4194304;
int linea = 0;

int create_data = 0;

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
bool quit = false;

int numero_linea;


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
int Key_Input_Address = 4294901764; //Direccion donde se guarda el ASCII de la tecla presionada
int KEY_STATUS_ADDRESS = 0; //Direccion del status donde se guarda el ASCII de la tecla presionada




//Para manejo de sp
#define SP_LIST_CAPACITY 65536
// Array global que simula el stack
int sp_list[SP_LIST_CAPACITY] = {0};
int sp_pointer = 0;
int last_ra;
int neg_counter;

static bool isValidSpIndex(int index, const char *context) {
    if (index >= 0 && index < SP_LIST_CAPACITY) {
        return true;
    }

    fprintf(stderr,
            "Stack emulado fuera de rango en %s: index=%d, sp_counter=%d, capacidad=%d\n",
            context, index, sp_counter, SP_LIST_CAPACITY);
    return false;
}

int colores_guardados[5000]={0};

//······························Creacion del banco de coordenadas······································
// Definición de la estructura para mantener las coordenadas x, y.
typedef struct {
    int x;
    int y;
} Coordenada;

// Función para crear y llenar el diccionario de coordenadas.
Coordenada* crearDiccionarioCoordenadas(int size) {
    Coordenada *diccionario = malloc(size * sizeof(Coordenada));
    if (!diccionario) {
        fprintf(stderr, "Error de asignación de memoria\n");
        return NULL;
    }

    for (int i = 0; i < size; i++) {
        diccionario[i].x = i % 64;    // x es el resto de dividir i entre 64
        diccionario[i].y = i / 64;    // y es el cociente de dividir i entre 64
    }

    return diccionario;
}

// Función para liberar el diccionario
void liberarDiccionarioCoordenadas(Coordenada *diccionario) {
    free(diccionario);
}


//······························Creacion del banco de registros······································



// Estructura para mantener el mnemónico y el entero.
typedef struct {
    char *mnemonic;
    int value;
} Estructura_register;

// Estructura para el par clave-valor
typedef struct {
    char *identificador_binario; // Usamos una cadena como clave binaria
    Estructura_register Estructura_register;
} KeyValuePair;

// Para registros
typedef struct NodeRegister {
    KeyValuePair pair;
    struct NodeRegister *next;
} NodeRegister;

// Estructura de la tabla hash
typedef struct {
    NodeRegister **buckets;
    int size;
    Estructura_register *direct[32];
} Diccionario_registros;

static int binary5ToIndex(const char *bits) {
    if (bits == NULL) {
        return -1;
    }

    int value = 0;
    for (int i = 0; i < 5; ++i) {
        char c = bits[i];
        if (c != '0' && c != '1') {
            return -1;
        }
        value = (value << 1) | (c - '0');
    }

    if (bits[5] != '\0') {
        return -1;
    }

    return value;
}

// Función de hash simple basada en la suma de caracteres de la cadena clave
// Función de hash para registros
unsigned int hashRegister(char *identificador_binario, int tableSize) {
    unsigned long hash = 5381;
    int c;
    while ((c = *identificador_binario++))
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash % tableSize;
}
// Crear una tabla hash
Diccionario_registros *createHashTable_register(int size) {
    Diccionario_registros *table = (Diccionario_registros *)malloc(sizeof(Diccionario_registros));
    table->size = size;
    table->buckets = (NodeRegister **)malloc(sizeof(NodeRegister *) * size);
    for (int i = 0; i < size; i++) {
        table->buckets[i] = NULL;
    }
    for (int i = 0; i < 32; i++) {
        table->direct[i] = NULL;
    }
    return table;
}
// Insertar un nuevo nodo en la tabla hash
void insert_register(Diccionario_registros *table, char *identificador_binario, char *mnemonic, int value) {
    unsigned int index = hashRegister(identificador_binario, table->size);
    NodeRegister *newNode = (NodeRegister *)malloc(sizeof(NodeRegister));
    if (!newNode) {
        fprintf(stderr, "Error de asignación de memoria\n");
        return;
    }
    newNode->pair.identificador_binario = strdup(identificador_binario);
    newNode->pair.Estructura_register.mnemonic = strdup(mnemonic);
    newNode->pair.Estructura_register.value = value;
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;

    int direct_index = binary5ToIndex(identificador_binario);
    if (direct_index >= 0) {
        table->direct[direct_index] = &newNode->pair.Estructura_register;
    }
}

// Buscar un nodo en la tabla hash
Estructura_register *find_register(Diccionario_registros *table, char *identificador_binario) {
    int direct_index = binary5ToIndex(identificador_binario);
    if (direct_index >= 0) {
        return table->direct[direct_index];
    }

unsigned int index = hashRegister(identificador_binario, table->size);
    NodeRegister *node = table->buckets[index];
    while (node) {
        if (strcmp(node->pair.identificador_binario, identificador_binario) == 0) {
            return &node->pair.Estructura_register;
        }
        node = node->next;
    }
    return NULL;  // Indica que no se encontró la clave
}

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

static void writeRegisterValue(Estructura_register *reg, int32_t value) {
    if (reg == NULL) {
        return;
    }
    if (strcmp(reg->mnemonic, "zero") == 0) {
        reg->value = 0;
        return;
    }
    reg->value = value;
}

// Liberar memoria de la tabla hash
void freeHashTable_register(Diccionario_registros *table) {
    for (int i = 0; i < table->size; i++) {
        NodeRegister *node = table->buckets[i];
        while (node) {
            NodeRegister *temp = node;
            node = node->next;
            free(temp->pair.identificador_binario);
            free(temp->pair.Estructura_register.mnemonic);
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}

void fillRegisterTable(Diccionario_registros *table) {
    insert_register(table, "00000", "zero", 0);
    insert_register(table, "00001", "ra", 0);
    insert_register(table, "00010", "sp", 0);
//    insert_register(table, "00011", "gp", 268468224);
    insert_register(table, "00011", "gp", 0);
    insert_register(table, "00100", "tp", 0);
    insert_register(table, "00101", "t0", 0);
    insert_register(table, "00110", "t1", 0);
    insert_register(table, "00111", "t2", 0);
    insert_register(table, "01000", "s0/fp", 0);
    insert_register(table, "01001", "s1", 0);
    insert_register(table, "01010", "a0", 0);
    insert_register(table, "01011", "a1", 0);
    insert_register(table, "01100", "a2", 0);
    insert_register(table, "01101", "a3", 0);
    insert_register(table, "01110", "a4", 0);
    insert_register(table, "01111", "a5", 0);
    insert_register(table, "10000", "a6", 0);
    insert_register(table, "10001", "a7", 0);
    insert_register(table, "10010", "s2", 0);
    insert_register(table, "10011", "s3", 0);
    insert_register(table, "10100", "s4", 0);
    insert_register(table, "10101", "s5", 0);
    insert_register(table, "10110", "s6", 0);
    insert_register(table, "10111", "s7", 0);
    insert_register(table, "11000", "s8", 0);
    insert_register(table, "11001", "s9", 0);
    insert_register(table, "11010", "s10", 0);
    insert_register(table, "11011", "s11", 0);
    insert_register(table, "11100", "t3", 0);
    insert_register(table, "11101", "t4", 0);
    insert_register(table, "11110", "t5", 0);
    insert_register(table, "11111", "t6", 0);
}




//······························Creacion del banco de instrucciones······································


// Estructura para mantener el mnemónico y el tipo de instrucción.
typedef struct {
    char *instrMnemonic;
    char *instrType;
} InstructionData;

// Estructura para el par clave-valor
typedef struct {
    char *opcode; // Ahora usamos una cadena como clave para opcode
    InstructionData instruction;
} InstructionPair;

// Nodo de la lista enlazada para manejar colisiones
typedef struct InstructionNode {
    InstructionPair pair;
    struct InstructionNode *next;
} InstructionNode;

// Estructura de la tabla hash
typedef struct {
    InstructionNode **buckets;
    int size;
    InstructionData *direct[1024];
} InstructionDiccionario;

static int binaryKeyToIndex(const char *bits, int width) {
    if (bits == NULL) {
        return -1;
    }

    int value = 0;
    for (int i = 0; i < width; ++i) {
        char c = bits[i];
        if (c != '0' && c != '1') {
            return -1;
        }
        value = (value << 1) | (c - '0');
    }

    if (bits[width] != '\0') {
        return -1;
    }

    return value;
}

// Función de hash simple basada en la suma de caracteres de la cadena clave
unsigned int hashInstruction(char *opcode, int tableSize) {
    unsigned long hash = 5381;
    int c;
    while ((c = *opcode++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    return hash % tableSize;
}

// Crear una tabla hash para instrucciones
InstructionDiccionario *createInstructionTable(int size) {
    InstructionDiccionario *table = (InstructionDiccionario *)malloc(sizeof(InstructionDiccionario));
    table->size = size;
    table->buckets = (InstructionNode **)malloc(sizeof(InstructionNode *) * size);
    for (int i = 0; i < size; i++) {
        table->buckets[i] = NULL;
    }
    for (int i = 0; i < 1024; i++) {
        table->direct[i] = NULL;
    }
    return table;
}

// Insertar un nuevo nodo en la tabla hash de instrucciones
void insertInstruction(InstructionDiccionario *table, char *opcode, char *mnemonic, char *type) {
    unsigned int index = hashInstruction(opcode, table->size);
    InstructionNode *newNode = (InstructionNode *)malloc(sizeof(InstructionNode));
    if (!newNode) {
        fprintf(stderr, "Error de asignación de memoria\n");
        return;
    }
    newNode->pair.opcode = strdup(opcode);
    newNode->pair.instruction.instrMnemonic = strdup(mnemonic);
    newNode->pair.instruction.instrType = strdup(type);
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;

    int direct_index = binaryKeyToIndex(opcode, 10);
    if (direct_index >= 0) {
        table->direct[direct_index] = &newNode->pair.instruction;
    }
}

// Buscar un nodo en la tabla hash de instrucciones
InstructionData *findInstruction(InstructionDiccionario *table, char *opcode) {
    int direct_index = binaryKeyToIndex(opcode, 10);
    if (direct_index >= 0) {
        return table->direct[direct_index];
    }

    unsigned int index = hashInstruction(opcode, table->size);
    InstructionNode *node = table->buckets[index];
    while (node) {
        if (strcmp(node->pair.opcode, opcode) == 0) {
            return &node->pair.instruction;
        }
        node = node->next;
    }
    return NULL;  // Indica que no se encontró la clave
}

// Liberar memoria de la tabla hash de instrucciones
void freeInstructionTable(InstructionDiccionario *table) {
    for (int i = 0; i < table->size; i++) {
        InstructionNode *node = table->buckets[i];
        while (node) {
            InstructionNode *temp = node;
            node = node->next;
            free(temp->pair.opcode);
            free(temp->pair.instruction.instrMnemonic);
            free(temp->pair.instruction.instrType);
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}


void fillInstructionTable(InstructionDiccionario *table) {
    insertInstruction(table, "0000011000", "lb", "I");
    insertInstruction(table, "0000011001", "lh", "I");
    insertInstruction(table, "0000011010", "lw", "I");
    insertInstruction(table, "0000011100", "lbu", "I");
    insertInstruction(table, "0000011101", "lhu", "I");
    insertInstruction(table, "0001111000", "fence", "I");
    insertInstruction(table, "0001111001", "fence.i", "I");
    insertInstruction(table, "0010011000", "addi", "I");
    insertInstruction(table, "0010011001", "slli", "I");
    insertInstruction(table, "0010011010", "slti", "I");
    insertInstruction(table, "0010011011", "sltiu", "I");
    insertInstruction(table, "0010011100", "xori", "I");
    //insertInstruction(table, "0010011101", "srli", "I"); // Note: srli and srai share the same opcode and func3
    insertInstruction(table, "0010011101", "srai", "I");
    insertInstruction(table, "0010011110", "ori", "I");
    insertInstruction(table, "0010011111", "andi", "I");
    //insertInstruction(table, "0010111-", "auipc", "U"); // No func3
    insertInstruction(table, "0011011000", "addiw", "I");
    insertInstruction(table, "0011011001", "slliw", "I");
    insertInstruction(table, "0011011101", "srliw", "I");
    insertInstruction(table, "0011011101", "sraiw", "I");
    insertInstruction(table, "0100011000", "sb", "S");
    insertInstruction(table, "0100011001", "sh", "S");
    insertInstruction(table, "0100011010", "sw", "S");
    insertInstruction(table, "0110011000", "add", "R");
    insertInstruction(table, "0110011000", "sub", "R"); // Note: add and sub share the same opcode and func3
    insertInstruction(table, "0110011001", "sll", "R");
    insertInstruction(table, "0110011010", "slt", "R");
    insertInstruction(table, "0110011011", "sltu", "R");
    insertInstruction(table, "0110011100", "xor", "R");
    insertInstruction(table, "0110011101", "srl", "R");
    insertInstruction(table, "0110011101", "sra", "R");
    insertInstruction(table, "0110011110", "or", "R");
    insertInstruction(table, "0110011111", "and", "R");
    //insertInstruction(table, "0110111-", "lui", "U"); // No func3
    insertInstruction(table, "0111011000", "addw", "R");
    insertInstruction(table, "0111011000", "subw", "R"); // Note: addw and subw share the same opcode and func3
    insertInstruction(table, "0111011001", "sllw", "R");
    insertInstruction(table, "0111011101", "srlw", "R");
    insertInstruction(table, "0111011101", "sraw", "R");
    insertInstruction(table, "1100011000", "beq", "SB");
    insertInstruction(table, "1100011001", "bne", "SB");
    insertInstruction(table, "1100011100", "blt", "SB");
    insertInstruction(table, "1100011101", "bge", "SB");
    insertInstruction(table, "1100011110", "bltu", "SB");
    insertInstruction(table, "1100011111", "bgeu", "SB");
    insertInstruction(table, "1100111000", "jalr", "I");
    //insertInstruction(table, "1101111-", "jal", "J"); // No func3
    insertInstruction(table, "1110011000", "ecall", "I");
}

//······························Creacion del .data······································

// Estructura para el par clave-valor
typedef struct {
    int direccion;
    int valor;
    int linea;  // Agregamos el campo linea
} estructura_data;

// Para datos
typedef struct NodeData {
    estructura_data acceso;
    struct NodeData *next;
} NodeData;


// Estructura de la tabla hash
typedef struct {
    NodeData **buckets;
    int size;
} DiccionarioData;

void handleSDLEvents(bool *quit, DiccionarioData *diccionario_data, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, Coordenada *coordTable);

// Función de hash simple basada en el valor de la clave
// Función de hash para datos
unsigned int hashData(int direccion, int tableSize) {
    return ((unsigned int)direccion) % (unsigned int)tableSize;
}
// Crear una tabla hash
DiccionarioData *createHashTable_data(int size) {
    DiccionarioData *table = (DiccionarioData *)malloc(sizeof(DiccionarioData));
    table->size = size;
    table->buckets = (NodeData **)malloc(sizeof(NodeData *) * size);
    for (int i = 0; i < size; i++) {
        table->buckets[i] = NULL;
    }
    return table;
}

// Insertar un nuevo nodo en la tabla hash
void insert_data(DiccionarioData *table, int direccion, int valor, int linea) {
    unsigned int index = hashData(direccion, table->size);
    NodeData *newNode = (NodeData *)malloc(sizeof(NodeData));
    newNode->acceso.direccion = direccion;
    newNode->acceso.valor = valor;
    newNode->acceso.linea = linea;
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;
}



// Buscar un nodo en la tabla hash
estructura_data *find_data(DiccionarioData *table, int direccion) {
    unsigned int index = hashData(direccion, table->size);
    NodeData *node = table->buckets[index];
    while (node) {
        if (node->acceso.direccion == direccion) {
            return &(node->acceso);  // Devuelve el puntero a la estructura estructura_data
        }
        node = node->next;
    }
    return NULL;  // Indica que no se encontró la clave
}


// Liberar memoria de la tabla hash
void freeHashTable_data(DiccionarioData *table) {
    for (int i = 0; i < table->size; i++) {
        NodeData *node = table->buckets[i];
        while (node) {
            NodeData *temp = node;
            node = node->next;
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}


// Leer datos del archivo
int leerData(char data[MAX_DATA][MAX_DATA_LENGTH]) {
    FILE *archivo;
    int num_data = 0;

    archivo = fopen(selected_data_file, "r");

    if (archivo == NULL) {
        fprintf(stderr, "Error al abrir el archivo de datos: %s\n", selected_data_file);
        return -1;
    }

    while (fgets(data[num_data], MAX_DATA_LENGTH, archivo)) {
        // Eliminar el salto de línea al final de cada línea leída
        data[num_data][strcspn(data[num_data], "\n")] = '\0';
        num_data++;
        if (num_data >= MAX_DATA) {
            fprintf(stderr, "Se ha alcanzado el máximo de líneas permitido.\n");
            break;
        }
    }

    fclose(archivo);
    return num_data;
}





// ·····················Función para leer el archivo y almacenar las líneas en un arreglo··································
int leerArchivo(char lineas[MAX_LINES][MAX_LINE_LENGTH]) {
    FILE *archivo;
    int num_lineas = 0;

    // Abre el archivo en modo lectura
    archivo = fopen(selected_text_file, "r");

    // Verifica si el archivo se abrió correctamente
    if (archivo == NULL) {
        fprintf(stderr, "Error al abrir el archivo de instrucciones: %s\n", selected_text_file);
        return -1;
    }

    // Lee el archivo línea por línea
    while (fgets(lineas[num_lineas], sizeof(lineas[0]), archivo)) {
        // Incrementa el contador de líneas
        num_lineas++;
        // Verifica si se ha alcanzado el máximo de líneas
        if (num_lineas >= MAX_LINES) {
            fprintf(stderr, "Se ha alcanzado el máximo de líneas permitido.\n");
            break;
        }
    }

    // Cierra el archivo
    fclose(archivo);

    return num_lineas;
}




//###############################################       Instruccion        ####################################################################################################################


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
    long immediate = strtol(imm, NULL, 2);

    // Verificar y extender el signo si es necesario
    if (imm[0] == '1') {
        immediate -= (1L << 20);  // Extiende el signo a 20 bits
    }


    immediate = immediate * 2;

    printf("Inmediato convertido a decimal: %ld\n", immediate);

    // Buscar los registros en la tabla hash
    Estructura_register *data_rd = find_register(table, rd);

    printf("jal rd[%s], %ld\n",data_rd->mnemonic, immediate);


    if (data_rd) {
        // Realizar la operación JAL


        int result = PC + immediate;

        data_rd->value = PC + 4;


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
    long immediate = strtol(imm, NULL, 2);

    // Buscar registro en la tabla
    Estructura_register *data_rd = find_register(table, rd);
    printf("El inmediato del LUI es: %ld\n", immediate);

    if(strcmp(data_rd->mnemonic,"zero") == 0){

        data_rd->value=0;

    }

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("Carga Superior Inmediata (LUI): Valor inmediato después del desplazamiento = %ld\n", immediate);
    printf("lui %s, %ld\n", data_rd->mnemonic, immediate);


    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate;
        printf("LUI: Se actualiza %s a %ld\n\n", data_rd->mnemonic, immediate);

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
    long immediate = strtol(imm, NULL, 2);

    // Extiende el signo a 32 bits
    if (imm[0] == '1') {
        immediate |= (-1L << 20);
    }



    printf("El inmediato del AUIPC es: %ld\n", immediate);

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("(AUIPC): Valor inmediato después del desplazamiento = %ld\n", immediate);


    // Buscar registro en la tabla
    Estructura_register *data_rd = find_register(table, rd);

    if (strcmp(data_rd->mnemonic,"zero") == 0){

        data_rd->value = 0;
    }

    printf("auipc %s, %ld\n", data_rd->mnemonic, immediate);

    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate + PC;
        printf("AUIPC: Se actualiza %s a %ld\n", data_rd->mnemonic, immediate);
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
    Estructura_register *data_a2 = find_register(table, "01100"); //instrumento
    Estructura_register *data_a3 = find_register(table, "01101"); //volumen

    Estructura_register *data_a7 = find_register(table, "10001"); //tipo de ecall


    //Syscall de delay
    if(data_a7->value == 32){

        printf("Ecall de delay de %d ms\n", data_a0->value);
        SDL_Delay(data_a0->value);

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
        SDL_Delay(data_a1->value); // Play for 1 second
        SDL_PauseAudioDevice(device, 1); // Stop audio

        SDL_CloseAudioDevice(device);
    }

    else{

        srand(time(NULL));   // Initialization, should only be called once.
        int r = rand()%4;      // Returns a pseudo-random integer between 0 and RAND_MAX.
        data_a0->value = r;

    }

}

void addi(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, char *rs1, char *rd, int imm_value) {
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd  = find_register(table, rd);
    Estructura_register *data_ra  = find_register(table, "00001");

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

                if(imm_value<0){
                    sp_counter = sp_counter + abs(imm_value)/4;
                    printf("Imm negativo: sp_counter = %d\n", sp_counter);
                }

                else{
                    sp_counter = sp_counter - abs(imm_value)/4;
                    printf("Imm positivo: sp_counter = %d\n", sp_counter);
                }

                if (!isValidSpIndex(sp_counter, "addi(sp,sp,imm)")) {
                    exit(-1);
                }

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

    estructura_data *data_memory = find_data(table_data,llave_diccionario);

     if (data_rd->value == -65536 && imm_value == 4) {  // Asumiendo que KEY_INPUT_ADDRESS es una dirección especial para E/S
        data_rd->value = pressed_key;
        printf("Carácter '%c' (ASCII %d) leído y almacenado en %s.\n", pressed_key, pressed_key, data_rd->mnemonic);
        return;
    }

     if (data_rd->value == -65536 && imm_value == 0) {  // Asumiendo que KEY_INPUT_ADDRESS es una dirección especial para E/S
        data_rd->value = KEY_STATUS_ADDRESS;
        printf("Carácter '%c' (ASCII %d) leído y almacenado en %s.\n", pressed_key, pressed_key, data_rd->mnemonic);
        return;
    }
    else if (data_memory == NULL) {
        printf("LLave no encontrada: %d\n", llave_diccionario);
        if (llave_diccionario < 0) {
            unsigned long canonical_decimal = (unsigned long)llave_diccionario & 0xFFFFFFFF;

            printf("El valor canónico decimal del inmediato negativo es: %lu\n", canonical_decimal);
            printf("El valor canónico decimal se guarda en: rd(%s)\n",data_rd->mnemonic);
            data_rd->value = canonical_decimal;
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
                    exit(-1);
                }

                data_rd->value = sp_list[index];


                printf("Cargado el valor de %d en el registro %s del sp_list[%d]\n", sp_list[index], data_rd->mnemonic,index);
                printf("Contenido actual de sp_list (stack):\n");
                for (int i = 98; i <= 120; i++) {  // Asume que 'sp' es el índice del último elemento usado en el stack
                    printf("sp_list[%d] = %d\n", i, sp_list[i]);
                }
                return;
            } 

            else {
                // Lectura de framebuffer por índice directo (0..2047).
                int framebuffer_index = llave_diccionario;
                if (framebuffer_index < 0 || framebuffer_index >= FRAMEBUFFER_SIZE) {
                    return;
                }
                data_rd->value = colores_guardados[framebuffer_index];
                return;
            }



        }

    }
    

    else{

        valor_memoria = data_memory->valor;
        data_rd->value = valor_memoria;
        printf("Registro %s(%s) es actualizado con el valor %d\n", data_rd->mnemonic, rd, valor_memoria);

    }




    return;
}


void sw(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table, 
    char *rs1, 
    char *rs2, 
    int imm_value, 
    DiccionarioData *table_data) {

    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rs2 = find_register(table, rs2);
    Estructura_register *data_ra = find_register(table, "00010");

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


    if ((PC == 4196620) || (PC == 4196628) && !bbman) {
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

    if(data_rs1->value == -65536 && offset == 0){
        printf("Detecte status address!\n");
        KEY_STATUS_ADDRESS = 0;
        return;
    }

    if(data_rs1->value == -65536 && offset == 4){
        printf("Detecte status address!\n");
        pressed_key = 0;
        return;
    }



    // Buscar o crear el nodo en la tabla de datos para la dirección efectiva
    estructura_data *data_memory = find_data(table_data, effective_address);

    if (data_memory == NULL) {
        if(imm_value < 0){

            printf("No existe una dirección de memoria para almacenar, creando nueva entrada.\n");
            unsigned long canonical_decimal = (unsigned long)effective_address & 0xFFFFFFFF;
            data_rs2->value = canonical_decimal;
            printf("El valor canónico decimal del inmediato negativo es: %lu\n", canonical_decimal);
            printf("Se almacenara %s en el registro %d.\n",data_rs2->mnemonic ,data_rs2->value);

            return;


        }
        else if (strcmp(data_rs1->mnemonic,"sp") == 0){
        // Calcula el índice en sp_list usando sp y el offset inmediato
               
                int index = imm_value/4 + sp_counter;
                if (!isValidSpIndex(index, "sw(sp+imm)")) {
                    exit(-1);
                }
                sp_list[index] = data_rs2->value;
                printf("sp_list[%d]=%d\n", index, sp_list[index]);
                printf("Almacenado el valor %d de %s en el índice de stack %d\n", data_rs2->value, data_rs2->mnemonic, index);
                for (int i = 98; i <= 120; i++) {  // Asume que 'sp' es el índice del último elemento usado en el stack
                    printf("sp_list[%d] = %d\n", i, sp_list[i]);
                }

                return;
        }

        else {
            printf("rs2(%s){%d} <- rs1(%s){%d}\n", data_rs2->mnemonic, data_rs2->value, data_rs1->mnemonic, data_rs1->value);

            int framebuffer_index = effective_address;
            if (framebuffer_index >= 0 && framebuffer_index < FRAMEBUFFER_SIZE) {
                color_gp = data_rs2->value;
                colores_guardados[framebuffer_index] = color_gp;
                updateGraphics(renderer, 0, 0, 0);
                return;
            }

            data_rs1->value = data_rs2->value;
            return;
        }
    } 


    else {


        // Si existe, actualizamos el valor
        data_memory->valor = data_rs2->value;
        printf("Almacenado el valor %d de %s en la dirección de memoria %d\n", data_rs2->value, data_rs2->mnemonic, effective_address);

    }

}




void sll(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *table,  char *rs2, char *rs1, char *rd){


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

    //R[rd] = PC + 4 ; PC = R[rs1] + imm
    // Buscar los registros en la tabla hash
    Estructura_register *data_rs1 = find_register(table, rs1);
    Estructura_register *data_rd = find_register(table, rd);

    if (data_rs1 && data_rd) {
        // Realizar la operación jalr

        int return_pc = PC + 4;
        int target_pc = data_rs1->value + imm_value;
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


//###############################################         Formato        ####################################################################################################################

void instruction_r(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, char *nemonico){
    char rs2[6];
    char rs1[6];
    char rd[6];
    char func3[4];
    char funct7[8];
    (void)nemonico;

    strncpy(rs2, lineas[numero_linea] + 7, 5);
    rs2[5] = '\0';
    strncpy(rs1, lineas[numero_linea] + 12, 5);
    rs1[5] = '\0';
    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';
    strncpy(func3, lineas[numero_linea] + 17, 3);
    func3[3] = '\0';
    strncpy(funct7, lineas[numero_linea], 7);
    funct7[7] = '\0';

    Estructura_register *data_rs1 = find_register(registerTable, rs1);
    Estructura_register *data_rs2 = find_register(registerTable, rs2);
    Estructura_register *data_rd = find_register(registerTable, rd);
    if (data_rs1 == NULL || data_rs2 == NULL || data_rd == NULL) {
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        if (!data_rd) printf("Registro no encontrado: %s\n", rd);
        exit(-1);
    }

    int32_t rs1_signed = readRegisterSigned(data_rs1);
    int32_t rs2_signed = readRegisterSigned(data_rs2);
    uint32_t rs1_unsigned = readRegisterUnsigned(data_rs1);
    uint32_t rs2_unsigned = readRegisterUnsigned(data_rs2);
    int32_t result = 0;
    bool valid = true;

    if (strcmp(func3, "000") == 0) {
        if (strcmp(funct7, "0100000") == 0) {
            result = rs1_signed - rs2_signed;
            printf("La instruccion es: sub\n");
        } else if (strcmp(funct7, "0000000") == 0) {
            result = rs1_signed + rs2_signed;
            printf("La instruccion es: add\n");
        } else {
            valid = false;
        }
    } else if (strcmp(func3, "001") == 0) {
        result = (int32_t)(rs1_unsigned << (rs2_unsigned & 0x1F));
        printf("La instruccion es: sll\n");
    } else if (strcmp(func3, "010") == 0) {
        result = (rs1_signed < rs2_signed) ? 1 : 0;
        printf("La instruccion es: slt\n");
    } else if (strcmp(func3, "011") == 0) {
        result = (rs1_unsigned < rs2_unsigned) ? 1 : 0;
        printf("La instruccion es: sltu\n");
    } else if (strcmp(func3, "100") == 0) {
        result = rs1_signed ^ rs2_signed;
        printf("La instruccion es: xor\n");
    } else if (strcmp(func3, "101") == 0) {
        if (strcmp(funct7, "0100000") == 0) {
            result = rs1_signed >> (rs2_unsigned & 0x1F);
            printf("La instruccion es: sra\n");
        } else if (strcmp(funct7, "0000000") == 0) {
            result = (int32_t)(rs1_unsigned >> (rs2_unsigned & 0x1F));
            printf("La instruccion es: srl\n");
        } else {
            valid = false;
        }
    } else if (strcmp(func3, "110") == 0) {
        result = rs1_signed | rs2_signed;
        printf("La instruccion es: or\n");
    } else if (strcmp(func3, "111") == 0) {
        result = rs1_signed & rs2_signed;
        printf("La instruccion es: and\n");
    } else {
        valid = false;
    }

    if (!valid) {
        printf("R-type no soportada. funct7=%s func3=%s\n", funct7, func3);
        exit(-1);
    }

    writeRegisterValue(data_rd, result);
    PC = PC + 4;
}

void instruction_i(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, char *nemonico, DiccionarioData *dataTable){
    char rs1[6];
    char imm[13];
    char rd[6];
    char funct7[8];
    char shamt_bits[6];

    strncpy(imm, lineas[numero_linea], 12);
    imm[12] = '\0';
    strncpy(rs1, lineas[numero_linea] + 12, 5);
    rs1[5] = '\0';
    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';
    strncpy(funct7, lineas[numero_linea], 7);
    funct7[7] = '\0';
    strncpy(shamt_bits, lineas[numero_linea] + 7, 5);
    shamt_bits[5] = '\0';

    long immediate = strtol(imm, NULL, 2);
    if (imm[0] == '1') {
        immediate -= (1L << 12);
    }
    int shamt = (int)strtol(shamt_bits, NULL, 2);

    if (strcmp(nemonico, "xori") == 0){
        xori(lineas, numero_linea, registerTable, rs1, rd, (int)immediate);
        PC = PC + 4;
        return;
    }

    if(strcmp(nemonico, "addi") == 0){
        addi(lineas, numero_linea, registerTable, rs1, rd, (int)immediate);
        PC = PC + 4;
        return;
    }

    if (strcmp(nemonico, "ori") == 0 || strcmp(nemonico, "andi") == 0 ||
        strcmp(nemonico, "slti") == 0 || strcmp(nemonico, "sltiu") == 0) {
        Estructura_register *data_rs1 = find_register(registerTable, rs1);
        Estructura_register *data_rd = find_register(registerTable, rd);
        if (data_rs1 == NULL || data_rd == NULL) {
            printf("Error: Registro no encontrado en I-type extendida.\n");
            exit(-1);
        }

        int32_t rs1_signed = readRegisterSigned(data_rs1);
        uint32_t rs1_unsigned = readRegisterUnsigned(data_rs1);
        int32_t result = 0;

        if (strcmp(nemonico, "ori") == 0) {
            result = rs1_signed | (int32_t)immediate;
        } else if (strcmp(nemonico, "andi") == 0) {
            result = rs1_signed & (int32_t)immediate;
        } else if (strcmp(nemonico, "slti") == 0) {
            result = (rs1_signed < (int32_t)immediate) ? 1 : 0;
        } else {
            result = (rs1_unsigned < (uint32_t)((int32_t)immediate)) ? 1 : 0;
        }

        writeRegisterValue(data_rd, result);
        PC = PC + 4;
        return;
    }

    if(strcmp(nemonico, "lw") == 0 || strcmp(nemonico, "lb") == 0 ||
       strcmp(nemonico, "lh") == 0 || strcmp(nemonico, "lbu") == 0 ||
       strcmp(nemonico, "lhu") == 0){
        lw(lineas, numero_linea, registerTable, rs1, rd, (int)immediate, dataTable);
        Estructura_register *data_rd = find_register(registerTable, rd);
        if (data_rd == NULL) {
            printf("Error: Registro destino no encontrado para load.\n");
            exit(-1);
        }

        if (strcmp(nemonico, "lb") == 0) {
            writeRegisterValue(data_rd, (int8_t)(data_rd->value & 0xFF));
        } else if (strcmp(nemonico, "lh") == 0) {
            writeRegisterValue(data_rd, (int16_t)(data_rd->value & 0xFFFF));
        } else if (strcmp(nemonico, "lbu") == 0) {
            writeRegisterValue(data_rd, (int32_t)((uint8_t)(data_rd->value & 0xFF)));
        } else if (strcmp(nemonico, "lhu") == 0) {
            writeRegisterValue(data_rd, (int32_t)((uint16_t)(data_rd->value & 0xFFFF)));
        }

        PC = PC + 4;
        return;
    }

    if(strcmp(nemonico, "jalr") == 0){
        jalr(lineas, numero_linea, registerTable, rs1, rd, (int)immediate);
        return;
    }

    if (strcmp(nemonico,"slli") == 0){
        slli(lineas, numero_linea, registerTable, rs1, rd, shamt);
        PC = PC + 4;
        return;
    }

    if (strcmp(nemonico, "srai") == 0 || strcmp(nemonico, "srli") == 0) {
        Estructura_register *data_rs1 = find_register(registerTable, rs1);
        Estructura_register *data_rd = find_register(registerTable, rd);
        if (data_rs1 == NULL || data_rd == NULL) {
            printf("Error: Registro no encontrado en shift inmediato.\n");
            exit(-1);
        }

        uint32_t rs1_unsigned = readRegisterUnsigned(data_rs1);
        int32_t rs1_signed = readRegisterSigned(data_rs1);
        int32_t result = 0;

        if (strcmp(funct7, "0100000") == 0) {
            result = rs1_signed >> (shamt & 0x1F);
        } else {
            result = (int32_t)(rs1_unsigned >> (shamt & 0x1F));
        }

        writeRegisterValue(data_rd, result);
        PC = PC + 4;
        return;
    }

    if (strcmp(nemonico, "fence") == 0 || strcmp(nemonico, "fence.i") == 0) {
        PC = PC + 4;
        return;
    }

    printf("I-type no soportada: %s\n", nemonico);
    exit(-1);
}

void instruction_s(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, char *nemonico, DiccionarioData *dataTable){
    char rs2[6];
    char rs1[6];
    char imm[13];
        
        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(rs2, lineas[numero_linea] + 7, 5);
        rs2[5] = '\0';
        
        strncpy(rs1, lineas[numero_linea] + 12, 5);
        rs1[5] = '\0';
        
        strncpy(imm, lineas[numero_linea] + 0, 7);
        imm[7] = '\0';
        
        strncpy(imm + 7, lineas[numero_linea] + 20, 5);
        imm[12] = '\0';  // 12 bits + terminador nulo
        
        
        
        //printf( "rs2 : %s, rs1: %s, imm: %s\n",rs2, rs2 , imm);
        
        // Convertir el inmediato binario a un número
        long immediate = strtol(imm, NULL, 2);

     // Verificar y extender el signo si es necesario
        if (imm[0] == '1') {
            immediate -= (1L << 12);  // Extiende el signo a 20 bits
        }



        if (strcmp(nemonico,"sw") == 0){
            sw(lineas, numero_linea, registerTable, rs1, rs2, immediate, dataTable);
            PC = PC + 4;
            return;
        }

        if (strcmp(nemonico, "sb") == 0 || strcmp(nemonico, "sh") == 0) {
            Estructura_register *data_rs2 = find_register(registerTable, rs2);
            if (data_rs2 == NULL) {
                printf("Registro no encontrado: %s\n", rs2);
                exit(-1);
            }

            int original_value = data_rs2->value;
            if (strcmp(nemonico, "sb") == 0) {
                data_rs2->value = original_value & 0xFF;
            } else {
                data_rs2->value = original_value & 0xFFFF;
            }

            sw(lineas, numero_linea, registerTable, rs1, rs2, immediate, dataTable);
            data_rs2->value = original_value;
            PC = PC + 4;
            return;
        }

        printf("S-type no soportada: %s\n", nemonico);
        exit(-1);

}

void instruction_sb(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, 
    char *nemonico) {
    char rs2[6];
    char rs1[6];
    char imm[13]; 
    bool branch_taken = false;

        //beq, bge, blt, bne

        printf("Procesando línea %d: %s\n", numero_linea+3, lineas[numero_linea]);  // Añade \n para mejor formato

        strncpy(rs2, lineas[numero_linea] + 7, 5);  // Asume que los bits de rs2 empiezan en la posición 7
        rs2[5] = '\0';

        strncpy(rs1, lineas[numero_linea] + 12, 5);  // Asume que los bits de rs1 empiezan en la posición 
        rs1[5] = '\0';
 

        strncpy(imm, lineas[numero_linea] + 0, 7);  // Copia los primeros 7 caracteres
        imm[7] = '\0';  // Asegúrate de terminar la cadena
        strncpy(imm + 7, lineas[numero_linea] + 20, 5);  // Copia 5 caracteres desde el índice 21
        imm[12] = '\0';  // Finaliza la cadena correctamente
        

        long immediate = strtol(imm, NULL, 2);  // Convierte de binario a decimal

        // Extensión de signo para un número binario de 12 bits
        if (imm[0] == '1') {
            immediate -= (1L << 12);  // Ajuste para extensión de signo negativo
            immediate-=1;
        }


        int old_pc = PC;

        if (strcmp(nemonico, "beq") == 0){
            beq(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else if (strcmp(nemonico, "bge") == 0){
            bge(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else if (strcmp(nemonico, "blt") == 0){
            blt(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else if (strcmp(nemonico, "bne") == 0){
            bne(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else if (strcmp(nemonico, "bltu") == 0){
            bltu(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else if (strcmp(nemonico, "bgeu") == 0){
            bgeu(lineas, numero_linea, registerTable, rs1, rs2, immediate);
        }

        else {
            printf("Mnemónico no reconocido: '%s'\n", nemonico);  // Diagnóstico para mnemónicos no reconocidos
            exit(-1);
        }

        branch_taken = (PC != old_pc + 4);
        statsRecordBranch(branch_taken);

    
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


    for (int i = 0; i < 100000000; i++) {
        if (i < 0 || i >= num_lineas) {
            break;
        }

        statsRecordInstruction(i);

        printf("\n\n#########################################################################################\n");

        printf("PC actual de validator es: %d\n", PC);
        data_zero->value = 0;

        const Uint8 *keystate = SDL_GetKeyboardState(NULL);


        handleSDLEvents(quit, dataTable, instructionTable, registerTable, coordTable);

        if(*quit == true) break;
        if(keystate[SDL_SCANCODE_1]){
            pressed_key = 49;
            KEY_STATUS_ADDRESS = 1;
        }

        else if(keystate[SDL_SCANCODE_2]){
            pressed_key = 50;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_W]){
            pressed_key = 119;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_S]){
            pressed_key = 115;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_O]){
            pressed_key = 111;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_L]){
            pressed_key = 108;
            KEY_STATUS_ADDRESS = 1;

        }


        else if(keystate[SDL_SCANCODE_A]){
            pressed_key = 97;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_D]){
            pressed_key = 100;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_T]){
            pressed_key = 116;
            KEY_STATUS_ADDRESS = 1;

        }

        else if(keystate[SDL_SCANCODE_Y]){
            pressed_key = 121;
            KEY_STATUS_ADDRESS = 1;

        }

        else{
            pressed_key = 0;
            KEY_STATUS_ADDRESS = 0;

        }


        printf("Numero de linea:%d\n",i+3);
        //printf("Procesando línea %d: %s", i+1, lineas[i]);
        numero_linea = i;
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
            auipc(lineas,i,registerTable);
            PC = PC + 4;

            i = (PC-text_init)/4-1;

        } else if (strcmp(opcode, "0110111") == 0) {
            lui(lineas,i,registerTable);
            PC = PC + 4;

            i = (PC-text_init)/4-1;

        } else if (strcmp(opcode, "1101111") == 0) {
            printf("La operación es: jal\n");
            jal(lineas, i, registerTable); // Aquí 0 es el número de línea
            i = (PC-text_init)/4-1;

        } else if (strcmp(opcode, "0110011") == 0) {
            instruction_r(lineas, i, registerTable, "r");
            i = (PC-text_init)/4-1;
        } else {
            //printf("Opcode desconocido. Buscando en tabla...\n");
            // Buscar en la tabla hash con la cadena obtenida
            InstructionData *data_instruction = findInstruction(instructionTable, opcode_func3);
            if (data_instruction) {
                printf("Instrucción encontrada: Mnemónico: %s, Tipo: %s\n\n", data_instruction->instrMnemonic, data_instruction->instrType);

                char *instruccion = data_instruction->instrMnemonic;
                char *tipo_instruccion = data_instruction->instrType;

             if (strcmp(instruccion, "ecall") == 0) {
                    ecall(registerTable);
                    PC = PC+4;
                    i = (PC-text_init)/4-1;




                }
                if (strcmp(tipo_instruccion, "R") == 0) {
                    instruction_r(lineas, i, registerTable, instruccion);
                    i = (PC-text_init)/4-1;



                }

                else if (strcmp(tipo_instruccion, "I") == 0) {
                    instruction_i(lineas, i, registerTable, instruccion, dataTable);
                    i = (PC-text_init)/4-1;


                }

                else if (strcmp(tipo_instruccion, "S") == 0) {
                    instruction_s(lineas, i, registerTable, instruccion, dataTable);
                    i = (PC-text_init)/4-1;



                }

                else if (strcmp(tipo_instruccion, "SB") == 0) {
                    instruction_sb(lineas, i, registerTable, instruccion);
                    i = (PC-text_init)/4-1;


                }


            } else {
                printf("No se encontró una instrucción para el opcode_func3: %s\n\n", opcode_func3);
                exit(-1);
            }
        }

        maybeRenderFramebuffer(renderer, false);
        statsMaybeReport(false);
    }

    maybeRenderFramebuffer(renderer, true);
    statsMaybeReport(true);
}


///////////////////////////////////////////////////////////////////////////////////////////////////////
//Funcion para crear el sdl y dividirlo en cuadriculas
int initSDL(SDL_Window **window, SDL_Renderer **renderer) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }

    *window = SDL_CreateWindow("Emulador", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE, 0);
    if (*window == NULL) {
        fprintf(stderr, "Window could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_ACCELERATED);
    if (*renderer == NULL) {
        *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_SOFTWARE);
    }

    if (*renderer == NULL) {
        fprintf(stderr, "Renderer could not be created! SDL Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(*window);
        SDL_Quit();
        return 1;
    }

    return 0;
}




//Función para pintar un pixel específico

// Función para pintar un pixel específico con un color dado
void paintPixel(SDL_Renderer *renderer, int x, int y, int colorDecimal) {
    SDL_Rect pixelRect = {x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE};

    // Extracción de los componentes RGB del color decimal
    int red = (colorDecimal >> 16) & 0xFF;  // Desplaza 16 bits y máscara con 0xFF
    int green = (colorDecimal >> 8) & 0xFF;  // Desplaza 8 bits y máscara con 0xFF
    int blue = colorDecimal & 0xFF;  // Máscara con 0xFF para obtener el componente azul

    // Configurar el color de dibujo en SDL
    SDL_SetRenderDrawColor(renderer, red, green, blue, 255);  // El último valor (255) es para la opacidad

    // Dibujar el rectángulo (pixel) en el renderizador
    SDL_RenderFillRect(renderer, &pixelRect);
}

static void renderFramebuffer(SDL_Renderer *renderer) {
    Uint64 render_start_counter = SDL_GetPerformanceCounter();

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    for (int i = 0; i < FRAMEBUFFER_SIZE; ++i) {
        int color = colores_guardados[i];
        if (color == 0) {
            continue;
        }

        int x = i % GRID_WIDTH;
        int y = i / GRID_WIDTH;
        paintPixel(renderer, x, y, color);
    }

    SDL_RenderPresent(renderer);

    Uint64 render_end_counter = SDL_GetPerformanceCounter();
    double render_ms = ((double)(render_end_counter - render_start_counter) * 1000.0) / (double)SDL_GetPerformanceFrequency();
    statsRecordRender(render_ms);
}

static void maybeRenderFramebuffer(SDL_Renderer *renderer, bool force) {
    if (renderer == NULL || !framebuffer_dirty) {
        return;
    }

    Uint32 now = SDL_GetTicks();
    if (!force && render_interval_ms > 0 && (now - last_render_ticks) < render_interval_ms) {
        return;
    }

    renderFramebuffer(renderer);
    framebuffer_dirty = false;
    last_render_ticks = now;

    if (render_delay_ms > 0) {
        SDL_Delay((Uint32)render_delay_ms);
    }
}


void updateGraphics(SDL_Renderer *renderer, int x, int y, int color) {
    (void)renderer;
    (void)x;
    (void)y;
    (void)color;
    framebuffer_dirty = true;
}



void handleSDLEvents(bool *quit, DiccionarioData *diccionario_data, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, Coordenada *coordTable) {    SDL_Event e;


    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            *quit = true;
        } else if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_ESCAPE) { // Revisa si la tecla presionada es ESC
                *quit = true;

            } 
        }
    }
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
