#include "timer.hpp"

Timer::Timer(Bus& bus_ref) : bus(bus_ref) {}

// which bit of internal_counter drives TIMA, based on TAC bits 0-1
int Timer::selected_bit() const {
    switch (TAC & 0x03) {
        case 0: return 9;   // 4096 Hz    → every 1024 cycles
        case 1: return 3;   // 262144 Hz  → every 16 cycles
        case 2: return 5;   // 65536 Hz   → every 64 cycles
        case 3: return 7;   // 16384 Hz   → every 256 cycles
    }
    return 9;
}

void Timer::reset_counter() {
    internal_counter = 0;last_selected_bit_state = false;
}

void Timer::update(uint8_t cycles) {
    for (int i = 0; i < cycles; i++) {
        internal_counter++;

        int  bit     = selected_bit();
        bool current = (internal_counter >> bit) & 1;

        if (last_selected_bit_state && !current) {
            if (TAC & 0x04) {          // timer enabled (TAC bit 2)
                TIMA++;
                if (TIMA == 0) {       // wrapped 0xFF → 0x00 (overflow)
                    TIMA = TMA;        // reload from TMA
                    bus.writebyte(0xFF0F, bus.readbyte(0xFF0F) | 0x04); // request Timer interrupt (IF bit 2)
                }
            }
        }
        last_selected_bit_state = current;
    }
}

uint8_t Timer::read(uint16_t address) {
    switch (address) {
        case 0xFF04: return static_cast<uint8_t>(internal_counter >> 8);  
        case 0xFF05: return TIMA;                                          
        case 0xFF06: return TMA;                                           
        case 0xFF07: return TAC;                                           
    }
    return 0xFF;
}

void Timer::write(uint16_t address, uint8_t value) {
    switch (address) {
        case 0xFF04: reset_counter();      break;   
        case 0xFF05: TIMA = value;         break;
        case 0xFF06: TMA  = value;         break;
        case 0xFF07: TAC  = value;         break;   
    }
}