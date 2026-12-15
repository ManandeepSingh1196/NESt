

```
███╗   ██╗███████╗███████╗████████╗
████╗  ██║██╔════╝██╔════╝╚══██╔══╝
██╔██╗ ██║█████╗  ███████╗   ██║
██║╚██╗██║██╔══╝  ╚════██║   ██║
██║ ╚████║███████╗███████║   ██║
╚═╝  ╚═══╝╚══════╝╚══════╝   ╚═╝
     /\        /\        /\
    /__\      /__\      /__\
   /_\/_\    /_\/_\    /_\/_\

```

# NESt — Nintendo Entertainment System Emulator

**NESt** is a work-in-progress **Nintendo Entertainment System (NES)** emulator written in **C++**.
This project is primarily educational, built to understand the NES hardware at a low level while maintaining a clean and extensible emulator architecture.

---

## Features

### Implemented

* 6502 CPU with all official opcodes (passes the nestest official-opcode run)
* CPU memory bus connecting RAM, PPU, APU, controllers and cartridge
* iNES ROM loading, with trainer skipping and CHR RAM
* Mappers 0 (NROM), 1 (MMC1), 2 (UxROM), 3 (CNROM), 4 (MMC3) and 66 (GxROM)
* PPU with scrolling, sprites (8x8 and 8x16), sprite zero hit, OAM DMA and nametable mirroring
* APU with both pulse channels, triangle and noise, played through PulseAudio
* Keyboard controller input
* Debug view: CPU state, disassembly, palettes and pattern tables

### Not Yet Implemented

* APU DMC channel
* Unofficial 6502 opcodes
* Save files for battery-backed PRG RAM

---

## Building the Project

### Requirements

* C++17 compiler (GCC or Clang) and `make`
* X11, OpenGL and libpng development libraries (for olcPixelGameEngine)
* PulseAudio client library (`libpulse`) for sound
* A `.nes` ROM file for testing

### Build Steps

```bash
git clone https://github.com/ManandeepSingh1196/NESt.git
cd NESt
make
```

### Running

```bash
./build/NESt path/to/rom.nes   # defaults to nestest.nes
make run ROM=path/to/rom.nes
make test                      # headless CPU check against nestest.nes
```

### Controls

| Key | Action |
|-----|--------|
| Arrow keys | D-pad |
| X / Z | A / B |
| S / A | Start / Select |
| Space | Pause / resume |
| R | Reset |
| D | Toggle debug view |
| C / F | Step one instruction / one frame (while paused) |
| P | Cycle palette in debug view |

---

## Project Structure

* `include/` — headers (plus the single-header olcPixelGameEngine)
* `src/nes6502.cpp` — 6502 CPU core and disassembler
* `src/nes2C02.cpp` — NES Picture Processing Unit logic
* `src/nes2A03.cpp` — Audio Processing Unit
* `src/Bus.cpp` — memory bus and device routing
* `src/Cartridge.cpp`, `src/Mapper*.cpp` — ROM loading and mapper logic
* `src/NES_2C02.cpp` — entry point, input, audio output and debug view
* `tests/nestest.cpp` — headless CPU test runner

The design keeps components decoupled so future features like new mappers or audio can be added cleanly.

---

## References

* OneLoneCoder NES Emulator Series
* NESDev Wiki and documentation

These resources heavily influence design decisions and implementation details.

