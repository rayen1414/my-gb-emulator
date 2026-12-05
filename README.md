# Game Boy Emulator

A cycle-accurate Game Boy (DMG) emulator written from scratch in C++17 with SDL2.

![Tetris title screen](screenshots/tetris-title.png)

![Tetris gameplay](screenshots/tetris-gameplay.png)

*Tetris running on the emulator.*

## Features

- **Full SM83 CPU**: passes all 11 Blargg `cpu_instrs` tests and `instr_timing`
- **Timer**: mooneye-compliant DIV/TIMA/TMA/TAC
- **Interrupts**: VBlank, STAT, Timer, Serial, Joypad
- **PPU**: background, sprites, window layer, palettes, LCD on/off
- **Joypad**: configurable key bindings, saved to `keymap.txt`
- **SDL2 display**: 640×576 window, 60 fps frame pacing

## Building

Requires CMake 3.16+, SDL2 development headers, and a C++17 compiler.

**Fedora:**

```bash
sudo dnf install cmake gcc-c++ SDL2-devel
```

**Ubuntu/Debian:**

```bash
sudo apt install cmake g++ libsdl2-dev
```

**Build:**

```bash
mkdir build && cd build
cmake ..
make
```

## Running

```bash
./build/gbemu path/to/rom.gb
```

## Controls

| Keyboard    | Game Boy                       |
|-------------|--------------------------------|
| Arrow keys  | D-pad                          |
| Z           | A button                       |
| X           | B button                       |
| Backspace   | Select                         |
| Enter       | Start                          |
| F1          | Settings menu (rebind any key) |

## Compatibility

**Verified working:**

- Blargg `cpu_instrs`: 11/11 tests pass
- Blargg `instr_timing`: pass
- mooneye timer test suite
- Tetris (DMG, 32KB, MBC0): fully playable

**Not yet implemented:**

- MBC1/2/3/5 cartridge bank switching (only 32KB ROMs work)
- Audio (APU)
- Game Boy Color (CGB) features
- Serial link cable

## License

MIT
