#pragma once
#include <cstdint>
#include <string>
#include <unordered_set>
#include "../bus/bus.hpp"
#include "../cpu/cpu.hpp"

struct Snapshot {
    uint16_t af, bc, de, hl, pc, sp;
    uint8_t  f;
};

Snapshot snap(const gb& cpu);

class debugger {
public:
    debugger(Bus& bus_ref, gb& cpu_ref,Timer& timer_ref);
    ~debugger();
    std::string disassembler(uint16_t addr);
    // Execute one instruction. Print disassembly + register diff.
    void trace_step(long long current_instruction);
    void add_breakpoint(int instruction) { breakpoint.insert(instruction); }
    struct OpInfo {
        const char* mnemonic;
        uint8_t     length;
    };
    OpInfo table[256];
    std::unordered_set<int> breakpoint;
private:
    Bus& m_bus;
    gb&  m_cpu;
    Timer& m_timer;
    void init_table();
    void print_diff(const Snapshot& a, const Snapshot& b);
    
};