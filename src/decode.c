#include "core.h"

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
    unsigned char c;
    while ((c = (unsigned char)*identificador_binario++) != '\0')
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return (unsigned int)(hash % (unsigned long)(unsigned int)tableSize);
}
// Crear una tabla hash
Diccionario_registros *createHashTable_register(int size) {
    Diccionario_registros *table = (Diccionario_registros *)malloc(sizeof(Diccionario_registros));
    table->size = size;
    table->buckets = (NodeRegister **)malloc(sizeof(NodeRegister *) * (size_t)size);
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
    unsigned char c;
    while ((c = (unsigned char)*opcode++) != '\0')
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    return (unsigned int)(hash % (unsigned long)(unsigned int)tableSize);
}

// Crear una tabla hash para instrucciones
InstructionDiccionario *createInstructionTable(int size) {
    InstructionDiccionario *table = (InstructionDiccionario *)malloc(sizeof(InstructionDiccionario));
    table->size = size;
    table->buckets = (InstructionNode **)malloc(sizeof(InstructionNode *) * (size_t)size);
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

void instruction_r(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, char *nemonico){
    char rs2[6];
    char rs1[6];
    char rd[6];
    

    //xor, sll
    strncpy(rs2, lineas[numero_linea] + 7, 5);
    rs2[5] = '\0';
    strncpy(rs1, lineas[numero_linea] + 12, 5);
    rs1[5] = '\0';
    strncpy(rd, lineas[numero_linea] + 20, 5);
    rd[5] = '\0';
    

    if (strcmp(nemonico, "xor") == 0){
        xor(lineas, numero_linea, registerTable, rs2, rs1, rd);
        PC = PC + 4;
    }

    else if (strcmp(nemonico, "sll") == 0){
        sll(lineas, numero_linea, registerTable, rs2, rs1, rd);
        PC = PC + 4;

    }

    else {
        PC = PC + 4;
    }


}

void instruction_i(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario_registros *registerTable, char *nemonico, DiccionarioData *dataTable){
    char rs1[6];
    char imm[13];
    char rd[6];

    
        
        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(imm, lineas[numero_linea] + 0, 12);
        imm[12] = '\0';
        
        strncpy(rs1, lineas[numero_linea] + 12, 5);
        rs1[5] = '\0';
        
        strncpy(rd, lineas[numero_linea] + 20, 5);
        rd[5] = '\0';
        
        imm[12] = '\0';  // Asegura el carácter nulo al final
                
        
        int immediate = (int)strtol(imm, NULL, 2);
        if (imm[0] == '1') {
            immediate -= (1 << 12);  // Extiende el signo a 12 bits
        }

        if (strcmp(nemonico, "xori") == 0){
            xori(lineas, numero_linea, registerTable, rs1, rd, immediate);
            PC = PC + 4;

        }

        else if(strcmp(nemonico, "addi") == 0){
            addi(lineas, numero_linea, registerTable, rs1, rd, immediate);
            PC = PC + 4;

        }


        else if(strcmp(nemonico, "lw") == 0){
            lw(lineas, numero_linea, registerTable, rs1, rd, immediate, dataTable);
            PC = PC + 4;

        }

        else if(strcmp(nemonico, "jalr") == 0){
            jalr(lineas, numero_linea, registerTable, rs1, rd, immediate);

        }

        else if (strcmp(nemonico,"slli") == 0){
            slli(lineas, numero_linea, registerTable, rs1, rd, immediate);
            PC = PC + 4;

        }

        else {
            PC = PC + 4;
        }
        
        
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
        int immediate = (int)strtol(imm, NULL, 2);

     // Verificar y extender el signo si es necesario
        if (imm[0] == '1') {
            immediate -= (1 << 12);  // Extiende el signo a 20 bits
        }



        if (strcmp(nemonico,"sw") == 0){
            sw(lineas, numero_linea, registerTable, rs1, rs2, immediate, dataTable);
                    PC = PC + 4;

        }

        else {
            PC = PC + 4;
        }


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
        

        int immediate = (int)strtol(imm, NULL, 2);  // Convierte de binario a decimal

        // Extensión de signo para un número binario de 12 bits
        if (imm[0] == '1') {
            immediate -= (1 << 12);  // Ajuste para extensión de signo negativo
            immediate-=1;
        }


        if (strcmp(nemonico, "beq") == 0){
            branch_taken = beq(lineas, numero_linea, registerTable, rs1, rs2, immediate);

        }

        else if (strcmp(nemonico, "bge") == 0){
            branch_taken = bge(lineas, numero_linea, registerTable, rs1, rs2, immediate);

        }

        else if (strcmp(nemonico, "blt") == 0){
            branch_taken = blt(lineas, numero_linea, registerTable, rs1, rs2, immediate);
            
        }

        else if (strcmp(nemonico, "bne") == 0){
            branch_taken = bne(lineas, numero_linea, registerTable, rs1, rs2, immediate);
            
        }

        else if (strcmp(nemonico, "bltu") == 0){
            bltu(lineas, numero_linea, registerTable, rs1, rs2, immediate);
            branch_taken = (PC != (text_base_addr + ((numero_linea + 1) * 4)));
        }

        else if (strcmp(nemonico, "bgeu") == 0){
            bgeu(lineas, numero_linea, registerTable, rs1, rs2, immediate);
            branch_taken = (PC != (text_base_addr + ((numero_linea + 1) * 4)));
        }

        else {
            printf("Mnemónico no reconocido: '%s'\n", nemonico);  // Diagnóstico para mnemónicos no reconocidos
            PC = PC + 4;

        }

        statsRecordBranch(branch_taken);

    
}
