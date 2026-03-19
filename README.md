
# RISC-V Emulator

Emulador de arquitectura RISC-V escrito en C, con render por SDL2 y soporte de carga para juegos `pong` y `bomberman`.

## Estructura de carpetas

```text
.
├── src/
│   └── emulador.c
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

## Notas

- Si deseas usar otros binarios, puedes sobrescribir rutas con `--text` y `--data`.
- Las rutas por defecto ahora están organizadas bajo `assets/games/...`.

## Authors
- Maickol Fernandez
- Jordi Perez

## License
This project is licensed under the MIT License.
