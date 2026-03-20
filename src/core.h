#ifndef CORE_H
#define CORE_H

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
#include <math.h>

#define GRID_WIDTH 64
#define GRID_HEIGHT 32
#define CELL_SIZE 20
#define WIDTH_MATRIX 64
#define HEIGHT_MATRIX 32
#define FRAMEBUFFER_SIZE (GRID_WIDTH * GRID_HEIGHT)

#define SCREEN_WIDTH 64
#define SCREEN_HEIGHT 32
#define STACK_ADDRESS_TOP 0x7FFFFFF0U

#define MAX_LINE_LENGTH 100
#define MAX_LINES 10000
#define DEFAULT_TEXT_INIT 4194304

#define MAX_DATA_LENGTH 100
#define MAX_DATA 10000
#define DEFAULT_DATA_INIT_DIR 268500992

#define text_init DEFAULT_TEXT_INIT
#define data_init_dir DEFAULT_DATA_INIT_DIR

#define OPCODE_FUNC3_LENGTH 11
#define MMIO_KEYBOARD_BASE (-65536)
#define MMIO_KEYBOARD_STATUS_OFFSET 0
#define MMIO_KEYBOARD_DATA_OFFSET 4
#define MMIO_FRAMEBUFFER_BASE 0
#define MMIO_FRAMEBUFFER_SIZE FRAMEBUFFER_SIZE
#define COLOR_BUFFER_CAPACITY 5000

typedef enum {
    DIFFTEST_BACKEND_NONE = 0,
    DIFFTEST_BACKEND_CANONICAL = 1,
    DIFFTEST_BACKEND_SPIKE = 2,
    DIFFTEST_BACKEND_QEMU = 3
} DifftestBackend;

extern const int AMPLITUDE;
extern const int FREQUENCY;

#define STACK_SIZE 100
extern int sp_counter;

extern int bbman;
extern const char *selected_text_file;
extern const char *selected_data_file;
extern int render_delay_ms;
extern bool trace_enabled;
extern bool stats_enabled;
extern bool edu_pipeline_enabled;
extern long max_instructions;
extern bool riscv_test_mode;
extern int riscv_test_result;
extern Uint32 render_interval_ms;
extern Uint32 last_render_ticks;
extern bool framebuffer_dirty;

extern int PC;
extern int create_data;
extern int text_base_addr;
extern int text_entry_addr;
extern int data_base_addr;
extern int data_limit_addr;
extern int heap_base_addr;
extern int heap_limit_addr;
extern bool stack_overflow_detected;
extern bool emulator_halt_requested;

#define DEBUG_ADDRESS_CAPACITY 128
extern int debug_breakpoints[DEBUG_ADDRESS_CAPACITY];
extern int debug_breakpoint_count;
extern int debug_watchpoints[DEBUG_ADDRESS_CAPACITY];
extern int debug_watchpoint_count;
extern bool debug_diff_enabled;
extern bool debug_dump_registers;
extern bool debug_halt_on_breakpoint;
extern bool debug_halt_on_watchpoint;

extern SDL_Window *window;
extern SDL_Renderer *renderer;

extern int size_coord;
extern int saved_pc;
extern char *saved_register;
extern int coord_x;
extern int coord_y;
extern int color_gp;

extern int pressed_key;
extern int KEY_STATUS_ADDRESS;

typedef struct MMIODevice MMIODevice;
typedef struct MMIOBus MMIOBus;

#define SP_LIST_CAPACITY 65536
extern int sp_list[SP_LIST_CAPACITY];
extern int sp_pointer;
extern int last_ra;
extern int neg_counter;

extern int colores_guardados[COLOR_BUFFER_CAPACITY];

typedef struct {
    int x;
    int y;
} Coordenada;

// Estructura para mantener el mnemónico y el entero.
typedef struct {
    char *mnemonic;
    int value;
} Estructura_register;

