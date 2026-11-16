#pragma once
#include <cstdint>
#include <iostream>
#include "../bus/bus.hpp"
#include "interupt.hpp"
union Register16 {
    struct {
        uint8_t low;
        uint8_t high;
    };
    uint16_t combo;
};

enum Flag : uint8_t {
    FLAG_C = 0x10,
    FLAG_H = 0x20,
    FLAG_N = 0x40,
    FLAG_Z = 0x80
};

class gb {
public:
    Bus& bus;

    Register16 af;
    Register16 bc;
    Register16 de;
    Register16 hl;
    uint16_t PC;
    uint16_t SP;
    interupt interupt_c;
    bool IME = false;
    bool halted = false;
    gb(Bus& bus_ref,interupt &interupt_ref);

    void print_registers();

    uint16_t& get_register_16_stack(uint8_t pair_id);
    uint16_t& get_register_16(uint8_t pair_id);
    uint8_t& get_register_8(uint8_t reg_id);

    uint8_t readbyte(uint16_t address);
    void writebyte(uint16_t address, uint8_t value);

    uint8_t fetch_byte();
    uint16_t fetch_word();

    void stack_push(uint16_t val);
    uint16_t stack_pop();

    void set_flag(Flag flag, bool value);
    bool get_flag(Flag flag) const;

    void execute_alu(uint8_t operation, uint8_t val);
    uint8_t cpuloop();
    
    uint8_t execute_cb(uint8_t cb);
};