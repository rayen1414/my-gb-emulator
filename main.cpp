#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "debugger/debugger.hpp"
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
    bus.timer = &timer;

    bus.read_rom(rom_file);
    std::printf("ROM loaded.\n\n");
    debugger dbg(bus, cpu, timer);

    for (long long i = 0; i < 200'000'000; i++) {
    uint8_t cy = cpu.cpuloop();
    timer.update(cy);

    // Stop the moment testswrites "Passed" or "Failed"
    if (bus.serial_output.find("Passed") != std::string::npos ||
        bus.serial_output.find("Failed") != std::string::npos) {
        std::printf("%s", bus.serial_output.c_str());
        return 0;
    }
}
std::printf("TIMEOUT at %lld steps\n", (long long)200000000);
return 1;
    return 0;
}