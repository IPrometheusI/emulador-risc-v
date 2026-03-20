# Directorios
B_DIR=build

# Archivos
S_FILES=src/main.c src/cpu.c src/decode.c src/memory.c src/io_sdl.c src/mmio.c src/elf_loader.c src/debug_tools.c

# Salida
EXEC=$(B_DIR)/salida
TEST_MMIO=$(B_DIR)/test_mmio

# Configuración de compilación
CC=gcc
CFLAGS?=-O2
ARGS?=
# Opciones de SDL
CC_SDL=$(shell sdl2-config --cflags --libs)

# Objetivos primarios
.PHONY: all Build build_run test test-unit test-compat test-perf test-riscv ci clean

all: Build

Build:
	@mkdir -p $(B_DIR)
	$(CC) $(CFLAGS) $(S_FILES) -o $(EXEC) $(CC_SDL) -lm
	
build_run: Build
	$(EXEC) $(ARGS)

$(TEST_MMIO): tests/test_mmio.c src/mmio.c src/core.h
	@mkdir -p $(B_DIR)
	$(CC) $(CFLAGS) -I./src tests/test_mmio.c src/mmio.c -o $(TEST_MMIO) $(CC_SDL) -lm

test-unit: $(TEST_MMIO)
	./$(TEST_MMIO)

test-compat: Build
	./tests/compat_regression.sh

test-perf: Build
	./tests/perf_regression.sh

test-riscv: Build
	./tests/riscv_conformance.sh

test: test-unit test-compat

ci: test-unit test-compat test-perf

#build_run: Build
#	./$(EXEC) | head -n 400000 > salida.txt

clean:
	rm -f $(EXEC) $(TEST_MMIO) salida
	rm -f .*~ *.*.swp