// Estructura para el par clave-valor
typedef struct {
    char *identificador_binario;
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

// Estructura para mantener el mnemónico y el tipo de instrucción.
typedef struct {
    char *instrMnemonic;
    char *instrType;
} InstructionData;

// Estructura para el par clave-valor
typedef struct {
    char *opcode;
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

// Estructura para el par clave-valor
typedef struct {
    int direccion;
    int valor;
    int linea;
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

typedef bool (*MMIOReadHandler)(MMIODevice *device, int address, int *out_value);
typedef bool (*MMIOWriteHandler)(MMIODevice *device, int address, int value);
typedef void (*MMIODestroyHandler)(MMIODevice *device);

struct MMIODevice {
    const char *name;
    int base_address;
    int size;
    void *context;
    MMIOReadHandler read;
    MMIOWriteHandler write;
    MMIODestroyHandler destroy;
};

extern MMIOBus *mmio_bus;

int tracePrintf(const char *fmt, ...);
#define printf(...) tracePrintf(__VA_ARGS__)

void statsInit(bool enabled, int num_lines, SDL_Window *window);
void statsShutdown(void);
void statsRecordInstruction(int line_index);
void statsRecordDecodedInstruction(const char *line_bits);
void statsRecordBranch(bool taken);
void statsRecordRender(double render_ms);
void statsRecordStackPointer(int current_sp_counter);
void statsRecordStackAccess(bool is_write, int stack_index);
void statsMaybeReport(bool force);
void statsPushCallFrame(int call_pc, int target_pc, int return_pc);
void statsPopCallFrame(int return_target_pc);

bool parseDifftestBackend(const char *name, DifftestBackend *out_backend);
bool difftestInitialize(DifftestBackend backend, const char *reference_path, const char *local_trace_path, bool compare_registers);
bool difftestCheckBoundaryStep(uint64_t step_index, int pc, Diccionario_registros *registerTable);
void difftestFinalize(void);
void difftestShutdown(void);
bool difftestHasDiverged(void);

bool saveEmulatorSnapshot(const char *path, Diccionario_registros *registerTable, DiccionarioData *dataTable);
bool loadEmulatorSnapshot(const char *path, Diccionario_registros *registerTable, DiccionarioData *dataTable);

// decode.c
unsigned int hashRegister(char *identificador_binario, int tableSize);
Diccionario_registros *createHashTable_register(int size);
void insert_register(Diccionario_registros *table, char *identificador_binario, char *mnemonic, int value);
Estructura_register *find_register(Diccionario_registros *table, char *identificador_binario);
void freeHashTable_register(Diccionario_registros *table);
void fillRegisterTable(Diccionario_registros *table);

unsigned int hashInstruction(char *opcode, int tableSize);
InstructionDiccionario *createInstructionTable(int size);
void insertInstruction(InstructionDiccionario *table, char *opcode, char *mnemonic, char *type);
InstructionData *findInstruction(InstructionDiccionario *table, char *opcode);
void freeInstructionTable(InstructionDiccionario *table);
void fillInstructionTable(InstructionDiccionario *table);

void instruction_r(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *registerTable, char *nemonico);
void instruction_i(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *registerTable, char *nemonico, DiccionarioData *dataTable);
void instruction_s(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *registerTable, char *nemonico, DiccionarioData *dataTable);
void instruction_sb(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *registerTable, char *nemonico);

// memory.c
Coordenada *crearDiccionarioCoordenadas(int size);
void liberarDiccionarioCoordenadas(Coordenada *diccionario);

unsigned int hashData(int direccion, int tableSize);
DiccionarioData *createHashTable_data(int size);
void insert_data(DiccionarioData *table, int direccion, int valor, int source_line);
estructura_data *find_data(DiccionarioData *table, int direccion);
void freeHashTable_data(DiccionarioData *table);
int leerData(char data[MAX_DATA][MAX_DATA_LENGTH]);
int leerArchivo(char lineas[MAX_LINES][MAX_LINE_LENGTH]);
bool loadElfProgram(const char *elf_path,
                    char lineas[MAX_LINES][MAX_LINE_LENGTH],
                    int *out_num_lineas,
                    DiccionarioData *data_table,
                    char *error_buffer,
                    size_t error_buffer_size);
void resetProgramMetadata(void);
void setProgramLayout(int text_base, int text_limit, int data_base, int data_limit, int entry_point);
const char *lookupSymbolName(uint32_t address, uint32_t *symbol_base);
void emitLoadedSymbols(void);

// mmio.c
MMIOBus *mmioCreateBus(void);
void mmioDestroyBus(MMIOBus *bus);
MMIODevice *mmioCreateDevice(const char *name, int base_address, int size, void *context, MMIOReadHandler read_handler, MMIOWriteHandler write_handler, MMIODestroyHandler destroy_handler);
bool mmioRegisterDevice(MMIOBus *bus, MMIODevice *device);
bool mmioRead32(MMIOBus *bus, int address, int *out_value);
bool mmioWrite32(MMIOBus *bus, int address, int value);
MMIODevice *mmioCreateKeyboardDevice(int base_address);
MMIODevice *mmioCreateFramebufferDevice(int base_address, int *framebuffer, int framebuffer_size);
bool mmioKeyboardSetState(MMIOBus *bus, int base_address, int pressed_key_value, int key_status_value);

// io_sdl.c
int initSDL(SDL_Window **out_window, SDL_Renderer **out_renderer);
void paintPixel(SDL_Renderer *render_ctx, int x, int y, int colorDecimal);
void maybeRenderFramebuffer(SDL_Renderer *render_ctx, bool force);
void updateGraphics(SDL_Renderer *render_ctx, int x, int y, int color);
void handleSDLEvents(bool *should_quit, DiccionarioData *diccionario_data, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, Coordenada *coordTable);

// cpu.c
void add(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, Coordenada *coordTable);
void sub(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table);
void jal(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table);
void lui(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table);
void auipc(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table);
bool beq(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
bool bge(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
bool blt(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
bool bne(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
void bltu(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
void bgeu(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value);
void audio_callback(void *userdata, Uint8 *stream, int len);
void ecall(Diccionario_registros *table);
void addi(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rd, int imm_value);
void lw(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rd, int imm_value, DiccionarioData *table_data);
void sw(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rs2, int imm_value, DiccionarioData *table_data);
void sll(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs2, char *rs1, char *rd);
void xor(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs2, char *rs1, char *rd);
void xori(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rd, int imm_value);
void jalr(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rd, int imm_value);
void slli(char lineas[MAX_LINES][MAX_LINE_LENGTH], int line_index, Diccionario_registros *table, char *rs1, char *rd, int imm_value);
void preciseDelay(float milliseconds);
void validator(char lineas[MAX_LINES][MAX_LINE_LENGTH], int num_lineas, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, DiccionarioData *dataTable, Coordenada *coordTable, bool *should_quit);

#endif
