#include "core.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <strings.h>

#define SNAPSHOT_VERSION 1u
#define SNAPSHOT_MAGIC_BYTES "RVSNAP1"
#define SNAPSHOT_MAGIC_SIZE 8u

typedef struct {
    char magic[SNAPSHOT_MAGIC_SIZE];
    uint32_t version;
    uint32_t data_entries;
    uint32_t sp_capacity;
    uint32_t color_capacity;
    uint32_t framebuffer_size;
    int32_t pc;
    int32_t create_data;
    int32_t sp_counter;
    int32_t sp_pointer;
    int32_t last_ra;
    int32_t neg_counter;
    int32_t saved_pc;
    int32_t saved_register_index;
    int32_t coord_x;
    int32_t coord_y;
    int32_t color_gp;
    int32_t pressed_key;
    int32_t key_status_address;
    int32_t bbman;
    uint32_t render_interval_ms;
    uint32_t last_render_ticks;
    uint32_t framebuffer_dirty;
} SnapshotHeader;

typedef struct {
    int32_t direccion;
    int32_t valor;
    int32_t linea;
} SnapshotDataEntry;

typedef struct {
    uint32_t pc;
    bool has_regs;
    uint32_t regs[32];
} DifftestStep;

typedef struct {
    DifftestStep *items;
    size_t count;
    size_t capacity;
} DifftestVector;

typedef struct {
    bool enabled;
    bool compare_registers;
    bool diverged;
    bool finalized;
    DifftestBackend backend;
    DifftestVector reference_steps;
    size_t next_step;
    FILE *local_trace_file;
} DifftestRuntime;

static DifftestRuntime g_difftest = {0};

static bool writeFully(FILE *file, const void *buffer, size_t size) {
    if (size == 0) {
        return true;
    }
    return fwrite(buffer, 1, size, file) == size;
}

static bool readFully(FILE *file, void *buffer, size_t size) {
    if (size == 0) {
        return true;
    }
    return fread(buffer, 1, size, file) == size;
}

static void captureRegisterFile(Diccionario_registros *registerTable, uint32_t out_regs[32]) {
    if (registerTable == NULL || out_regs == NULL) {
        return;
    }

    for (int i = 0; i < 32; ++i) {
        Estructura_register *reg = registerTable->direct[i];
        if (i == 0 || reg == NULL || reg->mnemonic == NULL || strcmp(reg->mnemonic, "zero") == 0) {
            out_regs[i] = 0;
            continue;
        }
        out_regs[i] = (uint32_t)(int32_t)reg->value;
    }
}

static void restoreRegisterFile(Diccionario_registros *registerTable, const uint32_t regs[32]) {
    if (registerTable == NULL || regs == NULL) {
        return;
    }

    for (int i = 0; i < 32; ++i) {
        Estructura_register *reg = registerTable->direct[i];
        if (reg == NULL) {
            continue;
        }

        if (i == 0 || reg->mnemonic == NULL || strcmp(reg->mnemonic, "zero") == 0) {
            reg->value = 0;
            continue;
        }

        reg->value = (int32_t)regs[i];
    }
}

static int findSavedRegisterIndex(Diccionario_registros *registerTable) {
    if (registerTable == NULL || saved_register == NULL) {
        return -1;
    }

    for (int i = 0; i < 32; ++i) {
        Estructura_register *reg = registerTable->direct[i];
        if (reg == NULL || reg->mnemonic == NULL) {
            continue;
        }

        if (saved_register == reg->mnemonic || strcmp(saved_register, reg->mnemonic) == 0) {
            return i;
        }
    }

    return -1;
}

static void clearDataTableEntries(DiccionarioData *table) {
    if (table == NULL || table->buckets == NULL) {
        return;
    }

    for (int bucket = 0; bucket < table->size; ++bucket) {
        NodeData *node = table->buckets[bucket];
        while (node != NULL) {
            NodeData *next = node->next;
            free(node);
            node = next;
        }
        table->buckets[bucket] = NULL;
    }
}

