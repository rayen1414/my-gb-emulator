#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "debugger/debugger.hpp"
#include <cstdio>

int main() {
    Bus      bus;
    Timer    timer(bus);
    interupt intc(bus);
    gb       cpu(bus, intc);
    bus.timer = &timer;
    debugger dbg(bus, cpu, timer);

    // Program: EI, HALT. Then handler at 0x0040: INC A, RETI
    bus.load_bytes((uint8_t[]){
        0xFB,              // 0x0100: EI         (IME = true)
        0x76,              // 0x0101: HALT       (halted = true)
        0x00, 0x00,        // 0x0102, 0x0103: padding
    }, 4, 0x0100);

    // Interrupt handler at 0x0040
    bus.load_bytes((uint8_t[]){
        0x3C,              // 0x0040: INC A
        0xD9,              // 0x0041: RETI
    }, 2, 0x0040);

    // Enable VBlank interrupt in IE (0xFFFF)
    bus.writebyte(0xFFFF, 0x01);

    //  EI
    dbg.trace_step(1);
    printf("IME = %d (expect 1)\n", cpu.IME);

    //  HALT
    dbg.trace_step(2);
    printf("halted = %d (expect 1)\n", cpu.halted);

    // Simulate VBlank firing
    bus.writebyte(0xFF0F, 0x01);
    printf("IF = 0x%02X (expect 0x01)\n", bus.readbyte(0xFF0F));

    // Step 3: dispatch should fire
    dbg.trace_step(3);
    printf("PC = 0x%04X (expect 0x0040)\n", cpu.PC);
    printf("IME = %d (expect 0)\n", cpu.IME);
    printf("halted = %d (expect 0)\n", cpu.halted);
    printf("IF = 0x%02X (expect 0x00)\n", bus.readbyte(0xFF0F));

    // Step 4: INC A at handler
    dbg.trace_step(4);

    // Step 5: RETI — should return to 0x0102, IME = true
    dbg.trace_step(5);
    printf("PC = 0x%04X (expect 0x0102)\n", cpu.PC);
    printf("IME = %d (expect 1)\n", cpu.IME);

    return 0;
}