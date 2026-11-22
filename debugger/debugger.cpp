#include "debugger.hpp"
#include "timer/timer.hpp"
#include <cstdio>
#include <string>

static const char* reg8[8]        = { "B", "C", "D", "E", "H", "L", "(HL)", "A" };
static const char* alu_op[8]      = { "ADD", "ADC", "SUB", "SBC", "AND", "XOR", "OR", "CP" };
static const char* reg16[4]       = { "BC", "DE", "HL", "SP" };
static const char* reg16_stack[4] = { "BC", "DE", "HL", "AF" };
static const char* cond[4]        = { "NZ", "Z", "NC", "C" };
static const char* rot_op[8]      = { "RLC", "RRC", "RL", "RR", "SLA", "SRA", "SWAP", "SRL" };

static std::string hex8(uint8_t v) {
    char buf[8]; std::snprintf(buf, sizeof(buf), "0x%02X", v); return buf;
}
static std::string hex16(uint16_t v) {
    char buf[8]; std::snprintf(buf, sizeof(buf), "0x%04X", v); return buf;
}

static void show16(const char* name, uint16_t before, uint16_t after) {
    if (before != after)
        std::printf("  %s: 0x%04X -> 0x%04X\n", name, before, after);
}
static void show_flag(const char* name, uint8_t before, uint8_t after, uint8_t mask) {
    bool b = (before & mask) != 0;
    bool a = (after  & mask) != 0;
    if (b != a) std::printf("  %s: %d -> %d\n", name, b, a);
}

Snapshot snap(const gb& cpu) {
    return { cpu.af.combo, cpu.bc.combo, cpu.de.combo, cpu.hl.combo,
             cpu.PC, cpu.SP, cpu.af.low };
}

debugger::debugger(Bus& bus_ref, gb& cpu_ref, Timer& timer_ref) : m_bus(bus_ref), m_cpu(cpu_ref), m_timer(timer_ref) {
    init_table();
}
debugger::~debugger() {}

void debugger::init_table() {
    for (int i = 0; i < 256; i++) table[i] = {"UNKNOWN", 1};

    // --- Singletons ---
    table[0x00] = {"NOP",        1};
    table[0x02] = {"LD (BC), A", 1};
    table[0x0A] = {"LD A, (BC)", 1};
    table[0x12] = {"LD (DE), A", 1};
    table[0x1A] = {"LD A, (DE)", 1};
    table[0x22] = {"LD (HL+), A",1};
    table[0x2A] = {"LD A, (HL+)",1};
    table[0x32] = {"LD (HL-), A",1};
    table[0x3A] = {"LD A, (HL-)",1};
    table[0x08] = {"LD (nn), SP",3};
    table[0xC3] = {"JP nn",      3};
    table[0x18] = {"JR e",       2};
    table[0xCD] = {"CALL nn",    3};
    table[0xC9] = {"RET",        1};
    table[0xD9] = {"RETI",       1};
    table[0xE8] = {"ADD SP, e",  2};
    table[0xF8] = {"LD HL, SP+e",2};
    table[0xF9] = {"LD SP, HL",  1};
    table[0xE9] = {"JP (HL)",    1};
    table[0xE0] = {"LDH (n), A", 2};
    table[0xF0] = {"LDH A, (n)", 2};
    table[0xE2] = {"LD (C), A",  1};
    table[0xF2] = {"LD A, (C)",  1};
    table[0xEA] = {"LD (nn), A", 3};
    table[0xFA] = {"LD A, (nn)", 3};
    table[0x2F] = {"CPL",        1};
    table[0x27] = {"DAA",        1};
    table[0x37] = {"SCF",        1};
    table[0x3F] = {"CCF",        1};
    table[0xF3] = {"DI",         1};
    table[0xFB] = {"EI",         1};

    // --- Newly added: rotates on A, STOP, CB prefix ---
    table[0x07] = {"RLCA", 1};
    table[0x0F] = {"RRCA", 1};
    table[0x17] = {"RLA",  1};
    table[0x1F] = {"RRA",  1};
    table[0x10] = {"STOP", 2};
    table[0xCB] = {"CB",   2};

    // --- Stride-8 families ---
    for (int i = 0; i < 8; i++) {
        table[0x06 + i*8] = {"LD r, n",  2};
        table[0x04 + i*8] = {"INC r",    1};
        table[0x05 + i*8] = {"DEC r",    1};
        table[0xC6 + i*8] = {"ALU A, n", 2};
        table[0xC7 + i*8] = {"RST n",    1};
    }

    // --- LD r, r' / ALU A, r ---
    for (int i = 0x40; i <= 0x7F; i++)
        if (i != 0x76) table[i] = {"LD r, r'", 1};
    table[0x76] = {"HALT", 1};
    for (int i = 0x80; i <= 0xBF; i++) table[i] = {"ALU A, r", 1};

    // --- Stride-16 families ---
    for (int i = 0; i < 4; i++) {
        table[0x01 + i*0x10] = {"LD rr, nn",  3};
        table[0x03 + i*0x10] = {"INC rr",     1};
        table[0x0B + i*0x10] = {"DEC rr",     1};
        table[0x09 + i*0x10] = {"ADD HL, rr", 1};
        table[0xC5 + i*0x10] = {"PUSH qq",    1};
        table[0xC1 + i*0x10] = {"POP qq",     1};
    }

    // --- cc families ---
    for (int i = 0; i < 4; i++) {
        table[0xC2 + i*8] = {"JP cc, nn",   3};
        table[0xC4 + i*8] = {"CALL cc, nn", 3};
        table[0xC0 + i*8] = {"RET cc",      1};
        table[0x20 + i*8] = {"JR cc, e",    2};
    }
}