static bool appendDataEntry(DiccionarioData *table, int direccion, int valor, int linea) {
    if (table == NULL || table->buckets == NULL || table->size <= 0) {
        return false;
    }

    unsigned int index = hashData(direccion, table->size);
    if (index >= (unsigned int)table->size) {
        return false;
    }

    NodeData *node = (NodeData *)malloc(sizeof(NodeData));
    if (node == NULL) {
        return false;
    }

    node->acceso.direccion = direccion;
    node->acceso.valor = valor;
    node->acceso.linea = linea;
    node->next = NULL;

    if (table->buckets[index] == NULL) {
        table->buckets[index] = node;
        return true;
    }

    NodeData *tail = table->buckets[index];
    while (tail->next != NULL) {
        tail = tail->next;
    }
    tail->next = node;
    return true;
}

static bool countDataEntries(DiccionarioData *table, uint32_t *out_count) {
    if (table == NULL || out_count == NULL) {
        return false;
    }

    uint64_t count = 0;
    for (int bucket = 0; bucket < table->size; ++bucket) {
        for (NodeData *node = table->buckets[bucket]; node != NULL; node = node->next) {
            count++;
            if (count > UINT32_MAX) {
                return false;
            }
        }
    }

    *out_count = (uint32_t)count;
    return true;
}

bool saveEmulatorSnapshot(const char *path, Diccionario_registros *registerTable, DiccionarioData *dataTable) {
    if (path == NULL || registerTable == NULL || dataTable == NULL) {
        fprintf(stderr, "[snapshot] Parametros invalidos para guardar snapshot.\n");
        return false;
    }

    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        fprintf(stderr, "[snapshot] No se pudo abrir '%s' para escritura.\n", path);
        return false;
    }

    uint32_t data_entries = 0;
    if (!countDataEntries(dataTable, &data_entries)) {
        fprintf(stderr, "[snapshot] No se pudo contar el estado de memoria.\n");
        fclose(file);
        return false;
    }

    SnapshotHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, SNAPSHOT_MAGIC_BYTES, strlen(SNAPSHOT_MAGIC_BYTES));
    header.version = SNAPSHOT_VERSION;
    header.data_entries = data_entries;
    header.sp_capacity = SP_LIST_CAPACITY;
    header.color_capacity = COLOR_BUFFER_CAPACITY;
    header.framebuffer_size = FRAMEBUFFER_SIZE;
    header.pc = PC;
    header.create_data = create_data;
    header.sp_counter = sp_counter;
    header.sp_pointer = sp_pointer;
    header.last_ra = last_ra;
    header.neg_counter = neg_counter;
    header.saved_pc = saved_pc;
    header.saved_register_index = findSavedRegisterIndex(registerTable);
    header.coord_x = coord_x;
    header.coord_y = coord_y;
    header.color_gp = color_gp;
    header.pressed_key = pressed_key;
    header.key_status_address = KEY_STATUS_ADDRESS;
    header.bbman = bbman;
    header.render_interval_ms = render_interval_ms;
    header.last_render_ticks = last_render_ticks;
    header.framebuffer_dirty = framebuffer_dirty ? 1u : 0u;

    uint32_t registers[32] = {0};
    captureRegisterFile(registerTable, registers);

    if (!writeFully(file, &header, sizeof(header)) ||
        !writeFully(file, registers, sizeof(registers)) ||
        !writeFully(file, sp_list, sizeof(int) * SP_LIST_CAPACITY) ||
        !writeFully(file, colores_guardados, sizeof(int) * COLOR_BUFFER_CAPACITY)) {
        fprintf(stderr, "[snapshot] Error escribiendo datos base en '%s'.\n", path);
        fclose(file);
        return false;
    }

    for (int bucket = 0; bucket < dataTable->size; ++bucket) {
        for (NodeData *node = dataTable->buckets[bucket]; node != NULL; node = node->next) {
            SnapshotDataEntry entry;
            entry.direccion = node->acceso.direccion;
            entry.valor = node->acceso.valor;
            entry.linea = node->acceso.linea;
            if (!writeFully(file, &entry, sizeof(entry))) {
                fprintf(stderr, "[snapshot] Error escribiendo datos de memoria en '%s'.\n", path);
                fclose(file);
                return false;
            }
        }
    }

    fclose(file);
    fprintf(stdout, "[snapshot] Estado guardado en '%s'.\n", path);
    return true;
}

