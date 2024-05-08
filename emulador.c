

#include <stdio.h>
#include <stdlib.h>
#include <SDL.h>	//SDL version 2.0
#include <string.h>
#include <limits.h>


#define SCREEN_WIDTH 512	//window height
#define SCREEN_HEIGHT 256	//window width

#define MAX_LINE_LENGTH 100
#define MAX_LINES 10000

int R = 0;
int I = 0;
int S = 0;
int SB = 0;
int U = 0;
int UJ = 0;


//······························Creacion del banco de registros······································

// Estructura para mantener el mnemónico y el entero.
typedef struct {
    char *mnemonic;
    int value;
} Data;

// Estructura para el par clave-valor
typedef struct {
    unsigned int identificador_binario; // Usamos un entero como clave binaria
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

// Función de hash simple basada en el módulo del tamaño de la tabla
unsigned int hash(unsigned int identificador_binario, int tableSize) {
    return identificador_binario % tableSize;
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
void insert(Diccionario *table, unsigned int identificador_binario, char *mnemonic, int value) {
    unsigned int index = hash(identificador_binario, table->size);
    Node *newNode = (Node *)malloc(sizeof(Node));
    newNode->pair.identificador_binario = identificador_binario;
    newNode->pair.data.mnemonic = strdup(mnemonic);
    newNode->pair.data.value = value;
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;
}

// Buscar un nodo en la tabla hash
Data *find(Diccionario *table, unsigned int identificador_binario) {
    unsigned int index = hash(identificador_binario, table->size);
    Node *node = table->buckets[index];
    while (node) {
        if (node->pair.identificador_binario == identificador_binario) {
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
            free(temp->pair.data.mnemonic);
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}

void fillHashTable(Diccionario *table) {
    insert(table, 0b00000, "zero", 0);
    insert(table, 0b00001, "ra", 0);
    insert(table, 0b00010, "sp", 0);
    insert(table, 0b00011, "gp", 0);
    insert(table, 0b00100, "tp", 0);
    insert(table, 0b00101, "t0", 0);
    insert(table, 0b00110, "t1", 0);
    insert(table, 0b00111, "t2", 0);
    insert(table, 0b01000, "s0/fp", 0);
    insert(table, 0b01001, "s1", 0);
    insert(table, 0b01010, "a0", 0);
    insert(table, 0b01011, "a1", 0);
    insert(table, 0b01100, "a2", 0);
    insert(table, 0b01101, "a3", 0);
    insert(table, 0b01110, "a4", 0);
    insert(table, 0b01111, "a5", 0);
    insert(table, 0b10000, "a6", 0);
    insert(table, 0b10001, "a7", 0);
    insert(table, 0b10010, "s2", 0);
    insert(table, 0b10011, "s3", 0);
    insert(table, 0b10100, "s4", 0);
    insert(table, 0b10101, "s5", 0);
    insert(table, 0b10110, "s6", 0);
    insert(table, 0b10111, "s7", 0);
    insert(table, 0b11000, "s8", 0);
    insert(table, 0b11001, "s9", 0);
    insert(table, 0b11010, "s10", 0);
    insert(table, 0b11011, "s11", 0);
    insert(table, 0b11100, "t3", 0);
    insert(table, 0b11101, "t4", 0);
    insert(table, 0b11110, "t5", 0);
    insert(table, 0b11111, "t6", 0);
}

char* toBinary(unsigned int num) {
    char *binary = malloc(6);  // Suficiente para representar 5 bits más el caracter nulo
    binary[5] = '\0';  // Caracter nulo al final para formar una cadena válida
    for (int i = 4; i >= 0; i--) {
        binary[i] = (num % 2) + '0';  // Convertir el bit menos significativo a char
        num /= 2;  // Mover al siguiente bit
    }
    return binary;
}





//······························Creacion del banco de instrucciones······································


// Estructura para mantener el mnemónico y el tipo de instrucción.
typedef struct {
    char *instrMnemonic;
    char *instrType;
} InstructionData;

// Estructura para el par clave-valor
typedef struct {
    unsigned int opcode; // Usamos un entero como clave binaria para opcode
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

// Función de hash simple basada en el módulo del tamaño de la tabla
unsigned int hashInstruction(unsigned int opcode, int tableSize) {
    return opcode % tableSize;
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
void insertInstruction(InstructionDiccionario *table, unsigned int opcode, char *mnemonic, char *type) {
    unsigned int index = hashInstruction(opcode, table->size);
    InstructionNode *newNode = (InstructionNode *)malloc(sizeof(InstructionNode));
    newNode->pair.opcode = opcode;
    newNode->pair.instruction.instrMnemonic = strdup(mnemonic);
    newNode->pair.instruction.instrType = strdup(type);
    newNode->next = table->buckets[index];
    table->buckets[index] = newNode;
}

// Buscar un nodo en la tabla hash de instrucciones
InstructionData *findInstruction(InstructionDiccionario *table, unsigned int opcode) {
    unsigned int index = hashInstruction(opcode, table->size);
    InstructionNode *node = table->buckets[index];
    while (node) {
        if (node->pair.opcode == opcode) {
            return &node->pair.instruction;
        }
        node = node->next;
    }
    return NULL;  // Indica que no se encontró la clave
}


void fillInstructionTable(InstructionDiccionario *table) {
    insertInstruction(table, 0b00000110000, "lb", "I");
    insertInstruction(table, 0b00000110001, "lh", "I");
    insertInstruction(table, 0b00000110010, "lw", "I");
    insertInstruction(table, 0b00000110011, "ld", "I");
    insertInstruction(table, 0b00000110100, "lbu", "I");
    insertInstruction(table, 0b00000110101, "lhu", "I");
    insertInstruction(table, 0b00000110110, "lwu", "I");
    insertInstruction(table, 0b00011110000, "fence", "I");
    insertInstruction(table, 0b00011110001, "fence.i", "I");
    insertInstruction(table, 0b00100110000, "addi", "I");
    insertInstruction(table, 0b00100110001, "slli", "I");
    insertInstruction(table, 0b00100110010, "slti", "I");
    insertInstruction(table, 0b00100110011, "sltiu", "I");
    insertInstruction(table, 0b00100110100, "xori", "I");
    insertInstruction(table, 0b00100110110, "ori", "I");
    insertInstruction(table, 0b00100110111, "andi", "I");
    insertInstruction(table, 0b00101110000, "auipc", "U");
    insertInstruction(table, 0b01000110000, "sb", "S");
    insertInstruction(table, 0b01000110001, "sh", "S");
    insertInstruction(table, 0b01000110010, "sw", "S");
    insertInstruction(table, 0b01000110011, "sd", "S");
    insertInstruction(table, 0b01100110000, "add", "R");
    insertInstruction(table, 0b01100110001, "sll", "R");
    insertInstruction(table, 0b01100110010, "slt", "R");
    insertInstruction(table, 0b01100110011, "sltu", "R");
    insertInstruction(table, 0b01100110100, "xor", "R");
    insertInstruction(table, 0b01100110101, "srl", "R");
    insertInstruction(table, 0b01100110101, "sra", "R");
    insertInstruction(table, 0b01100110110, "or", "R");
    insertInstruction(table, 0b01100110111, "and", "R");
    insertInstruction(table, 0b01101110000, "lui", "U");
    insertInstruction(table, 0b11000110000, "beq", "B");
    insertInstruction(table, 0b11000110001, "bne", "B");
    insertInstruction(table, 0b11000110100, "blt", "B");
    insertInstruction(table, 0b11000110101, "bge", "B");
    insertInstruction(table, 0b11000110110, "bltu", "B");
    insertInstruction(table, 0b11000110111, "bgeu", "B");
    insertInstruction(table, 0b11001110000, "jalr", "I");
    insertInstruction(table, 0b11011110000, "jal", "J");
    insertInstruction(table, 0b11100110000, "ecall", "I");
}


// Liberar memoria de la tabla hash de instrucciones
void freeInstructionTable(InstructionDiccionario *table) {
    for (int i = 0; i < table->size; i++) {
        InstructionNode *node = table->buckets[i];
        while (node) {
            InstructionNode *temp = node;
            node = node->next;
            free(temp->pair.instruction.instrMnemonic);
            free(temp->pair.instruction.instrType);
            free(temp);
        }
    }
    free(table->buckets);
    free(table);
}














// Función para leer el archivo y almacenar las líneas en un arreglo
int leerArchivo(char lineas[MAX_LINES][MAX_LINE_LENGTH]) {
    FILE *archivo;
    int num_lineas = 0;

    // Abre el archivo en modo lectura
    archivo = fopen("text_bin.txt", "r");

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


void validator() {


    
























    
}







int main() {
    char lineas[MAX_LINES][MAX_LINE_LENGTH];
    int num_lineas = 0;

    Diccionario *bank_register = createHashTable(32);  // Crear la tabla hash con tamaño adecuado
    fillHashTable(bank_register);  // Llenar la tabla hash con los datos necesarios


    InstructionDiccionario *instrTable = createInstructionTable(128);  // Un tamaño mayor para manejar todas las instrucciones
    fillInstructionTable(instrTable);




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

    InstructionData *instrData = findInstruction(instrTable, 0b00000110000);
    if (instrData) {
        printf("Mnemónico: %s, Tipo: %s\n", instrData->instrMnemonic, instrData->instrType);
    }

    freeInstructionTable(instrTable);












    freeHashTable(bank_register);  // Liberar los recursos



    // Llama a la función para leer el archivo
    /*num_lineas = leerArchivo(lineas);

    // Verifica si se leyeron las líneas correctamente
    if (num_lineas < 0) {
        return 1;
    }

    // Imprime solo el contenido de las líneas almacenadas en el arreglo
    for (int i = 0; i < num_lineas; i++) {
        printf("%s", lineas[i]);
    }*/


    return 0;
}



