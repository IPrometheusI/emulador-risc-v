

#include <stdio.h>
#include <stdlib.h>
#include <SDL.h>	//SDL version 2.0
#include <string.h>
#include <limits.h>


#define SCREEN_WIDTH 512	//window height
#define SCREEN_HEIGHT 256	//window width

#define MAX_LINE_LENGTH 100
#define MAX_LINES 10000


#define OPCODE_FUNC3_LENGTH 11  // 7 bits de opcode + 3 bits de func3 + 1 para el carácter nulo
int R = 0;
int I = 0;
int S = 0;
int SB = 0;
int U = 0;
int UJ = 0;


int activate_jal = 0;
int activate_lui = 0;
int activate_auipc = 0;

//int PC = 4194304;
int PC = 0;





int numero_linea;
//······························Creacion del banco de registros······································



// Estructura para mantener el mnemónico y el entero.
typedef struct {
    char *mnemonic;
    int value;
} Data;

// Estructura para el par clave-valor
typedef struct {
    char *identificador_binario; // Usamos una cadena como clave binaria
    Data data;
} KeyValuePair;

// Nodo de la lista enlazada para manejar colisiones
typedef struct Node {
    KeyValuePair pair;
    struct Node *next;
} Node;

// Estructura de la tabla hash
typedef struct {
    Node **buckets;
    int size;
} Diccionario;