bool loadEmulatorSnapshot(const char *path, Diccionario_registros *registerTable, DiccionarioData *dataTable) {
    if (path == NULL || registerTable == NULL || dataTable == NULL) {
        fprintf(stderr, "[snapshot] Parametros invalidos para cargar snapshot.\n");
        return false;
    }

    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        fprintf(stderr, "[snapshot] No se pudo abrir '%s' para lectura.\n", path);
        return false;
    }

    SnapshotHeader header;
    if (!readFully(file, &header, sizeof(header))) {
        fprintf(stderr, "[snapshot] No se pudo leer cabecera de '%s'.\n", path);
        fclose(file);
        return false;
    }

    char expected_magic[SNAPSHOT_MAGIC_SIZE] = {0};
    memcpy(expected_magic, SNAPSHOT_MAGIC_BYTES, strlen(SNAPSHOT_MAGIC_BYTES));
    if (memcmp(header.magic, expected_magic, SNAPSHOT_MAGIC_SIZE) != 0) {
        fprintf(stderr, "[snapshot] Formato invalido (magic) en '%s'.\n", path);
        fclose(file);
        return false;
    }

    if (header.version != SNAPSHOT_VERSION) {
        fprintf(stderr, "[snapshot] Version de snapshot no soportada: %u.\n", header.version);
        fclose(file);
        return false;
    }

    if (header.sp_capacity != SP_LIST_CAPACITY ||
        header.color_capacity != COLOR_BUFFER_CAPACITY ||
        header.framebuffer_size != FRAMEBUFFER_SIZE) {
        fprintf(stderr, "[snapshot] Snapshot incompatible con esta build (capacidades distintas).\n");
        fclose(file);
        return false;
    }

    uint32_t registers[32];
    if (!readFully(file, registers, sizeof(registers)) ||
        !readFully(file, sp_list, sizeof(int) * SP_LIST_CAPACITY) ||
        !readFully(file, colores_guardados, sizeof(int) * COLOR_BUFFER_CAPACITY)) {
        fprintf(stderr, "[snapshot] Error leyendo estado base desde '%s'.\n", path);
        fclose(file);
        return false;
    }

    clearDataTableEntries(dataTable);
    for (uint32_t i = 0; i < header.data_entries; ++i) {
        SnapshotDataEntry entry;
        if (!readFully(file, &entry, sizeof(entry))) {
            fprintf(stderr, "[snapshot] Error leyendo memoria serializada en '%s'.\n", path);
            clearDataTableEntries(dataTable);
            fclose(file);
            return false;
        }
        if (!appendDataEntry(dataTable, entry.direccion, entry.valor, entry.linea)) {
            fprintf(stderr, "[snapshot] Error reconstruyendo memoria de snapshot.\n");
            clearDataTableEntries(dataTable);
            fclose(file);
            return false;
        }
    }

    restoreRegisterFile(registerTable, registers);

    PC = header.pc;
    create_data = header.create_data;
    sp_counter = header.sp_counter;
    sp_pointer = header.sp_pointer;
    last_ra = header.last_ra;
    neg_counter = header.neg_counter;
    saved_pc = header.saved_pc;
    coord_x = header.coord_x;
    coord_y = header.coord_y;
    color_gp = header.color_gp;
    pressed_key = header.pressed_key;
    KEY_STATUS_ADDRESS = header.key_status_address;
    bbman = header.bbman;
    render_interval_ms = header.render_interval_ms;
    last_render_ticks = header.last_render_ticks;
    framebuffer_dirty = header.framebuffer_dirty != 0u;

    saved_register = NULL;
    if (header.saved_register_index >= 0 && header.saved_register_index < 32) {
        Estructura_register *reg = registerTable->direct[header.saved_register_index];
        if (reg != NULL) {
            saved_register = reg->mnemonic;
        }
    }

    // Forzamos repaint al restaurar para que el estado visual refleje el snapshot.
    framebuffer_dirty = true;

    fclose(file);
    fprintf(stdout, "[snapshot] Estado cargado desde '%s'.\n", path);
    return true;
}

static void difftestVectorFree(DifftestVector *vector) {
    if (vector == NULL) {
        return;
    }
    free(vector->items);
    vector->items = NULL;
    vector->count = 0;
    vector->capacity = 0;
}

