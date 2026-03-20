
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
│   └── io_sdl.c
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

- Elegir modo `pong`, `bomberman` o `custom`.
- Seleccionar `text.bin` y `data.bin` cuando uses modo `custom`.
- Ajustar `--fps`, `--render-delay-ms`, `--trace` y `--slow`.
- Compilar con `make Build`, ejecutar y detener el proceso.
- Ver un preview del comando final y logs en tiempo real.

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
```

- `--fps n` limita la frecuencia de render (sube `n` o usa `0` para sin límite).
- `--trace` activa logs detallados (más lento), por defecto está desactivado.
- `--stats` imprime métricas en tiempo real: IPS, FPS, `%` de branches tomados, latencia de render y hotspots por PC.

## Notas

- Si deseas usar otros binarios, puedes sobrescribir rutas con `--text` y `--data`.
- Las rutas por defecto ahora están organizadas bajo `assets/games/...`.

## Authors
- Maickol Fernandez
- Jordi Perez

## License
This project is licensed under the MIT License.
