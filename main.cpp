#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "debugger/debugger.hpp"
#include "ppu/ppu.hpp"
#include <cstdio>
#include <fstream>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }
    std::ifstream rom_file(argv[1], std::ios::binary);
    if (!rom_file) {
        std::printf("Failed to open ROM file: %s\n", argv[1]);
        return 1;
    }

    Bus      bus;
    Timer    timer(bus);
    interupt intc(bus);
    gb       cpu(bus, intc);
    ppu      ppu(bus);
    bus.timer = &timer;
    bus.ppu_ptr = &ppu;

    bus.read_rom(rom_file);
    std::printf("ROM loaded.\n\n");
    debugger dbg(bus, cpu, timer);
    
bool was_halted = false;
for (long long i = 0; i < 200'000'000; i++) {
    uint16_t pc_before = cpu.PC;
    uint8_t cy = cpu.cpuloop();
    timer.update(cy);
    ppu.update(cy);

    // ── DIAG: log when halted transitions false → true ──
    if (!was_halted && cpu.halted) {
        std::fprintf(stderr,
            "[HALT-SET] step=%lld PC=0x%04X IF=0x%02X IE=0x%02X IME=%d\n",
            i, pc_before,
            bus.readbyte(0xFF0F), bus.readbyte(0xFFFF), cpu.IME);
    }
    // ── DIAG: log when halted transitions true → false ──
    if (was_halted && !cpu.halted) {
        std::fprintf(stderr,
            "[HALT-WAKE] step=%lld PC=0x%04X IF=0x%02X IE=0x%02X IME=%d\n",
            i, cpu.PC,
            bus.readbyte(0xFF0F), bus.readbyte(0xFFFF), cpu.IME);
    }
    was_halted = cpu.halted;

    if (bus.serial_output.find("Passed") != std::string::npos ||
        bus.serial_output.find("Failed") != std::string::npos) {
        std::printf("%s", bus.serial_output.c_str());
        return 0;
    }
}
// DIAG A: IE roundtrip
bus.writebyte(0xFFFF, 0xAB);
std::printf("IE roundtrip: wrote 0xAB, read back 0x%02X (expect 0xAB)\n",
            bus.readbyte(0xFFFF));
bus.writebyte(0xFFFF, 0x00);   // reset

// DIAG B: byte at 0xC304
std::printf("Byte at 0xC304: 0x%02X\n", bus.readbyte(0xC304));
std::printf("Context 0xC2F0..0xC310:\n");
for (int i = 0; i < 0x21; i++) {
    if (i % 16 == 0) std::printf("  %04X: ", 0xC2F0 + i);
    std::printf("%02X ", bus.readbyte(0xC2F0 + i));
    if (i % 16 == 15) std::printf("\n");
}
std::printf("\n");
return 1;
    
}