static bool difftestVectorPush(DifftestVector *vector, const DifftestStep *step) {
    if (vector == NULL || step == NULL) {
        return false;
    }

    if (vector->count == vector->capacity) {
        size_t next_capacity = (vector->capacity == 0) ? 1024 : vector->capacity * 2;
        DifftestStep *next_items = (DifftestStep *)realloc(vector->items, next_capacity * sizeof(DifftestStep));
        if (next_items == NULL) {
            return false;
        }
        vector->items = next_items;
        vector->capacity = next_capacity;
    }

    vector->items[vector->count] = *step;
    vector->count++;
    return true;
}

static char *trimLine(char *line) {
    if (line == NULL) {
        return NULL;
    }

    while (*line != '\0' && isspace((unsigned char)*line)) {
        line++;
    }

    size_t len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[len - 1] = '\0';
        len--;
    }

    return line;
}

static bool isHexString(const char *token) {
    if (token == NULL || *token == '\0') {
        return false;
    }
    for (const char *p = token; *p != '\0'; ++p) {
        if (!isxdigit((unsigned char)*p)) {
            return false;
        }
    }
    return true;
}

static bool parseNumericToken(const char *token, uint32_t *out_value) {
    if (token == NULL || out_value == NULL || *token == '\0') {
        return false;
    }

    errno = 0;
    char *end = NULL;

    if (strncasecmp(token, "0x", 2) == 0) {
        unsigned long long parsed = strtoull(token + 2, &end, 16);
        if (errno != 0 || end == token + 2 || *end != '\0') {
            return false;
        }
        *out_value = (uint32_t)parsed;
        return true;
    }

    if (token[0] == '-') {
        long long parsed = strtoll(token, &end, 10);
        if (errno != 0 || end == token || *end != '\0') {
            return false;
        }
        *out_value = (uint32_t)(int32_t)parsed;
        return true;
    }

    if (isHexString(token)) {
        size_t len = strlen(token);
        int base = (len >= 8 || (len > 1 && token[0] == '0')) ? 16 : 10;
        unsigned long long parsed = strtoull(token, &end, base);
        if (errno != 0 || end == token || *end != '\0') {
            return false;
        }
        *out_value = (uint32_t)parsed;
        return true;
    }

    unsigned long long parsed = strtoull(token, &end, 10);
    if (errno != 0 || end == token || *end != '\0') {
        return false;
    }
    *out_value = (uint32_t)parsed;
    return true;
}

static bool parseRegKey(const char *key, int *out_index) {
    if (key == NULL || out_index == NULL || key[0] != 'x') {
        return false;
    }

    char *end = NULL;
    long idx = strtol(key + 1, &end, 10);
    if (end == key + 1 || *end != '\0' || idx < 0 || idx > 31) {
        return false;
    }

    *out_index = (int)idx;
    return true;
}

