#include "core.h"

Coordenada* crearDiccionarioCoordenadas(int size) {
    Coordenada *diccionario = malloc((size_t)size * sizeof(Coordenada));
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

unsigned int hashData(int direccion, int tableSize) {
    return ((unsigned int)direccion) % (unsigned int)tableSize;
}
// Crear una tabla hash
DiccionarioData *createHashTable_data(int size) {
    DiccionarioData *table = (DiccionarioData *)malloc(sizeof(DiccionarioData));
    table->size = size;
    table->buckets = (NodeData **)malloc(sizeof(NodeData *) * (size_t)size);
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
