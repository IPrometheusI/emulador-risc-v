#include "core.h"

enum {
    ELF_CLASS_32 = 1,
    ELF_CLASS_64 = 2,
    ELF_DATA_LITTLE_ENDIAN = 1,
    ELF_MACHINE_RISCV = 243,
    SHT_PROGBITS = 1,
    SHT_SYMTAB = 2,
    SHT_STRTAB = 3,
    SHT_NOBITS = 8,
    SHT_DYNSYM = 11,
    SHF_ALLOC = 0x2,
    SHF_EXECINSTR = 0x4,
    SHN_UNDEF = 0,
    STT_NOTYPE = 0,
    STT_OBJECT = 1,
    STT_FUNC = 2
};

#define SYMBOL_STORE_CAPACITY 8192
#define MAX_ELF_DATA_WORDS 131072
#define SYMBOL_NAME_MAX 96

typedef struct {
    uint32_t name_offset;
    uint32_t type;
    uint64_t flags;
    uint64_t address;
    uint64_t offset;
    uint64_t size;
    uint32_t link;
    uint64_t entry_size;
} ElfSection;

typedef struct {
    uint32_t address;
    unsigned char type;
    char name[SYMBOL_NAME_MAX];
} LoadedSymbol;

static LoadedSymbol loaded_symbols[SYMBOL_STORE_CAPACITY];
static int loaded_symbol_count = 0;

static void setError(char *buffer, size_t buffer_size, const char *fmt, ...) {
    if (buffer == NULL || buffer_size == 0) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, buffer_size, fmt, args);
    va_end(args);
}

static bool canReadRange(size_t total_size, uint64_t offset, uint64_t length) {
    if (offset > (uint64_t)total_size) {
        return false;
    }
    if (length > ((uint64_t)total_size - offset)) {
        return false;
    }
    return true;
}

static uint16_t readU16LE(const unsigned char *buffer, uint64_t offset) {
    return (uint16_t)((uint16_t)buffer[offset] | ((uint16_t)buffer[offset + 1] << 8));
}

static uint32_t readU32LE(const unsigned char *buffer, uint64_t offset) {
    return (uint32_t)((uint32_t)buffer[offset] |
                      ((uint32_t)buffer[offset + 1] << 8) |
                      ((uint32_t)buffer[offset + 2] << 16) |
                      ((uint32_t)buffer[offset + 3] << 24));
}

static uint64_t readU64LE(const unsigned char *buffer, uint64_t offset) {
    return (uint64_t)readU32LE(buffer, offset) | ((uint64_t)readU32LE(buffer, offset + 4) << 32);
}

static const char *readStringFromTable(const unsigned char *table, size_t table_size, uint32_t string_offset) {
    if (table == NULL || string_offset >= table_size) {
        return "";
    }

    const char *value = (const char *)(table + string_offset);
    size_t max_len = table_size - (size_t)string_offset;
    for (size_t i = 0; i < max_len; ++i) {
        if (value[i] == '\0') {
            return value;
        }
    }

    return "";
}

static void wordToBitString(uint32_t word, char output[MAX_LINE_LENGTH]) {
    for (int bit = 31; bit >= 0; --bit) {
        output[31 - bit] = ((word >> bit) & 1U) ? '1' : '0';
    }
    output[32] = '\0';
}

static void resetLoadedSymbols(void) {
    loaded_symbol_count = 0;
}

