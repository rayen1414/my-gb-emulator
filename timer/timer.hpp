#pragma once
#include <cstdint>
#include "../bus/bus.hpp"

class Timer {
public:
    explicit Timer(Bus& bus_ref);

    void    update(uint8_t cycles);            // advance the timer by N CPU cycles
    uint8_t read(uint16_t address);            // read DIV/TIMA/TMA/TAC
    void    write(uint16_t address, uint8_t v);// write DIV/TIMA/TMA/TAC

private:
    Bus&     bus;
    uint16_t internal_counter = 0;
    uint8_t  TIMA = 0;
    uint8_t  TMA  = 0;
    uint8_t  TAC  = 0;
    bool     last_selected_bit_state = false;

    int  selected_bit() const;                 // which bit of internal_counter to watch
    void reset_counter();                      // write to 0xFF04 resets internal_counter
};