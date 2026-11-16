// NOTE: For test 4+ to pass reliably, add this line to Timer::reset_counter():
//     last_selected_bit_state = false;
// See the "obscure behavior" TODO in timer.cpp.
// Without it, a reset can carry stale edge-detection state that causes a
// spurious TIMA increment on the next update.

#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include <cstdio>

static int passed = 0, failed = 0;

static void check(const char* name, uint32_t got, uint32_t expected) {
    if (got == expected) {
        std::printf("  PASS  %-40s = 0x%X\n", name, got);
        passed++;
    } else {
        std::printf("  FAIL  %-40s = 0x%X  (expected 0x%X)\n", name, got, expected);
        failed++;
    }
}

int main() {
    // Wiring order matters: Bus first, Timer needs Bus, then set the pointer,
    // then CPU needs both Bus and Interrupt.
    Bus     bus;
    Timer   timer(bus);
    interupt intc(bus);
    gb      cpu(bus, intc);
    bus.timer = &timer;

    // ============================================================
    // Test 1: Bus routing
    // ============================================================
    std::printf("\n=== Test 1: Bus routing to timer registers ===\n");
    bus.writebyte(0xFF06, 0x42);
    check("TMA readback", bus.readbyte(0xFF06), 0x42);

    bus.writebyte(0xFF07, 0x05);
    check("TAC readback", bus.readbyte(0xFF07), 0x05);

    bus.writebyte(0xFF05, 0xAB);
    check("TIMA readback", bus.readbyte(0xFF05), 0xAB);

    // ============================================================
    // Test 2: DIV increments every 256 cycles
    // ============================================================
    std::printf("\n=== Test 2: DIV increments every 256 cycles ===\n");
    bus.writebyte(0xFF04, 0);                   // reset counter
    check("DIV after reset", bus.readbyte(0xFF04), 0);

    timer.update(255);
    check("DIV after 255 cycles", bus.readbyte(0xFF04), 0);

    timer.update(1);
    check("DIV after 256 cycles", bus.readbyte(0xFF04), 1);

    timer.update(255); timer.update(1);
    check("DIV after 512 cycles", bus.readbyte(0xFF04), 2);

    // ============================================================
    // Test 3: TIMA at 16 cycles/tick (TAC = 0x05: enabled, bit 3)
    // ============================================================
    std::printf("\n=== Test 3: TIMA at 16 cycles/tick (TAC=0x05) ===\n");
    bus.writebyte(0xFF04, 0);
    bus.writebyte(0xFF05, 0x00);
    bus.writebyte(0xFF06, 0x00);
    bus.writebyte(0xFF07, 0x05);

    timer.update(16);
    check("TIMA after 16 cycles", bus.readbyte(0xFF05), 1);
    timer.update(16);
    check("TIMA after 32 cycles", bus.readbyte(0xFF05), 2);

    for (int i = 0; i < 10; i++) timer.update(16);
    check("TIMA after 192 cycles", bus.readbyte(0xFF05), 12);

    // ============================================================
    // Test 4: TIMA overflow → reload from TMA + IF bit 2
    // ============================================================
    std::printf("\n=== Test 4: TIMA overflow (TIMA=0xFF, TMA=0x42) ===\n");
    bus.writebyte(0xFF04, 0);
    bus.writebyte(0xFF05, 0xFF);
    bus.writebyte(0xFF06, 0x42);
    bus.writebyte(0xFF07, 0x05);
    bus.writebyte(0xFF0F, 0x00);                // clear IF

    timer.update(16);                            // one tick → overflow
    check("TIMA reloaded to TMA", bus.readbyte(0xFF05), 0x42);
    check("IF bit 2 (Timer int) set", bus.readbyte(0xFF0F) & 0x04, 0x04);

    // ============================================================
    // Test 5: TAC disable stops TIMA (bit 2 = 0)
    // ============================================================
    std::printf("\n=== Test 5: TAC disable stops TIMA ===\n");
    bus.writebyte(0xFF04, 0);
    bus.writebyte(0xFF05, 0x00);
    bus.writebyte(0xFF07, 0x01);                // bit 2 = 0 → disabled, bit 3 selected

    for (int i = 0; i < 10; i++) timer.update(16);   // 160 cycles of "ticks" that shouldn't tick
    check("TIMA still 0 after 160 disabled ticks", bus.readbyte(0xFF05), 0);

    // ============================================================
    // Test 6: Different TAC rate — bit 7, 256 cycles/tick
    // ============================================================
    std::printf("\n=== Test 6: TIMA at 256 cycles/tick (TAC=0x07) ===\n");
    bus.writebyte(0xFF04, 0);
    bus.writebyte(0xFF05, 0x00);
    bus.writebyte(0xFF07, 0x07);                // enabled, bit 7

    timer.update(255);
    check("TIMA after 255 cycles (no tick)", bus.readbyte(0xFF05), 0);
    timer.update(1);
    check("TIMA after 256 cycles", bus.readbyte(0xFF05), 1);

    // ============================================================
    // Test 7: Full chain — Timer overflow → interrupt dispatch → RETI
    // ============================================================
    std::printf("\n=== Test 7: Full chain — Timer → interrupt → handler → RETI ===\n");

    // Program: EI, then NOP NOP (we never get to the NOPs — dispatch happens)
    bus.load_bytes((uint8_t[]){
        0xFB,    // 0x0100: EI
        0x00,    // 0x0101: NOP
        0x00,    // 0x0102: NOP
    }, 3, 0x0100);

    // Timer interrupt handler at fixed vector 0x0050
    bus.load_bytes((uint8_t[]){
        0x3C,    // 0x0050: INC A
        0xD9,    // 0x0051: RETI
    }, 2, 0x0050);

    bus.writebyte(0xFFFF, 0x04);                // IE: enable Timer interrupt (bit 2)

    // Reset CPU + Timer
    cpu.PC      = 0x0100;
    cpu.IME     = false;
    bus.writebyte(0xFF04, 0);
    bus.writebyte(0xFF05, 0xFF);                // TIMA one tick from overflow
    bus.writebyte(0xFF06, 0x42);                // TMA
    bus.writebyte(0xFF07, 0x05);                // enabled, 16 cycles/tick
    bus.writebyte(0xFF0F, 0x00);                // clear IF

    uint8_t a_before = cpu.af.high;             // initial AF is 0x01B0 → A = 0x01

    // Step 1: EI
    uint8_t c = cpu.cpuloop();
    timer.update(c);
    check("IME after EI", cpu.IME, 1);
    check("PC after EI", cpu.PC, 0x0101);

    // Now overflow the timer (4 cycles already consumed, need 12 more to hit 16)
    timer.update(12);
    check("TIMA reloaded by timer overflow", bus.readbyte(0xFF05), 0x42);
    check("IF bit 2 set by timer", bus.readbyte(0xFF0F) & 0x04, 0x04);

    // Step 2: cpuloop should dispatch the Timer interrupt
    c = cpu.cpuloop();
    timer.update(c);
    check("PC = Timer vector 0x0050", cpu.PC, 0x0050);
    check("IME = 0 during handler", cpu.IME, 0);
    check("IF bit 2 cleared by dispatch", bus.readbyte(0xFF0F) & 0x04, 0);

    // Step 3: handler — INC A
    c = cpu.cpuloop();
    timer.update(c);
    check("A incremented by handler", cpu.af.high, (a_before + 1) & 0xFF);

    // Step 4: handler — RETI
    c = cpu.cpuloop();
    timer.update(c);
    check("PC restored by RETI", cpu.PC, 0x0101);
    check("IME re-enabled by RETI", cpu.IME, 1);

    // ============================================================
    // Summary
    // ============================================================
    std::printf("\n========================================\n");
    std::printf("  %d passed, %d failed\n", passed, failed);
    std::printf("========================================\n");
    return failed ? 1 : 0;
}