<div align="center">

# RISC-V Emulator

Emulador RV32I escrito en C, con framebuffer SDL2, interfaz gráfica y soporte
para ejecutar Pong, Bomberman y programas RISC-V personalizados.

![C](https://img.shields.io/badge/core-C-00599C?logo=c&logoColor=white)
![RISC-V](https://img.shields.io/badge/ISA-RV32I-283272?logo=riscv&logoColor=white)
![SDL2](https://img.shields.io/badge/render-SDL2-0b7285)
![Tests](https://img.shields.io/badge/tests-passing-success)

<img src="docs/images/bomberman.svg" alt="Bomberman ejecutándose en el emulador RISC-V" width="820">

</div>

## Descripción

El emulador carga segmentos `text` y `data` o ejecutables ELF, decodifica
instrucciones RV32I y conecta teclado y framebuffer mediante un bus MMIO
modular. La salida gráfica utiliza una matriz de 64 × 32 píxeles renderizada
con SDL2.

![Arquitectura del emulador](docs/images/architecture.svg)

## Inicio rápido

Requiere un compilador C y SDL2 con `sdl2-config` disponible:

```bash
make Build
./build/salida --game pong
```

También puede ejecutar Bomberman o mostrar todas las opciones disponibles:

```bash
./build/salida --game bomberman
./build/salida --help
```

## Interfaz gráfica

La interfaz de escritorio permite compilar, elegir el programa, controlar la
ejecución y visualizar métricas, memoria y pipeline:

```bash
python3 emulator_ui.py
```

## Capacidades

- Carga de binarios separados y ejecutables ELF RISC-V.
- Framebuffer y teclado implementados como periféricos MMIO.
- Breakpoints, watchpoints, snapshots y trazas diferenciales.
- Métricas de rendimiento y visualización educativa del pipeline.

## Pruebas

```bash
make ci
```

La suite valida el bus MMIO, la compatibilidad de ambos juegos y el rendimiento
mínimo del emulador.

## Autores

- Maickol Fernández
- Jordi Pérez

## Licencia

Distribuido bajo la [licencia MIT](LICENSE).
