# Directorios
B_DIR=build

# Archivos
S_FILES=src/main.c src/cpu.c src/decode.c src/memory.c src/io_sdl.c

# Salida
EXEC=$(B_DIR)/salida

# Configuración de compilación
CC=gcc
CFLAGS?=-O2
ARGS?=
# Opciones de SDL
CC_SDL=$(shell sdl2-config --cflags --libs)

# Objetivos primarios
.PHONY: all Build build_run clean

all: Build

Build:
	@mkdir -p $(B_DIR)
	$(CC) $(CFLAGS) $(S_FILES) -o $(EXEC) $(CC_SDL) -lm
	
build_run: Build
	$(EXEC) $(ARGS)

#build_run: Build
#	./$(EXEC) | head -n 400000 > salida.txt

clean:
	rm -f $(EXEC) salida
	rm -f .*~ *.*.swp
