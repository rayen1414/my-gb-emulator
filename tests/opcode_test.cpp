#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "debugger/debugger.hpp"
#include "timer/timer.hpp"
#include <cstdio>

int main() {
    Bus      bus;
    Timer    timer(bus);
    interupt intc(bus);
    gb       cpu(bus, intc);
    bus.timer = &timer;
    debugger dbg(bus, cpu, timer);
    
    uint8_t prog[] = {
    0x3E, 0x41,        // LD A, 0x41
    0xCB, 0x37,        // SWAP A
    0xCB, 0x07,        // RLC A
    0xCB, 0x47,        // BIT 0, A
    0x07,              // RLCA
    0xCB, 0xC7,        // SET 0, A
    0xCB, 0xBF,        // RES 7, A
    0x76,              // HALT
    };
    for (size_t i = 0; i < sizeof(prog); i++)
        bus.load_bytes(prog, sizeof(prog), 0x0100);
    dbg.add_breakpoint(3);   // pause after step 3
    dbg.add_breakpoint(9); 
    for (int i = 1; i <= 9; i++)
        dbg.trace_step(i);

    return 0;
}