static void addLoadedSymbol(uint32_t address, unsigned char type, const char *name) {
    if (name == NULL || name[0] == '\0') {
        return;
    }
    if (name[0] == '.' || name[0] == '$') {
        return;
    }

    for (int i = 0; i < loaded_symbol_count; ++i) {
        if (loaded_symbols[i].address == address && strcmp(loaded_symbols[i].name, name) == 0) {
            return;
        }
    }

    if (loaded_symbol_count >= SYMBOL_STORE_CAPACITY) {
        return;
    }

    LoadedSymbol *entry = &loaded_symbols[loaded_symbol_count++];
    entry->address = address;
    entry->type = type;
    strncpy(entry->name, name, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';
}

static int compareLoadedSymbols(const void *lhs, const void *rhs) {
    const LoadedSymbol *left = (const LoadedSymbol *)lhs;
    const LoadedSymbol *right = (const LoadedSymbol *)rhs;
    if (left->address < right->address) {
        return -1;
    }
    if (left->address > right->address) {
        return 1;
    }
    return strcmp(left->name, right->name);
}

const char *lookupSymbolName(uint32_t address, uint32_t *symbol_base) {
    if (loaded_symbol_count <= 0) {
        return NULL;
    }

    int low = 0;
    int high = loaded_symbol_count - 1;
    int best = -1;

    while (low <= high) {
        int mid = low + ((high - low) / 2);
        if (loaded_symbols[mid].address <= address) {
            best = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }

    if (best < 0) {
        return NULL;
    }

    if (symbol_base != NULL) {
        *symbol_base = loaded_symbols[best].address;
    }
    return loaded_symbols[best].name;
}

void emitLoadedSymbols(void) {
    if (loaded_symbol_count <= 0) {
        return;
    }

    for (int i = 0; i < loaded_symbol_count; ++i) {
        const char *type_name = "LABEL";
        if (loaded_symbols[i].type == STT_FUNC) {
            type_name = "FUNC";
        } else if (loaded_symbols[i].type == STT_OBJECT) {
            type_name = "OBJ";
        }

        fprintf(stdout,
                "[symbol] addr=0x%08X type=%s name=%s\n",
                loaded_symbols[i].address,
                type_name,
                loaded_symbols[i].name);
    }
    fflush(stdout);
}

static bool parseSectionHeaders(const unsigned char *file_buffer,
                                size_t file_size,
                                bool is_elf64,
                                uint64_t section_table_offset,
                                uint16_t section_header_size,
                                uint16_t section_count,
                                ElfSection *sections) {
    uint64_t needed_header_size = is_elf64 ? 64ULL : 40ULL;
    if (section_header_size < needed_header_size) {
        return false;
    }

    for (uint16_t index = 0; index < section_count; ++index) {
        uint64_t current_offset = section_table_offset + ((uint64_t)index * section_header_size);
        if (!canReadRange(file_size, current_offset, section_header_size)) {
            return false;
        }

        const unsigned char *entry = file_buffer + current_offset;
        ElfSection *section = &sections[index];

        if (is_elf64) {
            section->name_offset = readU32LE(entry, 0);
            section->type = readU32LE(entry, 4);
            section->flags = readU64LE(entry, 8);
            section->address = readU64LE(entry, 16);
            section->offset = readU64LE(entry, 24);
            section->size = readU64LE(entry, 32);
            section->link = readU32LE(entry, 40);
            section->entry_size = readU64LE(entry, 56);
        } else {
            section->name_offset = readU32LE(entry, 0);
            section->type = readU32LE(entry, 4);
            section->flags = readU32LE(entry, 8);
            section->address = readU32LE(entry, 12);
            section->offset = readU32LE(entry, 16);
            section->size = readU32LE(entry, 20);
            section->link = readU32LE(entry, 24);
            section->entry_size = readU32LE(entry, 36);
        }

        if (section->type != SHT_NOBITS &&
            section->size > 0 &&
            !canReadRange(file_size, section->offset, section->size)) {
            return false;
        }
    }

    return true;
}

static void collectSymbols(const unsigned char *file_buffer,
                           size_t file_size,
                           bool is_elf64,
                           const ElfSection *sections,
                           uint16_t section_count) {
    (void)file_size;

    resetLoadedSymbols();
    for (uint16_t section_index = 0; section_index < section_count; ++section_index) {
        const ElfSection *section = &sections[section_index];
        if (section->type != SHT_SYMTAB && section->type != SHT_DYNSYM) {
            continue;
        }
        uint64_t entry_size = section->entry_size;
        if (entry_size == 0) {
            entry_size = is_elf64 ? 24ULL : 16ULL;
        }
        if (entry_size == 0 || section->size < entry_size) {
            continue;
        }
        if (section->link >= section_count) {
            continue;
        }

        const ElfSection *strtab = &sections[section->link];
        if (strtab->type != SHT_STRTAB || strtab->size == 0) {
            continue;
        }

        const unsigned char *strtab_data = file_buffer + strtab->offset;
        size_t strtab_size = (size_t)strtab->size;
        uint64_t symbol_count = section->size / entry_size;
        for (uint64_t symbol_index = 0; symbol_index < symbol_count; ++symbol_index) {
            uint64_t sym_offset = section->offset + (symbol_index * entry_size);
            const unsigned char *entry = file_buffer + sym_offset;
            uint32_t name_offset = 0;
            uint16_t section_ref = 0;
            uint64_t symbol_value = 0;
            unsigned char symbol_info = 0;

            if (is_elf64) {
                name_offset = readU32LE(entry, 0);
                symbol_info = entry[4];
                section_ref = readU16LE(entry, 6);
                symbol_value = readU64LE(entry, 8);
            } else {
                name_offset = readU32LE(entry, 0);
                symbol_value = readU32LE(entry, 4);
                symbol_info = entry[12];
                section_ref = readU16LE(entry, 14);
            }

            if (section_ref == SHN_UNDEF || symbol_value == 0) {
                continue;
            }

            unsigned char symbol_type = symbol_info & 0x0F;
            if (symbol_type != STT_FUNC && symbol_type != STT_NOTYPE && symbol_type != STT_OBJECT) {
                continue;
            }

            const char *symbol_name = readStringFromTable(strtab_data, strtab_size, name_offset);
            if (symbol_name[0] == '\0') {
                continue;
            }

            addLoadedSymbol((uint32_t)symbol_value, symbol_type, symbol_name);
        }
    }

    if (loaded_symbol_count > 1) {
        qsort(loaded_symbols, (size_t)loaded_symbol_count, sizeof(loaded_symbols[0]), compareLoadedSymbols);
    }
}

bool loadElfProgram(const char *elf_path,
                    char lineas[MAX_LINES][MAX_LINE_LENGTH],
                    int *out_num_lineas,
                    DiccionarioData *data_table,
                    char *error_buffer,
                    size_t error_buffer_size) {
    resetLoadedSymbols();
    if (out_num_lineas != NULL) {
        *out_num_lineas = 0;
    }
    if (elf_path == NULL || out_num_lineas == NULL || data_table == NULL) {
        setError(error_buffer, error_buffer_size, "Parametros invalidos para carga ELF.");
        return false;
    }

    FILE *file = fopen(elf_path, "rb");
    if (file == NULL) {
        setError(error_buffer, error_buffer_size, "No se pudo abrir ELF: %s", elf_path);
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        setError(error_buffer, error_buffer_size, "No se pudo medir el ELF.");
        return false;
    }

    long raw_size = ftell(file);
    if (raw_size <= 0) {
        fclose(file);
        setError(error_buffer, error_buffer_size, "ELF vacio o invalido.");
        return false;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        setError(error_buffer, error_buffer_size, "No se pudo reposicionar lectura del ELF.");
        return false;
    }

    size_t file_size = (size_t)raw_size;
    unsigned char *file_buffer = (unsigned char *)malloc(file_size);
    if (file_buffer == NULL) {
        fclose(file);
        setError(error_buffer, error_buffer_size, "Memoria insuficiente para leer ELF.");
        return false;
    }

    size_t bytes_read = fread(file_buffer, 1, file_size, file);
    fclose(file);
    if (bytes_read != file_size) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Lectura incompleta del ELF.");
        return false;
    }

    if (!canReadRange(file_size, 0, 64)) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "ELF demasiado corto.");
        return false;
    }

    if (file_buffer[0] != 0x7F || file_buffer[1] != 'E' || file_buffer[2] != 'L' || file_buffer[3] != 'F') {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Archivo no es ELF valido.");
        return false;
    }

    unsigned char elf_class = file_buffer[4];
    unsigned char elf_data_encoding = file_buffer[5];
    bool is_elf64 = (elf_class == ELF_CLASS_64);
    if (!(elf_class == ELF_CLASS_32 || elf_class == ELF_CLASS_64)) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Clase ELF no soportada: %u", elf_class);
        return false;
    }
    if (elf_data_encoding != ELF_DATA_LITTLE_ENDIAN) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Solo ELF little-endian esta soportado.");
        return false;
    }

    uint16_t machine = readU16LE(file_buffer, 18);
    if (machine != ELF_MACHINE_RISCV) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "ELF no es RISC-V (e_machine=%u).", machine);
        return false;
    }

    uint64_t entry_point = is_elf64 ? readU64LE(file_buffer, 24) : readU32LE(file_buffer, 24);
    uint64_t section_table_offset = is_elf64 ? readU64LE(file_buffer, 40) : readU32LE(file_buffer, 32);
    uint16_t section_header_size = is_elf64 ? readU16LE(file_buffer, 58) : readU16LE(file_buffer, 46);
    uint16_t section_count = is_elf64 ? readU16LE(file_buffer, 60) : readU16LE(file_buffer, 48);
    uint16_t section_name_index = is_elf64 ? readU16LE(file_buffer, 62) : readU16LE(file_buffer, 50);

    if (section_count == 0 || section_header_size == 0) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "ELF sin tabla de secciones utilizable.");
        return false;
    }
    if (section_name_index >= section_count) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Indice de nombres de seccion invalido.");
        return false;
    }

    ElfSection *sections = (ElfSection *)calloc(section_count, sizeof(ElfSection));
    if (sections == NULL) {
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Memoria insuficiente para secciones ELF.");
        return false;
    }

    if (!parseSectionHeaders(file_buffer,
                             file_size,
                             is_elf64,
                             section_table_offset,
                             section_header_size,
                             section_count,
                             sections)) {
        free(sections);
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "Tabla de secciones ELF invalida.");
        return false;
    }

    const ElfSection *section_name_table = &sections[section_name_index];
    if (section_name_table->type != SHT_STRTAB || section_name_table->size == 0) {
        free(sections);
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "ELF sin tabla de nombres de seccion valida.");
        return false;
    }
    const unsigned char *section_names = file_buffer + section_name_table->offset;
    size_t section_names_size = (size_t)section_name_table->size;

    uint64_t text_base = UINT64_MAX;
    uint64_t text_limit = 0;
    for (uint16_t i = 0; i < section_count; ++i) {
        const ElfSection *section = &sections[i];
        if ((section->flags & SHF_ALLOC) == 0 || (section->flags & SHF_EXECINSTR) == 0) {
            continue;
        }
        if (section->type != SHT_PROGBITS || section->size == 0) {
            continue;
        }

        if (section->address < text_base) {
            text_base = section->address;
        }
        if ((section->address + section->size) > text_limit) {
            text_limit = section->address + section->size;
        }
    }

    if (text_base == UINT64_MAX || text_limit <= text_base) {
        free(sections);
        free(file_buffer);
        setError(error_buffer, error_buffer_size, "ELF sin secciones ejecutables cargables.");
        return false;
    }

    uint64_t text_base_aligned = text_base & ~0x3ULL;
    uint64_t text_limit_aligned = (text_limit + 3ULL) & ~0x3ULL;
    uint64_t text_words = (text_limit_aligned - text_base_aligned) / 4ULL;
    if (text_words == 0 || text_words > MAX_LINES) {
        free(sections);
        free(file_buffer);
        setError(error_buffer,
                 error_buffer_size,
                 "Tamano .text no soportado: %llu instrucciones (max %d).",
                 (unsigned long long)text_words,
                 MAX_LINES);
        return false;
    }

    const char *nop_instruction = "00000000000000000000000000010011";
    for (uint64_t i = 0; i < text_words; ++i) {
        strncpy(lineas[i], nop_instruction, MAX_LINE_LENGTH - 1);
        lineas[i][MAX_LINE_LENGTH - 1] = '\0';
    }

    for (uint16_t i = 0; i < section_count; ++i) {
        const ElfSection *section = &sections[i];
        if ((section->flags & SHF_ALLOC) == 0 || (section->flags & SHF_EXECINSTR) == 0) {
            continue;
        }
        if (section->type != SHT_PROGBITS || section->size == 0) {
            continue;
        }

        const unsigned char *section_bytes = file_buffer + section->offset;
        for (uint64_t offset = 0; offset < section->size; offset += 4ULL) {
            uint32_t word = 0;
            for (uint64_t byte_index = 0; byte_index < 4ULL; ++byte_index) {
                uint64_t absolute = offset + byte_index;
                if (absolute >= section->size) {
                    break;
                }
                word |= ((uint32_t)section_bytes[absolute]) << (8U * (uint32_t)byte_index);
            }

            uint64_t instruction_address = section->address + offset;
            uint64_t line_index = (instruction_address - text_base_aligned) / 4ULL;
            if (line_index >= text_words) {
                continue;
            }
            wordToBitString(word, lineas[line_index]);
        }
    }

    collectSymbols(file_buffer, file_size, is_elf64, sections, section_count);

    uint32_t data_min = UINT32_MAX;
    uint32_t data_max = 0;
    bool has_data = false;
    size_t data_words_loaded = 0;
    bool data_truncated = false;
    for (uint16_t i = 0; i < section_count; ++i) {
        const ElfSection *section = &sections[i];
        if ((section->flags & SHF_ALLOC) == 0 || (section->flags & SHF_EXECINSTR) != 0) {
            continue;
        }
        if ((section->type != SHT_PROGBITS && section->type != SHT_NOBITS) || section->size == 0) {
            continue;
        }

        const char *section_name = readStringFromTable(section_names, section_names_size, section->name_offset);
        if (section_name[0] == '\0') {
            section_name = "<unnamed>";
        }
        bool is_bss = (section->type == SHT_NOBITS);
        uint64_t word_count = (section->size + 3ULL) / 4ULL;

        for (uint64_t word_index = 0; word_index < word_count; ++word_index) {
            if (data_words_loaded >= MAX_ELF_DATA_WORDS) {
                data_truncated = true;
                break;
            }

            uint32_t word = 0;
            if (!is_bss) {
                const unsigned char *section_bytes = file_buffer + section->offset;
                uint64_t byte_offset = word_index * 4ULL;
                for (uint64_t byte_index = 0; byte_index < 4ULL; ++byte_index) {
                    uint64_t absolute = byte_offset + byte_index;
                    if (absolute >= section->size) {
                        break;
                    }
                    word |= ((uint32_t)section_bytes[absolute]) << (8U * (uint32_t)byte_index);
                }
            }

            uint64_t address_64 = section->address + (word_index * 4ULL);
            if (address_64 > UINT32_MAX) {
                continue;
            }

            uint32_t address = (uint32_t)address_64;
            insert_data(data_table, (int)address, (int)(int32_t)word, 0);
            data_words_loaded++;
            if (!has_data) {
                data_min = address;
                data_max = address + 4U;
                has_data = true;
            } else {
                if (address < data_min) {
                    data_min = address;
                }
                if ((address + 4U) > data_max) {
                    data_max = address + 4U;
                }
            }
        }

        if (data_truncated) {
            fprintf(stderr,
                    "Se truncaron datos ELF despues de %zu palabras al cargar seccion %s.\n",
                    data_words_loaded,
                    section_name);
            break;
        }
    }

    if (!has_data) {
        data_min = DEFAULT_DATA_INIT_DIR;
        data_max = DEFAULT_DATA_INIT_DIR;
    }

    uint32_t normalized_entry = (uint32_t)entry_point;
    if (normalized_entry < text_base_aligned || normalized_entry >= text_limit_aligned) {
        normalized_entry = (uint32_t)text_base_aligned;
    }

    setProgramLayout((int)text_base_aligned,
                     (int)text_limit_aligned,
                     (int)data_min,
                     (int)data_max,
                     (int)normalized_entry);

    *out_num_lineas = (int)text_words;
    free(sections);
    free(file_buffer);
    return true;
}