static bool parseCanonicalTrace(const char *path, DifftestVector *out_steps) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    char line[4096];
    while (fgets(line, sizeof(line), file) != NULL) {
        char *trimmed = trimLine(line);
        if (trimmed == NULL || *trimmed == '\0' || *trimmed == '#') {
            continue;
        }

        DifftestStep step;
        memset(&step, 0, sizeof(step));
        bool has_pc = false;

        char *save_ptr = NULL;
        for (char *token = strtok_r(trimmed, " \t\r\n", &save_ptr);
             token != NULL;
             token = strtok_r(NULL, " \t\r\n", &save_ptr)) {
            char *equal_sign = strchr(token, '=');
            if (equal_sign == NULL) {
                continue;
            }

            *equal_sign = '\0';
            const char *key = token;
            const char *value = equal_sign + 1;

            if (strcmp(key, "pc") == 0) {
                uint32_t parsed_pc = 0;
                if (!parseNumericToken(value, &parsed_pc)) {
                    continue;
                }
                step.pc = parsed_pc;
                has_pc = true;
                continue;
            }

            int reg_index = -1;
            if (!parseRegKey(key, &reg_index)) {
                continue;
            }

            uint32_t parsed_reg = 0;
            if (!parseNumericToken(value, &parsed_reg)) {
                continue;
            }

            step.regs[reg_index] = parsed_reg;
            step.has_regs = true;
        }

        if (!has_pc) {
            continue;
        }

        if (!difftestVectorPush(out_steps, &step)) {
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}

static bool parseSpikePcFromLine(const char *line, uint32_t *out_pc) {
    if (line == NULL || out_pc == NULL) {
        return false;
    }

    const char *core = strstr(line, "core");
    if (core == NULL) {
        return false;
    }

    const char *colon = strchr(core, ':');
    if (colon == NULL) {
        return false;
    }

    const char *insn_start = strstr(colon, "(0x");
    if (insn_start == NULL) {
        return false;
    }

    const char *insn_end = strchr(insn_start, ')');
    if (insn_end == NULL) {
        return false;
    }

    const char *after = insn_end + 1;
    while (*after != '\0' && isspace((unsigned char)*after)) {
        after++;
    }

    // Filtra líneas de escritura de registro tipo "x10 0x...." en logs de commit.
    if (after[0] == 'x' && isdigit((unsigned char)after[1])) {
        return false;
    }

    const char *pc_hex = strstr(colon, "0x");
    if (pc_hex == NULL || pc_hex >= insn_start) {
        return false;
    }

    errno = 0;
    char *end = NULL;
    unsigned long long parsed = strtoull(pc_hex + 2, &end, 16);
    if (errno != 0 || end == pc_hex + 2) {
        return false;
    }

    *out_pc = (uint32_t)parsed;
    return true;
}

static bool parseSpikeTrace(const char *path, DifftestVector *out_steps) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    char line[4096];
    while (fgets(line, sizeof(line), file) != NULL) {
        uint32_t pc = 0;
        if (!parseSpikePcFromLine(line, &pc)) {
            continue;
        }

        DifftestStep step;
        memset(&step, 0, sizeof(step));
        step.pc = pc;

        if (!difftestVectorPush(out_steps, &step)) {
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}

static bool parseQemuPcLine(char *line, uint32_t *out_pc) {
    if (line == NULL || out_pc == NULL) {
        return false;
    }

    char *save_ptr = NULL;
    for (char *token = strtok_r(line, " \t\r\n", &save_ptr);
         token != NULL;
         token = strtok_r(NULL, " \t\r\n", &save_ptr)) {
        if (strcmp(token, "pc") == 0 || strcmp(token, "PC") == 0 || strcmp(token, "pc:") == 0) {
            char *value = strtok_r(NULL, " \t\r\n", &save_ptr);
            if (value == NULL) {
                return false;
            }
            return parseNumericToken(value, out_pc);
        }

        if (strncmp(token, "pc=", 3) == 0 || strncmp(token, "PC=", 3) == 0) {
            return parseNumericToken(token + 3, out_pc);
        }
    }

    return false;
}

static bool parseQemuRegistersLine(char *line, DifftestStep *step) {
    if (line == NULL || step == NULL) {
        return false;
    }

    bool seen_any = false;
    char *save_ptr = NULL;
    for (char *token = strtok_r(line, " \t\r\n", &save_ptr);
         token != NULL;
         token = strtok_r(NULL, " \t\r\n", &save_ptr)) {
        int reg_index = -1;

        if (token[0] == 'x') {
            char *slash = strchr(token, '/');
            if (slash != NULL) {
                *slash = '\0';
            }
            if (!parseRegKey(token, &reg_index)) {
                continue;
            }

            char *raw_value = strtok_r(NULL, " \t\r\n", &save_ptr);
            if (raw_value == NULL) {
                continue;
            }

            uint32_t parsed = 0;
            if (!parseNumericToken(raw_value, &parsed)) {
                continue;
            }

            step->regs[reg_index] = parsed;
            seen_any = true;
            continue;
        }

        char *equal_sign = strchr(token, '=');
        if (equal_sign == NULL) {
            continue;
        }

        *equal_sign = '\0';
        if (!parseRegKey(token, &reg_index)) {
            continue;
        }

        uint32_t parsed = 0;
        if (!parseNumericToken(equal_sign + 1, &parsed)) {
            continue;
        }

        step->regs[reg_index] = parsed;
        seen_any = true;
    }

    if (seen_any) {
        step->has_regs = true;
    }

    return seen_any;
}

static bool parseQemuTrace(const char *path, DifftestVector *out_steps) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    DifftestStep current_step;
    memset(&current_step, 0, sizeof(current_step));
    bool has_current = false;

    char line[4096];
    while (fgets(line, sizeof(line), file) != NULL) {
        char *trimmed = trimLine(line);
        if (trimmed == NULL || *trimmed == '\0') {
            continue;
        }

        uint32_t parsed_pc = 0;
        char pc_work[4096];
        strncpy(pc_work, trimmed, sizeof(pc_work) - 1);
        pc_work[sizeof(pc_work) - 1] = '\0';
        if (parseQemuPcLine(pc_work, &parsed_pc)) {
            if (has_current) {
                if (!difftestVectorPush(out_steps, &current_step)) {
                    fclose(file);
                    return false;
                }
            }

            memset(&current_step, 0, sizeof(current_step));
            current_step.pc = parsed_pc;
            has_current = true;
            continue;
        }

        if (!has_current) {
            continue;
        }

        char regs_work[4096];
        strncpy(regs_work, trimmed, sizeof(regs_work) - 1);
        regs_work[sizeof(regs_work) - 1] = '\0';
        parseQemuRegistersLine(regs_work, &current_step);
    }

    if (has_current) {
        if (!difftestVectorPush(out_steps, &current_step)) {
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}

bool parseDifftestBackend(const char *name, DifftestBackend *out_backend) {
    if (name == NULL || out_backend == NULL) {
        return false;
    }

    if (strcasecmp(name, "canonical") == 0 || strcasecmp(name, "trace") == 0) {
        *out_backend = DIFFTEST_BACKEND_CANONICAL;
        return true;
    }

    if (strcasecmp(name, "spike") == 0) {
        *out_backend = DIFFTEST_BACKEND_SPIKE;
        return true;
    }

    if (strcasecmp(name, "qemu") == 0) {
        *out_backend = DIFFTEST_BACKEND_QEMU;
        return true;
    }

    return false;
}

static const char *backendName(DifftestBackend backend) {
    switch (backend) {
        case DIFFTEST_BACKEND_CANONICAL:
            return "canonical";
        case DIFFTEST_BACKEND_SPIKE:
            return "spike";
        case DIFFTEST_BACKEND_QEMU:
            return "qemu";
        case DIFFTEST_BACKEND_NONE:
        default:
            return "none";
    }
}

static bool parseReferenceTrace(DifftestBackend backend, const char *path, DifftestVector *out_steps) {
    switch (backend) {
        case DIFFTEST_BACKEND_CANONICAL:
            return parseCanonicalTrace(path, out_steps);
        case DIFFTEST_BACKEND_SPIKE:
            return parseSpikeTrace(path, out_steps);
        case DIFFTEST_BACKEND_QEMU:
            return parseQemuTrace(path, out_steps);
        case DIFFTEST_BACKEND_NONE:
        default:
            return false;
    }
}

bool difftestInitialize(DifftestBackend backend, const char *reference_path, const char *local_trace_path, bool compare_registers) {
    difftestShutdown();

    if (backend == DIFFTEST_BACKEND_NONE) {
        return true;
    }

    if (reference_path == NULL) {
        fprintf(stderr, "[difftest] Falta --difftest-ref para backend '%s'.\n", backendName(backend));
        return false;
    }

    if (!parseReferenceTrace(backend, reference_path, &g_difftest.reference_steps)) {
        fprintf(stderr, "[difftest] No se pudo leer/parsear traza de referencia: '%s'.\n", reference_path);
        difftestShutdown();
        return false;
    }

    if (g_difftest.reference_steps.count == 0) {
        fprintf(stderr, "[difftest] La traza de referencia '%s' no contiene pasos.\n", reference_path);
        difftestShutdown();
        return false;
    }

    if (local_trace_path != NULL) {
        g_difftest.local_trace_file = fopen(local_trace_path, "w");
        if (g_difftest.local_trace_file == NULL) {
            fprintf(stderr, "[difftest] No se pudo abrir '%s' para volcar traza local.\n", local_trace_path);
            difftestShutdown();
            return false;
        }
    }

    g_difftest.enabled = true;
    g_difftest.compare_registers = compare_registers;
    g_difftest.diverged = false;
    g_difftest.finalized = false;
    g_difftest.backend = backend;
    g_difftest.next_step = 0;

    fprintf(stdout,
            "[difftest] Iniciado backend=%s pasos_ref=%zu compare_regs=%s.\n",
            backendName(backend),
            g_difftest.reference_steps.count,
            compare_registers ? "on" : "off");
    fflush(stdout);
    return true;
}

static void dumpLocalTraceStep(FILE *trace_file, uint64_t step_index, uint32_t pc, const uint32_t regs[32]) {
    if (trace_file == NULL) {
        return;
    }

    fprintf(trace_file, "step=%" PRIu64 " pc=0x%08" PRIX32, step_index, pc);
    for (int reg = 0; reg < 32; ++reg) {
        fprintf(trace_file, " x%d=0x%08" PRIX32, reg, regs[reg]);
    }
    fputc('\n', trace_file);
}

static void reportRegisterMismatch(uint64_t step_index, const DifftestStep *expected, const uint32_t actual[32]) {
    int mismatches = 0;
    for (int reg = 0; reg < 32; ++reg) {
        if (expected->regs[reg] == actual[reg]) {
            continue;
        }

        if (mismatches == 0) {
            fprintf(stderr, "[difftest] Divergencia en step=%" PRIu64 " (PC=0x%08" PRIX32 "):\n", step_index, expected->pc);
        }

        if (mismatches < 8) {
            fprintf(stderr,
                    "[difftest]   x%-2d esperado=0x%08" PRIX32 " actual=0x%08" PRIX32 "\n",
                    reg,
                    expected->regs[reg],
                    actual[reg]);
        }

        mismatches++;
    }

    if (mismatches > 8) {
        fprintf(stderr, "[difftest]   ... y %d registros mas con mismatch\n", mismatches - 8);
    }
}

bool difftestCheckBoundaryStep(uint64_t step_index, int pc, Diccionario_registros *registerTable) {
    if (!g_difftest.enabled) {
        return true;
    }

    uint32_t actual_regs[32] = {0};
    captureRegisterFile(registerTable, actual_regs);
    uint32_t actual_pc = (uint32_t)(int32_t)pc;

    dumpLocalTraceStep(g_difftest.local_trace_file, step_index, actual_pc, actual_regs);

    if (g_difftest.next_step >= g_difftest.reference_steps.count) {
        fprintf(stderr,
                "[difftest] Divergencia: el emulador ejecuto step=%" PRIu64
                " pero la referencia tiene solo %zu pasos.\n",
                step_index,
                g_difftest.reference_steps.count);
        g_difftest.diverged = true;
        return false;
    }

    const DifftestStep *expected = &g_difftest.reference_steps.items[g_difftest.next_step];
    if (expected->pc != actual_pc) {
        fprintf(stderr,
                "[difftest] Divergencia PC step=%" PRIu64 ": esperado=0x%08" PRIX32 " actual=0x%08" PRIX32 "\n",
                step_index,
                expected->pc,
                actual_pc);
        g_difftest.diverged = true;
        return false;
    }

    if (g_difftest.compare_registers && expected->has_regs) {
        bool mismatch = false;
        for (int reg = 0; reg < 32; ++reg) {
            if (expected->regs[reg] != actual_regs[reg]) {
                mismatch = true;
                break;
            }
        }

        if (mismatch) {
            reportRegisterMismatch(step_index, expected, actual_regs);
            g_difftest.diverged = true;
            return false;
        }
    }

    g_difftest.next_step++;
    return true;
}

void difftestFinalize(void) {
    if (!g_difftest.enabled || g_difftest.finalized) {
        return;
    }

    if (!g_difftest.diverged && g_difftest.next_step < g_difftest.reference_steps.count) {
        fprintf(stderr,
                "[difftest] Divergencia: emulador termino en step=%zu pero referencia tiene %zu pasos.\n",
                g_difftest.next_step,
                g_difftest.reference_steps.count);
        g_difftest.diverged = true;
    }

    if (!g_difftest.diverged) {
        fprintf(stdout,
                "[difftest] OK: %zu pasos comparados sin divergencias.\n",
                g_difftest.next_step);
    }

    if (g_difftest.local_trace_file != NULL) {
        fclose(g_difftest.local_trace_file);
        g_difftest.local_trace_file = NULL;
    }

    g_difftest.finalized = true;
}

bool difftestHasDiverged(void) {
    return g_difftest.enabled && g_difftest.diverged;
}

void difftestShutdown(void) {
    if (g_difftest.local_trace_file != NULL) {
        fclose(g_difftest.local_trace_file);
        g_difftest.local_trace_file = NULL;
    }

    difftestVectorFree(&g_difftest.reference_steps);
    memset(&g_difftest, 0, sizeof(g_difftest));
}
