
# RISC-V Emulator

Emulador de arquitectura RISC-V escrito en C, con render por SDL2 y soporte de carga para juegos `pong` y `bomberman`.

## Estructura de carpetas

```text
.
├── src/
│   ├── core.h
│   ├── main.c
│   ├── cpu.c
│   ├── decode.c
│   ├── memory.c
│   ├── io_sdl.c
│   ├── mmio.c
│   ├── elf_loader.c
│   └── debug_tools.c
├── tests/
│   ├── test_mmio.c
│   ├── compat_regression.sh
│   └── perf_regression.sh
├── .github/
│   └── workflows/
│       └── ci.yml
├── assets/
│   ├── games/
│   │   ├── pong/
│   │   │   ├── text.bin
│   │   │   └── data.bin
│   │   └── bomberman/
│   │       ├── text.bin
│   │       └── data.bin
│   └── reference/
│       ├── data_seg_dec.txt
│       ├── txt_dec_segment.txt
│       ├── riscv1.asm
│       └── rars1_6.jar
├── docs/
│   ├── reference/
│   │   └── RISCV-GreenCard.pdf
│   └── reports/
│       └── informe_render_emulador.tex
├── build/
├── Makefile
└── README.md
```

## Requisitos

- GCC o Clang con soporte C
- SDL2 instalado (`sdl2-config` debe estar disponible en terminal)
- Python 3 con Tkinter (incluido en la mayoria de instalaciones de Python)

## Interfaz grafica (Python)

Se incluye una interfaz de escritorio para compilar y lanzar el emulador sin usar la terminal para cada comando:

```bash
python3 emulator_ui.py
```

Desde la UI puedes:

- Elegir modo `pong`, `bomberman`, `custom` o `elf`.
- Seleccionar `text.bin` y `data.bin` cuando uses modo `custom`.
- Seleccionar un ejecutable `ELF` cuando uses modo `elf`.
- Ajustar `--fps`, `--render-delay-ms`, `--trace` y `--slow`.
- Activar perfilado avanzado por ventanas temporales.
- Activar modo educativo de pipeline (`IF/ID/EX/MEM/WB`) con hazards.
- Compilar con `make Build`, ejecutar y detener el proceso.
- Ver un preview del comando final y logs en tiempo real.
- Ver mapa de memoria vivo (`text/data/heap/stack`), `stack frames` y estado de overflow.

## Compilar y ejecutar

Desde la raíz del proyecto:

```bash
make Build
./build/salida --game pong
```

Juegos soportados:

```bash
./build/salida --game pong
./build/salida --game bomberman
```

También se puede usar:

```bash
./build/salida --help
```

Opciones útiles de rendimiento:

```bash
./build/salida --game pong --fps 120
./build/salida --game bomberman --fps 0
./build/salida --game pong --trace
./build/salida --game pong --stats
./build/salida --game pong --stats --edu-pipeline
./build/salida --game pong --max-instructions 5000
./build/salida --elf /ruta/programa.elf --stats
```

- `--fps n` limita la frecuencia de render (sube `n` o usa `0` para sin límite).
- `--trace` activa logs detallados (más lento), por defecto está desactivado.
- `--elf archivo` carga secciones `.text/.data` y símbolos desde ELF RISC-V.
- `--stats` imprime métricas en tiempo real: IPS, FPS, `%` de branches tomados, latencia de render y hotspots por PC.
- `--stats` también emite `[stats-mem]` (mapa vivo de memoria), `[stats-frame]` (frames) y `[stack-overflow]` cuando aplica.
- `--stats` también emite `[stats-window]` con formatos/clases por ventana temporal.
- `--edu-pipeline` emite `[edu-pipeline]` por instrucción para visualizar pipeline y hazards.
- `--max-instructions n` limita la ejecución a `n` instrucciones para pruebas reproducibles.
- `--riscv-tests` activa salida de conformance por `ecall` (`a7=93`).
- `--breakpoint a,b,c` agrega breakpoints por dirección (`hex` o decimal).
- `--watch a,b,c` agrega watchpoints para lecturas/escrituras de memoria.
- `--debug-diff` emite cambios de registros por instrucción.
- `--dump-registers` vuelca todos los registros en eventos y al final.
- `--continue-on-breakpoint` y `--continue-on-watchpoint` evitan detener la ejecución.

## Differential testing (Spike/QEMU) y snapshots

Se agregaron dos capacidades para depuración reproducible:

- **Differential testing** por paso (`PC` y opcionalmente registros) contra una traza de referencia.
- **Snapshots** de estado completo (CPU + memoria + IO) para guardar/cargar una ejecución exacta.

### Snapshot: guardar y cargar estado completo

```bash
./build/salida --game pong --save-snapshot /tmp/pong.snap
./build/salida --game pong --load-snapshot /tmp/pong.snap
```

### Differential testing (modo canónico)

Traza de referencia en formato canónico (una línea por paso):

```text
pc=0x00400000 x0=0x00000000 x1=0x00000000 ... x31=0x00000000
```

Ejecución:

```bash
./build/salida --text ./assets/games/pong/text.bin --data ./assets/games/pong/data.bin \
  --difftest canonical --difftest-ref /ruta/ref.trace
```

Opcionalmente puedes volcar la traza local normalizada para comparar offline:

```bash
./build/salida --game pong --difftest canonical --difftest-ref /ruta/ref.trace \
  --difftest-local-trace /tmp/local.trace
```

### Differential testing con logs de Spike/QEMU

```bash
./build/salida --game pong --difftest spike --difftest-ref /ruta/spike.log
./build/salida --game pong --difftest qemu  --difftest-ref /ruta/qemu.log
```

Si solo quieres comparar secuencia de `PC` (y no registros), agrega:

```bash
--difftest-pc-only
```

Salida:
- `exit code 0`: sin divergencias.
- `exit code 2`: divergencia detectada automáticamente.

## Arquitectura MMIO modular

El emulador ahora usa un bus de periféricos **memory-mapped modular** (`src/mmio.c`):

- Plugins MMIO registrables por rango de direcciones (`read/write` por dispositivo).
- Dispositivos incluidos por defecto:
  - `keyboard` en base `0xFFFF0000` (`status` offset `0`, `data` offset `4`).
  - `framebuffer` en base `0`, rango `0..2047`.
- `lw/sw` consultan primero MMIO y luego memoria normal/stack.

## Testing y regresión

```bash
make test-unit
make test-compat
make test-perf
make test-riscv
make ci
```

- `test-unit`: pruebas unitarias del bus MMIO y plugins.
- `test-compat`: smoke/regresión de compatibilidad en `pong` y `bomberman` en modo headless.
- `test-perf`: regresión de performance (IPS mínimo configurable vía `PERF_MIN_IPS`).
- `test-riscv`: barrido de conformance contra `riscv-tests` (`rv32ui-p-*`) en modo headless.

Variables útiles para `test-riscv`:

```bash
RISCV_TESTS_DIR=/tmp/riscv-tests
RISCV_TEST_PATTERN='rv32ui-p-*'
RISCV_MAX_INSTRUCTIONS=3000000
```

## Notas

- Si deseas usar otros binarios, puedes sobrescribir rutas con `--text` y `--data`.
- Las rutas por defecto ahora están organizadas bajo `assets/games/...`.

## Authors
- Maickol Fernandez
- Jordi Perez

## License
This project is licensed under the MIT License.
