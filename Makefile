# Directorios
B_DIR=.

# Archivos
S_FILES=emulador.c

# Salida
EXEC=$(B_DIR)/salida

# Configuración de compilación
CC=gcc
# Opciones de SDL
CC_SDL=$(shell sdl2-config --cflags --libs)

# Objetivos primarios
all: build_run

Build:
	$(CC) $(S_FILES) -o $(EXEC) $(CC_SDL) -lm
	
build_run: Build
	./$(EXEC)

#build_run: Build
#	./$(EXEC) | head -n 400000 > salida.txt

clean:
	rm -f salida
	rm -f .*~ *.*.swp