std::string debugger::disassembler(uint16_t addr) {
    uint8_t op = m_bus.readbyte(addr);

    // ---- CB prefix: second byte decides everything ----
    if (op == 0xCB) {
        uint8_t cb   = m_bus.readbyte(addr + 1);
        uint8_t reg  = cb & 0x07;          // register field
        uint8_t sub  = (cb >> 3) & 0x07;   // op / bit number

        if (cb < 0x40)                    // 0x00-0x3F: rotate/shift
            return std::string(rot_op[sub]) + " " + reg8[reg];
        if (cb < 0x80)                    // 0x40-0x7F: BIT n, r
            return "BIT " + std::to_string(sub) + ", " + reg8[reg];
        if (cb < 0xC0)                    // 0x80-0xBF: RES n, r
            return "RES " + std::to_string(sub) + ", " + reg8[reg];
        return "SET " + std::to_string(sub) + ", " + reg8[reg];   // 0xC0-0xFF
    }

    // ---- LD r, n ----
    if ((op & 0xC7) == 0x06) {
        uint8_t d = (op >> 3) & 0x07;
        return std::string("LD ") + reg8[d] + ", " + hex8(m_bus.readbyte(addr+1));
    }
    // ---- LD r, r' ----
    if (op >= 0x40 && op <= 0x7F && op != 0x76) {
        uint8_t d = (op >> 3) & 0x07;
        uint8_t s =  op       & 0x07;
        return std::string("LD ") + reg8[d] + ", " + reg8[s];
    }
    // ---- ALU A, r ----
    if (op >= 0x80 && op <= 0xBF) {
        uint8_t operation = (op >> 3) & 0x07;
        uint8_t s         =  op       & 0x07;
        return std::string(alu_op[operation]) + " A, " + reg8[s];
    }
    if ((op & 0xC7) == 0x04) return std::string("INC ") + reg8[(op >> 3) & 0x07];
    if ((op & 0xC7) == 0x05) return std::string("DEC ") + reg8[(op >> 3) & 0x07];

    // ---- ALU A, n ----
    if ((op & 0xC7) == 0xC6) {
        uint8_t operation = (op >> 3) & 0x07;
        return std::string(alu_op[operation]) + " A, " + hex8(m_bus.readbyte(addr+1));
    }
    // ---- LD rr, nn ----
    if ((op & 0xCF) == 0x01) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return std::string("LD ") + reg16[(op >> 4) & 0x03] + ", " + hex16(nn);
    }
    // ---- PUSH / POP ----
    if ((op & 0xCF) == 0xC5)
        return std::string("PUSH ") + reg16_stack[(op >> 4) & 0x03];
    if ((op & 0xCF) == 0xC1)
        return std::string("POP ")  + reg16_stack[(op >> 4) & 0x03];

    // ---- JP cc / JR cc / CALL cc / RET cc ----
    if ((op & 0xC7) == 0xC2) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return std::string("JP ") + cond[(op >> 3) & 0x03] + ", " + hex16(nn);
    }
    if ((op & 0xE7) == 0x20) {
        int8_t e = static_cast<int8_t>(m_bus.readbyte(addr+1));
        return std::string("JR ") + cond[(op >> 3) & 0x03] + ", "
             + hex16(static_cast<uint16_t>(addr + 2 + e));
    }
    if ((op & 0xC7) == 0xC4) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return std::string("CALL ") + cond[(op >> 3) & 0x03] + ", " + hex16(nn);
    }
    if ((op & 0xC7) == 0xC0)
        return std::string("RET ") + cond[(op >> 3) & 0x03];

    // ---- INC/DEC rr, ADD HL, rr ----
    if ((op & 0xCF) == 0x03) return std::string("INC ") + reg16[(op >> 4) & 0x03];
    if ((op & 0xCF) == 0x0B) return std::string("DEC ") + reg16[(op >> 4) & 0x03];
    if ((op & 0xCF) == 0x09) return std::string("ADD HL, ") + reg16[(op >> 4) & 0x03];

    // ---- RST n ----
    if ((op & 0xC7) == 0xC7) return "RST " + hex8(op & 0x38);

    // ---- Singles with operands ----
    if (op == 0xC3) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return "JP " + hex16(nn);
    }
    if (op == 0x18) {
        int8_t e = static_cast<int8_t>(m_bus.readbyte(addr+1));
        return "JR " + hex16(static_cast<uint16_t>(addr + 2 + e));
    }
    if (op == 0xCD) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return "CALL " + hex16(nn);
    }
    if (op == 0x08) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return "LD (" + hex16(nn) + "), SP";
    }
    if (op == 0xEA) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return "LD (" + hex16(nn) + "), A";
    }
    if (op == 0xFA) {
        uint16_t nn = m_bus.readbyte(addr+1) | (m_bus.readbyte(addr+2) << 8);
        return "LD A, (" + hex16(nn) + ")";
    }
    if (op == 0xE0) return "LDH (" + hex8(m_bus.readbyte(addr+1)) + "), A";
    if (op == 0xF0) return "LDH A, (" + hex8(m_bus.readbyte(addr+1)) + ")";
    if (op == 0xE8) {
        int8_t e = static_cast<int8_t>(m_bus.readbyte(addr+1));
        return "ADD SP, " + std::to_string(e);
    }
    if (op == 0xF8) {
        int8_t e = static_cast<int8_t>(m_bus.readbyte(addr+1));
        return "LD HL, SP+" + std::to_string(e);
    }

    return table[op].mnemonic;
}

