# Directorios
B_DIR=build

# Archivos
S_FILES=src/emulador.c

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

all: build_run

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