// Función de hash simple basada en la suma de caracteres de la cadena clave
unsigned int hash(char *identificador_binario, int tableSize) {
    unsigned long hash = 5381;
    int c;
    while ((c = *identificador_binario++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    return hash % tableSize;
}

// Crear una tabla hash
Diccionario *createHashTable(int size) {
    Diccionario *table = (Diccionario *)malloc(sizeof(Diccionario));
    table->size = size;
    table->buckets = (Node **)malloc(sizeof(Node *) * size);
    for (int i = 0; i < size; i++) {
        table->buckets[i] = NULL;
    }
    return table;
}

// Insertar un nuevo nodo en la tabla hash
void insert(Diccionario *table, char *identificador_binario, char *mnemonic, int value) {
    unsigned int index = hash(identificador_binario, table->size);
    Node *newNode = (Node *)malloc(sizeof(Node));
    newNode->pair.identificador_binario = strdup(identificador_binario);
    newNode->pair.data.mnemonic = strdup(mnemonic);
    newNode->pair.data.value = value;
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;
}

// Buscar un nodo en la tabla hash
Data *find(Diccionario *table, char *identificador_binario) {
    unsigned int index = hash(identificador_binario, table->size);
    Node *node = table->buckets[index];
    while (node) {
        if (strcmp(node->pair.identificador_binario, identificador_binario) == 0) {
            return &node->pair.data;
        }
        node = node->next;
    }
    return NULL;  // Indica que no se encontró la clave
}

// Liberar memoria de la tabla hash
void freeHashTable(Diccionario *table) {
    for (int i = 0; i < table->size; i++) {
        Node *node = table->buckets[i];
        while (node) {
            Node *temp = node;
            node = node->next;
            free(temp->pair.identificador_binario);
            free(temp->pair.data.mnemonic);
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}


void fillRegisterTable(Diccionario *table) {
    insert(table, "00000", "zero", 0);
    insert(table, "00001", "ra", 0);
    insert(table, "00010", "sp", 0);
    insert(table, "00011", "gp", 0);
    insert(table, "00100", "tp", 0);
    insert(table, "00101", "t0", 0);
    insert(table, "00110", "t1", 0);
    insert(table, "00111", "t2", 0);
    insert(table, "01000", "s0/fp", 0);
    insert(table, "01001", "s1", 0);
    insert(table, "01010", "a0", 0);
    insert(table, "01011", "a1", 0);
    insert(table, "01100", "a2", 0);
    insert(table, "01101", "a3", 0);
    insert(table, "01110", "a4", 0);
    insert(table, "01111", "a5", 0);
    insert(table, "10000", "a6", 0);
    insert(table, "10001", "a7", 0);
    insert(table, "10010", "s2", 0);
    insert(table, "10011", "s3", 0);
    insert(table, "10100", "s4", 0);
    insert(table, "10101", "s5", 0);
    insert(table, "10110", "s6", 0);
    insert(table, "10111", "s7", 0);
    insert(table, "11000", "s8", 0);
    insert(table, "11001", "s9", 0);
    insert(table, "11010", "s10", 0);
    insert(table, "11011", "s11", 0);
    insert(table, "11100", "t3", 0);
    insert(table, "11101", "t4", 0);
    insert(table, "11110", "t5", 0);
    insert(table, "11111", "t6", 0);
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
} InstructionDiccionario;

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
    return table;
}

// Insertar un nuevo nodo en la tabla hash de instrucciones
void insertInstruction(InstructionDiccionario *table, char *opcode, char *mnemonic, char *type) {
    unsigned int index = hashInstruction(opcode, table->size);
    InstructionNode *newNode = (InstructionNode *)malloc(sizeof(InstructionNode));
    newNode->pair.opcode = strdup(opcode);
    newNode->pair.instruction.instrMnemonic = strdup(mnemonic);
    newNode->pair.instruction.instrType = strdup(type);
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;
}

// Buscar un nodo en la tabla hash de instrucciones
InstructionData *findInstruction(InstructionDiccionario *table, char *opcode) {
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
    insertInstruction(table, "1100011000", "beq", "B");
    insertInstruction(table, "1100011001", "bne", "B");
    insertInstruction(table, "1100011100", "blt", "B");
    insertInstruction(table, "1100011101", "bge", "B");
    insertInstruction(table, "1100011110", "bltu", "B");
    insertInstruction(table, "1100011111", "bgeu", "B");
    insertInstruction(table, "1100111000", "jalr", "I");
    //insertInstruction(table, "1101111-", "jal", "J"); // No func3
    insertInstruction(table, "1110011000", "ecall", "I");
}









// ·····················Función para leer el archivo y almacenar las líneas en un arreglo··································
int leerArchivo(char lineas[MAX_LINES][MAX_LINE_LENGTH]) {
    FILE *archivo;
    int num_lineas = 0;

    // Abre el archivo en modo lectura
    archivo = fopen("txt_bin.txt", "r");

    // Verifica si el archivo se abrió correctamente
    if (archivo == NULL) {
        fprintf(stderr, "Error al abrir el archivo.\n");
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

void add(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario *table) {
    char rs1[6]; // Array para rs1, 5 caracteres para el registro + '\0'
    char rs2[6]; // Array para rs2, igual que rs1
    char rd[6];  // Array para rd, igual que rs1 y rs2

    // Extrae rs1, rs2 y rd de la línea específica basada en tus suposiciones sobre la ubicación de estos en la cadena
    strncpy(rs1, lineas[numero_linea] + 7, 5);  // Ajusta los índices según el formato de tus líneas
    rs1[5] = '\0'; // Asegura el carácter nulo al final

    strncpy(rs2, lineas[numero_linea] + 13, 5); // Ajusta los índices según el formato de tus líneas
    rs2[5] = '\0'; // Asegura el carácter nulo al final

    strncpy(rd, lineas[numero_linea] + 19, 5); // Ajusta los índices según el formato de tus líneas
    rd[5] = '\0'; // Asegura el carácter nulo al final

    // Buscar los registros en la tabla hash
    Data *data_rs1 = find(table, rs1);
    Data *data_rs2 = find(table, rs2);
    Data *data_rd = find(table, rd);

    if (data_rs1 && data_rs2 && data_rd) {
        // Realizar la operación add
        int result = data_rs1->value + data_rs2->value;

        // Actualizar el valor en el registro rd
        data_rd->value = result;
                printf("#########################################################################################\n");
        printf("Operación ADD: %s(%d) + %s(%d) = %s(%d)\n\n",
               data_rs1->mnemonic, data_rs1->value,
               data_rs2->mnemonic, data_rs2->value,
               data_rd->mnemonic, data_rd->value);
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        if (!data_rd) printf("Registro no encontrado: %s\n", rd);
    }
}


void sub(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario *table){

    char rs1[6]; // Array para rs1, 5 caracteres para el registro + '\0'
    char rs2[6]; // Array para rs2, igual que rs1
    char rd[6];  // Array para rd, igual que rs1 y rs2

    // Extrae rs1, rs2 y rd de la línea específica basada en tus suposiciones sobre la ubicación de estos en la cadena
    strncpy(rs1, lineas[numero_linea] + 7, 5);  // Ajusta los índices según el formato de tus líneas
    rs1[5] = '\0'; // Asegura el carácter nulo al final

    strncpy(rs2, lineas[numero_linea] + 13, 5); // Ajusta los índices según el formato de tus líneas
    rs2[5] = '\0'; // Asegura el carácter nulo al final

    strncpy(rd, lineas[numero_linea] + 19, 5); // Ajusta los índices según el formato de tus líneas
    rd[5] = '\0'; // Asegura el carácter nulo al final

    // Buscar los registros en la tabla hash
    Data *data_rs1 = find(table, rs1);
    Data *data_rs2 = find(table, rs2);
    Data *data_rd = find(table, rd);

    if (data_rs1 && data_rs2 && data_rd) {
        // Realizar la operación sub
        int result = data_rs1->value - data_rs2->value;

        // Actualizar el valor en el registro rd
        data_rd->value = result;
                printf("#########################################################################################\n");


        printf("Operación Sub: %s(%d) + %s(%d) = %s(%d)\n\n",
               data_rs1->mnemonic, data_rs1->value,
               data_rs2->mnemonic, data_rs2->value,
               data_rd->mnemonic, data_rd->value);
    } else {
        // Si alguno de los registros no se encuentra, informar el error
        if (!data_rs1) printf("Registro no encontrado: %s\n", rs1);
        if (!data_rs2) printf("Registro no encontrado: %s\n", rs2);
        if (!data_rd) printf("Registro no encontrado: %s\n", rd);
    }

}

int jal(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario *table, int PC){

    char rd[6];  // Array para rd
    char imm[21];  // Array para el valor inmediato, 20 bits + 1 para el carácter nulo

    strncpy(rd, lineas[numero_linea] + 20, 5); // Extrae rd
    rd[5] = '\0';  // Asegura el carácter nulo al final

    // Construir el inmediato de acuerdo a los índices proporcionados
    imm[0] = lineas[numero_linea][0];  // Primer bit
    strncpy(imm + 1, lineas[numero_linea] + 12, 8);  // Bits del 12 al 19
    imm[9] = lineas[numero_linea][11];  // Bit en la posición 11
    strncpy(imm + 10, lineas[numero_linea] + 1, 10);  // Bits del 1 al 10
    imm[20] = '\0';  // Asegura el carácter nulo al final

    printf("Inmediato binario: %s\n", imm);

    // Convertir el inmediato binario a un número
    long immediate = strtol(imm, NULL, 2);

    // Verificar y extender el signo si es necesario
    if (imm[0] == '1') {
        immediate -= (1L << 20);  // Extiende el signo a 20 bits
    }


    immediate = immediate * 2;

    printf("Inmediato convertido a decimal: %ld\n", immediate);

    // Buscar los registros en la tabla hash
    Data *data_rd = find(table, rd);

    if (data_rd) {
        // Realizar la operación JAL
        int result = PC + immediate;

        // Actualizar el valor en el registro rd
        data_rd->value = result;

        printf("Jump and Link (JAL): Se actualiza %s a %d y salta a PC = %d\n",

               data_rd->mnemonic, result, PC);
                            printf("#########################################################################################\n\n");


        return result;  // Devuelve el nuevo valor de PC
    } else {
        // Si el registro rd no se encuentra, informar el error
        printf("Registro no encontrado: %s\n", rd);
        return PC;  // Devuelve el PC actual sin cambios si no se encuentra el registro
    }
}

int lui(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario *table, int PC){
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

    printf("El inmediato del LUI es: %ld\n", immediate);

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("Carga Superior Inmediata (LUI): Valor inmediato después del desplazamiento = %ld\n", immediate);

    // Buscar registro en la tabla
    Data *data_rd = find(table, rd);
    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate;
        printf("LUI: Se actualiza %s a %ld\n\n", data_rd->mnemonic, immediate);
                            printf("#########################################################################################\n");

    } else {
        // Registro no encontrado
        printf("Registro no encontrado: %s\n", rd);
    }

    return PC; // Retorna el PC, aunque en LUI normalmente no cambia
}

int auipc(char lineas[MAX_LINES][MAX_LINE_LENGTH], int numero_linea, Diccionario *table, int PC){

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
                    printf("#########################################################################################\n");

    printf("El inmediato del AUIPC es: %ld\n", immediate);

    // Simulación de la carga del inmediato en los bits altos del registro
    immediate <<= 12; // Desplaza el inmediato 12 bits hacia la izquierda

    printf("(AUIPC): Valor inmediato después del desplazamiento = %ld\n", immediate);

    // Buscar registro en la tabla
    Data *data_rd = find(table, rd);
    if (data_rd) {
        // Actualizar el valor en el registro rd
        data_rd->value = immediate + PC;
        printf("AUIPC: Se actualiza %s a %ld\n", data_rd->mnemonic, immediate);
    } else {
        // Registro no encontrado
        printf("Registro no encontrado: %s\n", rd);
    }

    return PC; // Retorna el PC, aunque en AUIPC normalmente no cambia

}

//###############################################         Tipo de Instruccion        ####################################################################################################################

void instruction_r(char lineas[MAX_LINES][MAX_LINE_LENGTH] ){
    char rs2[6];
    char rs1[6];
    char rd[6];
    
    for (int i = 0; i < 1641; i++) {
        printf("Procesando línea %d: %s", i+1, lineas[i]);
        
        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(rs2, lineas[i] + 7, 5);
        rs2[5] = '\0';
        
        strncpy(rs1, lineas[i] + 12, 5);
        rs1[5] = '\0';
        
        strncpy(rd, lineas[i] + 20, 5);
        rd[5] = '\0';
        
        printf("rs2 : %s, rs1: %s, rd: %s\n", rs2, rs1, rd);
        
        
        }
}

void instruction_i(char lineas[MAX_LINES][MAX_LINE_LENGTH] ){
    char rs1[6];
    char imm[13];
    char rd[6];
    
    for (int i = 0; i < 1641; i++) {
        printf("Procesando línea %d: %s", i+1, lineas[i]);
        
        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(imm, lineas[i] + 0, 12);
        imm[12] = '\0';
        
        strncpy(rs1, lineas[i] + 12, 5);
        rs1[5] = '\0';
        
        strncpy(rd, lineas[i] + 20, 5);
        rd[5] = '\0';
        
        imm[12] = '\0';  // Asegura el carácter nulo al final
        
        printf("imm : %s, rs1: %s, rd: %s\n", imm, rs1, rd);
        
        
        
        long immediate = strtol(imm, NULL, 2);
     // Verificar y extender el signo si es necesario
        if (imm[0] == '1') {
        immediate -= (1L << 20);  // Extiende el signo a 20 bits
        
    }


        //immediate = immediate * 2;
        
        printf("Inmediato convertido a decimal: %ld\n", immediate);
        }
}

void instruction_s(char lineas[MAX_LINES][MAX_LINE_LENGTH] ){
    char rs2[6];
    char rs1[6];
    char imm[14];
    
    for (int i = 0; i < 1641; i++) {
        printf("Procesando línea %d: %s", i+1, lineas[i]);
        
        // Copia los últimos 7 caracteres de la línea en la variable opcode
        strncpy(rs2, lineas[i] + 7, 5);
        rs2[5] = '\0';
        
        strncpy(rs1, lineas[i] + 12, 5);
        rs1[5] = '\0';
        
        strncpy(imm, lineas[i] + 0, 7);
        imm[7] = '\0';
        
        strncpy(imm + 7, lineas[i] + 20, 5);
        imm[14] = '\0';  // Asegura el carácter nulo al final
        
        
       // printf("rs2 : %s, rs1: %s, imm1: %s, imm2: %s\n", rs2, rs1, imm, imm2);
        
        printf( "rs2 : %s, rs1: %s, imm: %s\n",rs2, rs2 , imm);
        
        // Convertir el inmediato binario a un número
        long immediate = strtol(imm, NULL, 2);

     // Verificar y extender el signo si es necesario
     if (imm[0] == '1') {
        immediate -= (1L << 12);  // Extiende el signo a 20 bits
        }

    // immediate = immediate * 2;

    printf("Inmediato convertido a decimal: %ld\n", immediate);
    }        
        
}

void instruction_sb(char lineas[MAX_LINES][MAX_LINE_LENGTH]) {
    char rs2[6];
    char rs1[6];
    char imm[13];  // Corregido para tener el tamaño adecuado, también se necesita el ; aquí

    for (int i = 0; i < 1641; i++) {
        printf("Procesando línea %d: %s\n", i+1, lineas[i]);  // Añade \n para mejor formato

        strncpy(rs2, lineas[i] + 7, 5);  // Asume que los bits de rs2 empiezan en la posición 7
        rs2[5] = '\0';

        strncpy(rs1, lineas[i] + 12, 5);  // Asume que los bits de rs1 empiezan en la posición 
        rs1[5] = '\0';
 
        strncpy(imm, lineas[i] + 0, 7);  // Copia los primeros 7 caracteres
        imm[7] = '\0';  // Asegúrate de terminar la cadena
        strncpy(imm + 7, lineas[i] + 20, 5);  // Copia 5 caracteres desde el índice 21
        imm[12] = '\0';  // Finaliza la cadena correctamente

        
        printf( "imm: %s\n",imm);
        

        long immediate = strtol(imm, NULL, 2);  // Convierte de binario a decimal

        // Extensión de signo para un número binario de 12 bits
        if (imm[0] == '1') {
            immediate |= -1L << 12;  // Ajuste para extensión de signo negativo
        }

        printf("Inmediato convertido a decimal: %ld\n", immediate);
    }
}

void instruction_u(char lineas[MAX_LINES][MAX_LINE_LENGTH] ){
    char imm[21];
    char rd[6];
    
    for (int i = 0; i < 1641; i++) {
        printf("Procesando línea %d: %s", i+1, lineas[i]);
              
        strncpy(imm, lineas[i] + 0, 20);
        imm[20] = '\0';
        
        strncpy(rd, lineas[i] + 20, 5);
        rd[5] = '\0';       

        printf("rd : %s, imm: %s\n", rd, imm);
               
        }
}

void instruction_uj(char lineas[MAX_LINES][MAX_LINE_LENGTH] ){

    char rd[6];  // Array para rd
    char imm[21];  // Array para el valor inmediato, 20 bits + 1 para el carácter nulo
    
    for (int i = 0; i < 1641; i++) {
    printf("Procesando línea %d: %s", i+1, lineas[i]);
              

    strncpy(rd, lineas[i] + 20, 5); // Extrae rd
    rd[5] = '\0';  // Asegura el carácter nulo al final

    // Construir el inmediato de acuerdo a los índices proporcionados
    imm[0] = lineas[i][0];  // Primer bit
    strncpy(imm + 1, lineas[i] + 12, 8);  // Bits del 12 al 19
    imm[9] = lineas[i][11];  // Bit en la posición 11
    strncpy(imm + 10, lineas[i] + 1, 10);  // Bits del 1 al 10
    imm[20] = '\0';  // Asegura el carácter nulo al final

    printf("Inmediato binario: %s\n", imm);

    // Convertir el inmediato binario a un número
    long immediate = strtol(imm, NULL, 2);

    // Verificar y extender el signo si es necesario
    if (imm[0] == '1') {
        immediate -= (1L << 20);  // Extiende el signo a 20 bits
    }


    immediate = immediate * 2;

    printf("Inmediato convertido a decimal: %ld\n", immediate);
   }
}


void validator(char lineas[MAX_LINES][MAX_LINE_LENGTH], InstructionDiccionario *instructionTable, Diccionario *registerTable ) {
    char opcode[8]; // Array de 8 caracteres, 7 para el opcode y 1 para el carácter nulo
    char func3[4];  // Array para func3
    char funct7[8]; // Array para funct7, 7 caracteres + nulo
    char opcode_func3[OPCODE_FUNC3_LENGTH];  // Array para almacenar la concatenación de opcode y func3

    // Procesar las primeras 100 líneas
    //1641
    for (int i = 0; i < 1641; i++) {
        //PC = i;
                         //   printf("#########################################################################################\n");

        printf("Numero de linea:%d\n",i);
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

        // Concatenar opcode y func3
        strcpy(opcode_func3, opcode);
        strcat(opcode_func3, func3);

        // Muestra el opcode extraído para verificar
        printf("Opcode extraído: %s, func3: %s, funct7: %s\n", opcode, func3, funct7);

        // Comienza la validación del opcode
        if (strcmp(opcode, "0010111") == 0) {
            //printf("La operación es: auipc\n\n");
            auipc(lineas,i,registerTable,PC);

        } else if (strcmp(opcode, "0110111") == 0) {
            //printf("La operación es: lui\n\n");
            lui(lineas,i,registerTable,PC);
        } else if (strcmp(opcode, "1101111") == 0) {
            printf("La operación es: jal\n");
            jal(lineas, i, registerTable,PC); // Aquí 0 es el número de línea

        } else if (strcmp(opcode, "0110011") == 0) {
            // Distinguir entre 'add' y 'sub' basado en funct7
            if (strcmp(funct7, "0000000") == 0) {
                //printf("La operación es: add\n\n");
                add(lineas, i, registerTable); // Aquí 0 es el número de línea

            } else if (strcmp(funct7, "0100000") == 0) {
                //printf("La operación es: sub\n\n");
                sub(lineas, i, registerTable); // Aquí 0 es el número de línea

            } else {
                printf("Operación no reconocida para opcode 0110011 con funct7: %s\n\n", funct7);
            }
        } else {
            printf("Opcode desconocido. Buscando en tabla...\n");
            // Buscar en la tabla hash con la cadena obtenida
            InstructionData *data_instruction = findInstruction(instructionTable, opcode_func3);
            if (data_instruction) {
                printf("Instrucción encontrada: Mnemónico: %s, Tipo: %s\n\n", data_instruction->instrMnemonic, data_instruction->instrType);

                char *instruccion = data_instruction->instrMnemonic;
                char *tipo_instruccion = data_instruction->instrType;

                if (strcmp(tipo_instruccion, "R") == 0) {
                    //ejecuto funcion

                }

                else if (strcmp(tipo_instruccion, "I") == 0) {
                    //ejecuto funcion

                }

                else if (strcmp(tipo_instruccion, "S") == 0) {
                    //ejecuto funcion

                }

                else if (strcmp(tipo_instruccion, "SB") == 0) {
                    //ejecuto funcion

                }

                else if (strcmp(tipo_instruccion, "UJ") == 0) {
                    //ejecuto funcion

                }


            } else {
                printf("No se encontró una instrucción para el opcode_func3: %s\n\n", opcode_func3);
            }
        }
    }
}








int main() {
    char lineas[MAX_LINES][MAX_LINE_LENGTH];
    int num_lineas = 0;
    num_lineas = leerArchivo(lineas);


    Diccionario *bank_register = createHashTable(32);  // Crear la tabla hash con tamaño adecuado
    fillRegisterTable(bank_register);  // Llenar la tabla hash con los datos necesarios


    InstructionDiccionario *banco_instrucciones = createInstructionTable(128);  // Un tamaño mayor para manejar todas las instrucciones
    fillInstructionTable(banco_instrucciones);

    validator(lineas, banco_instrucciones, bank_register);



    // Usar un ciclo for para recorrer todos los identificadores posibles
   /*for (unsigned int identificador_binario = 0b00000; identificador_binario <= 0b11111; identificador_binario++) {
        Data *data = find(bank_register, identificador_binario);
        if (data) {  // Verificar que el dato existe
            char *binaryKey = toBinary(identificador_binario);
            printf("Identificador: %s, Mnemónico: %s, Valor: %d\n", binaryKey, data->mnemonic, data->value);
            free(binaryKey);
        }
    }

*/

  /*  InstructionData *data_instruction = findInstruction(banco_instrucciones, "00000110000");
    if (data_instruction) {
        printf("Mnemónico: %s, Tipo: %s\n", data_instruction->instrMnemonic, data_instruction->instrType);
    }*/

    freeInstructionTable(banco_instrucciones);

    freeHashTable(bank_register);  // Liberar los recursos




    return 0;
}