void debugger::print_diff(const Snapshot& a, const Snapshot& b) {
    show16("AF", a.af, b.af);
    show16("BC", a.bc, b.bc);
    show16("DE", a.de, b.de);
    show16("HL", a.hl, b.hl);
    show16("PC", a.pc, b.pc);
    show16("SP", a.sp, b.sp);

    // Always check flags — show_flag itself filters to only-changed.
    show_flag("Z", a.f, b.f, 0x80);
    show_flag("N", a.f, b.f, 0x40);
    show_flag("H", a.f, b.f, 0x20);
    show_flag("C", a.f, b.f, 0x10);
}

void debugger::trace_step(long long current_instruction) {
    Snapshot before = snap(m_cpu);
    std::string instr = disassembler(before.pc);

    uint8_t cycles = m_cpu.cpuloop();   // ← capture
    m_timer.update(cycles);
    Snapshot after = snap(m_cpu);

    std::printf("[%3lld] 0x%04X: %-20s (%2d cy)\n",  // ← show cycles
                current_instruction, before.pc, instr.c_str(), cycles);

    std::printf("[%3lld] 0x%04X: %s\n", current_instruction, before.pc, instr.c_str());
    print_diff(before, after);

    if (breakpoint.count(current_instruction)) {
        std::printf("=== breakpoint %lld ===\n", current_instruction);
        std::string dummy;
        std::getline(std::cin, dummy);
    }
}