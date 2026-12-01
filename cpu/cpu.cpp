#include "cpu.hpp"
#include <iostream>

gb::gb(Bus& bus_ref, interupt &interupt_ref) : bus(bus_ref), interupt_c(interupt_ref) {
    PC = 0x0100;
    SP = 0xFFFE;
    af.combo = 0x01B0;
    bc.combo = 0x0013;
    de.combo = 0x00D8;
    hl.combo = 0x014D;
}

void gb::print_registers() {
    std::cout << "AF: 0x" << std::hex << af.combo
              << " BC: 0x" << bc.combo
              << " DE: 0x" << de.combo
              << " HL: 0x" << hl.combo << std::endl;
    std::cout << "PC: 0x" << PC << " SP: 0x" << SP << std::endl;
}

uint16_t& gb::get_register_16_stack(uint8_t pair_id) {
    switch (pair_id) {
        case 0: return bc.combo;
        case 1: return de.combo;
        case 2: return hl.combo;
        case 3: return af.combo;
        default: { static uint16_t dummy = 0; return dummy; }
    }
}

uint16_t& gb::get_register_16(uint8_t pair_id) {
    switch (pair_id) {
        case 0: return bc.combo;
        case 1: return de.combo;
        case 2: return hl.combo;
        case 3: return SP;
        default: { static uint16_t dummy = 0; return dummy; }
    }
}

uint8_t& gb::get_register_8(uint8_t reg_id) {
    switch (reg_id) {
        case 0: return bc.high;
        case 1: return bc.low;
        case 2: return de.high;
        case 3: return de.low;
        case 4: return hl.high;
        case 5: return hl.low;
        case 7: return af.high;
        default: { static uint8_t dummy = 0; return dummy; }
    }
}

uint8_t gb::readbyte(uint16_t address)  { return bus.readbyte(address); }
void    gb::writebyte(uint16_t address, uint8_t value) { bus.writebyte(address, value); }

uint8_t gb::fetch_byte() { return readbyte(PC++); }

uint16_t gb::fetch_word() {
    uint8_t low = fetch_byte();
    uint8_t high = fetch_byte();
    return static_cast<uint16_t>(low) | (static_cast<uint16_t>(high) << 8);
}

void gb::stack_push(uint16_t val) {
    SP--;
    writebyte(SP, static_cast<uint8_t>((val >> 8) & 0xFF));
    SP--;
    writebyte(SP, static_cast<uint8_t>(val & 0xFF));
}

uint16_t gb::stack_pop() {
    uint8_t low = readbyte(SP);
    SP++;
    uint8_t high = readbyte(SP);
    SP++;
    return static_cast<uint16_t>(low) | (static_cast<uint16_t>(high) << 8);
}

void gb::set_flag(Flag flag, bool value) {
    uint8_t mask = static_cast<uint8_t>(flag);
    if (value) af.low |= mask;
    else       af.low &= static_cast<uint8_t>(~mask);
}

bool gb::get_flag(Flag flag) const {
    return (af.low & static_cast<uint8_t>(flag)) != 0;
}

// ============================================================
// ALU: 8 operations on A with operand `val`
// op codes: 0=ADD 1=ADC 2=SUB 3=SBC 4=AND 5=XOR 6=OR 7=CP
// ============================================================
void gb::execute_alu(uint8_t operation, uint8_t val) {
    uint16_t result = 0;
    uint8_t carry_in = get_flag(FLAG_C) ? 1 : 0;
    uint8_t a = af.high;

    switch (operation) {
        case 0:                             // ADD
            result = static_cast<uint16_t>(a) + val;
            af.high = static_cast<uint8_t>(result);
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, false);
            set_flag(FLAG_H, ((a & 0x0F) + (val & 0x0F)) > 0x0F);
            set_flag(FLAG_C, result > 0xFF);
            break;

        case 1:                             // ADC
            result = static_cast<uint16_t>(a) + val + carry_in;
            af.high = static_cast<uint8_t>(result);
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, false);
            set_flag(FLAG_H, ((a & 0x0F) + (val & 0x0F) + carry_in) > 0x0F);
            set_flag(FLAG_C, result > 0xFF);
            break;

        case 2:                             // SUB
            af.high = static_cast<uint8_t>(a - val);
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, true);
            set_flag(FLAG_H, (a & 0x0F) < (val & 0x0F));
            set_flag(FLAG_C, a < val);
            break;

        case 3:                             // SBC
            result = static_cast<uint16_t>(val) + carry_in;
            af.high = static_cast<uint8_t>(a - result);
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, true);
            set_flag(FLAG_H, (a & 0x0F) < ((val & 0x0F) + carry_in));
            set_flag(FLAG_C, a < result);
            break;

        case 4:                             // AND
            af.high = a & val;
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, false);
            set_flag(FLAG_H, true);
            set_flag(FLAG_C, false);
            break;

        case 5:                             // XOR
            af.high = a ^ val;
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, false);
            set_flag(FLAG_H, false);
            set_flag(FLAG_C, false);
            break;

        case 6:                             // OR
            af.high = a | val;
            af.low = 0;
            set_flag(FLAG_Z, af.high == 0);
            set_flag(FLAG_N, false);
            set_flag(FLAG_H, false);
            set_flag(FLAG_C, false);
            break;

        case 7:                             // CP (compare — A is not modified)
            result = static_cast<uint16_t>(a - val);
            af.low = 0;
            set_flag(FLAG_Z, (result & 0xFF) == 0);
            set_flag(FLAG_N, true);
            set_flag(FLAG_H, (a & 0x0F) < (val & 0x0F));
            set_flag(FLAG_C, a < val);
            break;
    }
}

// ============================================================
// Main instruction loop. Returns M-cycle count.
// ============================================================
uint8_t gb::cpuloop() {
    int bit = interupt_c.pending();

    // 1. HALT check
    if (halted) {
        if (bit != -1) {halted = false;return 4;}   // wake up
        else return 4;                    // stay halted — one idle cycle
    }

    // 2. Dispatch
    if (IME && bit != -1) {
        writebyte(0xFF0F, readbyte(0xFF0F) & ~(1u << bit));
        IME = false;
        stack_push(PC);
        PC = 0x40 + bit * 8;
        return 20;
    }

    uint8_t opcode = fetch_byte();

    // ---- CB prefix ----
    if (opcode == 0xCB) {
        return execute_cb(fetch_byte());
    }

    // ---- LD r, r' (0x40-0x7F except 0x76) ----
    if (opcode >= 0x40 && opcode <= 0x7F) {
        if (opcode == 0x76) { halted = true; return 4; }
        uint8_t dest = (opcode >> 3) & 0x07;
        uint8_t src  = opcode & 0x07;
        uint8_t val  = (src == 6) ? readbyte(hl.combo) : get_register_8(src);
        if (dest == 6) writebyte(hl.combo, val);
        else           get_register_8(dest) = val;
        return (src == 6 || dest == 6) ? 8 : 4;
    }

    // ---- ALU A, r (0x80-0xBF) ----
    if (opcode >= 0x80 && opcode <= 0xBF) {
        uint8_t opp = (opcode >> 3) & 0x07;
        uint8_t src = opcode & 0x07;
        uint8_t val = (src == 6) ? readbyte(hl.combo) : get_register_8(src);
        execute_alu(opp, val);
        return (src == 6) ? 8 : 4;
    }

    // ---- LD r, n (8) ----
    if ((opcode & 0xC7) == 0x06) {
        uint8_t dest = (opcode >> 3) & 0x07;
        uint8_t immediate_val = fetch_byte();
        if (dest == 6) writebyte(hl.combo, immediate_val);
        else           get_register_8(dest) = immediate_val;
        return (dest == 6) ? 12 : 8;
    }

    // ---- ALU A, n (8) ----
    if ((opcode & 0xC7) == 0xC6) {
        uint8_t operation = (opcode >> 3) & 0x07;
        uint8_t immediate_val = fetch_byte();
        execute_alu(operation, immediate_val);
        return 8;
    }

    // ---- LD rr, nn (12) ----
    if ((opcode & 0xCF) == 0x01) {
        uint8_t pair = (opcode >> 4) & 0x03;
        uint16_t val = fetch_word();
        get_register_16(pair) = val;
        return 12;
    }

    // ---- PUSH qq (16) ----
    if ((opcode & 0xCF) == 0xC5) {
        uint8_t pair = (opcode >> 4) & 0x03;
        uint16_t val = get_register_16_stack(pair);
        stack_push(val);
        return 16;
    }

    // ---- POP qq (12) ----
    if ((opcode & 0xCF) == 0xC1) {
        uint8_t pair = (opcode >> 4) & 0x03;
        uint16_t val = stack_pop();
        if (pair == 3) af.combo = val & 0xFFF0;
        else           get_register_16_stack(pair) = val;
        return 12;
    }

    // ---- JP nn (16) ----
    if (opcode == 0xC3) {
        PC = fetch_word();
        return 16;
    }

    // ---- JP cc, nn (16 taken / 12 not) ----
    if ((opcode & 0xE7) == 0xC2) {
        uint16_t addr = fetch_word();
        bool taken = false;
        switch ((opcode >> 3) & 0x03) {
            case 0: taken = !get_flag(FLAG_Z); break;
            case 1: taken =  get_flag(FLAG_Z); break;
            case 2: taken = !get_flag(FLAG_C); break;
            case 3: taken =  get_flag(FLAG_C); break;
        }
        if (taken) PC = addr;
        return taken ? 16 : 12;
    }

    // ---- JR e (12) ----
    if (opcode == 0x18) {
        int8_t offset = static_cast<int8_t>(fetch_byte());
        PC = static_cast<uint16_t>(PC + offset);
        return 12;
    }

    // ---- JR cc, e (12 taken / 8 not) ----
    if ((opcode & 0xE7) == 0x20) {
        int8_t offset = static_cast<int8_t>(fetch_byte());
        bool taken = false;
        switch ((opcode >> 3) & 0x03) {
            case 0: taken = !get_flag(FLAG_Z); break;
            case 1: taken =  get_flag(FLAG_Z); break;
            case 2: taken = !get_flag(FLAG_C); break;
            case 3: taken =  get_flag(FLAG_C); break;
        }
        if (taken) PC = static_cast<uint16_t>(PC + offset);
        return taken ? 12 : 8;
    }

    // ---- CALL nn (24) ----
    if (opcode == 0xCD) {
        uint16_t target = fetch_word();
        stack_push(PC);
        PC = target;
        return 24;
    }

    // ---- CALL cc, nn (24 taken / 12 not) ----
    if ((opcode & 0xE7) == 0xC4) {
        uint16_t target = fetch_word();
        bool call_taken = false;
        switch ((opcode >> 3) & 0x03) {
            case 0: call_taken = !get_flag(FLAG_Z); break;
            case 1: call_taken =  get_flag(FLAG_Z); break;
            case 2: call_taken = !get_flag(FLAG_C); break;
            case 3: call_taken =  get_flag(FLAG_C); break;
        }
        if (call_taken) { stack_push(PC); PC = target; }
        return call_taken ? 24 : 12;
    }

    // ---- RET (16) ----
    if (opcode == 0xC9) {
        PC = stack_pop();
        return 16;
    }

    // ---- RET cc (20 taken / 8 not) ----
    if ((opcode & 0xE7) == 0xC0) {
        bool ret_taken = false;
        switch ((opcode >> 3) & 0x03) {
            case 0: ret_taken = !get_flag(FLAG_Z); break;
            case 1: ret_taken =  get_flag(FLAG_Z); break;
            case 2: ret_taken = !get_flag(FLAG_C); break;
            case 3: ret_taken =  get_flag(FLAG_C); break;
        }
        if (ret_taken) PC = stack_pop();
        return ret_taken ? 20 : 8;
    }

    // ---- INC r (4 / 12 if (HL)) ----
    if ((opcode & 0xC7) == 0x04) {
        uint8_t reg = (opcode >> 3) & 0x07;
        uint8_t old_val = (reg == 6) ? readbyte(hl.combo) : get_register_8(reg);
        uint8_t val = static_cast<uint8_t>(old_val + 1);
        bool carry = get_flag(FLAG_C);
        af.low = 0;
        set_flag(FLAG_Z, val == 0);
        set_flag(FLAG_N, false);
        set_flag(FLAG_H, (old_val & 0x0F) == 0x0F);
        set_flag(FLAG_C, carry);
        if (reg == 6) writebyte(hl.combo, val);
        else          get_register_8(reg) = val;
        return (reg == 6) ? 12 : 4;
    }

    // ---- INC rr (8) ----
    if ((opcode & 0xCF) == 0x03) {
        uint8_t rr = (opcode >> 4) & 0x03;
        get_register_16(rr)++;
        return 8;
    }

    // ---- DEC r (4 / 12 if (HL)) ----
    if ((opcode & 0xC7) == 0x05) {
        uint8_t reg = (opcode >> 3) & 0x07;
        uint8_t old_val = (reg == 6) ? readbyte(hl.combo) : get_register_8(reg);
        uint8_t val = static_cast<uint8_t>(old_val - 1);
        bool carry = get_flag(FLAG_C);
        af.low = 0;
        set_flag(FLAG_Z, val == 0);
        set_flag(FLAG_N, true);
        set_flag(FLAG_H, (old_val & 0x0F) == 0x00);
        set_flag(FLAG_C, carry);
        if (reg == 6) writebyte(hl.combo, val);
        else          get_register_8(reg) = val;
        return (reg == 6) ? 12 : 4;
    }

    // ---- DEC rr (8) ----
    if ((opcode & 0xCF) == 0x0B) {
        uint8_t rr = (opcode >> 4) & 0x03;
        get_register_16(rr)--;
        return 8;
    }

    // ---- ADD HL, rr (8) ----
    if ((opcode & 0xCF) == 0x09) {
        uint8_t pair = (opcode >> 4) & 0x03;
        uint16_t val = get_register_16(pair);
        bool z = get_flag(FLAG_Z);
        af.low = 0;
        set_flag(FLAG_Z, z);
        set_flag(FLAG_N, false);
        set_flag(FLAG_H, ((hl.combo & 0x0FFF) + (val & 0x0FFF)) > 0x0FFF);
        set_flag(FLAG_C, static_cast<uint32_t>(hl.combo) + static_cast<uint32_t>(val) > 0xFFFF);
        hl.combo += val;
        return 8;
    }

    // ---- RST n (16) ----
    if ((opcode & 0xC7) == 0xC7) {
        stack_push(PC);
        PC = opcode & 0x38;
        return 16;
    }

    // ---- Everything else ----
    switch (opcode) {
        case 0x00: return 4;                         // NOP

        case 0x07: {                                 // RLCA
            uint8_t c = (af.high >> 7) & 1;
            af.high = static_cast<uint8_t>((af.high << 1) | c);
            set_flag(FLAG_Z, false); set_flag(FLAG_N, false);
            set_flag(FLAG_H, false); set_flag(FLAG_C, c);
            return 4;
        }
        case 0x0F: {                                 // RRCA
            uint8_t c = af.high & 1;
            af.high = static_cast<uint8_t>((af.high >> 1) | (c << 7));
            set_flag(FLAG_Z, false); set_flag(FLAG_N, false);
            set_flag(FLAG_H, false); set_flag(FLAG_C, c);
            return 4;
        }
        case 0x17: {                                 // RLA
            uint8_t cin = get_flag(FLAG_C) ? 1 : 0;
            uint8_t c   = (af.high >> 7) & 1;
            af.high = static_cast<uint8_t>((af.high << 1) | cin);
            set_flag(FLAG_Z, false); set_flag(FLAG_N, false);
            set_flag(FLAG_H, false); set_flag(FLAG_C, c);
            return 4;
        }
        case 0x1F: {                                 // RRA
            uint8_t cin = get_flag(FLAG_C) ? 1 : 0;
            uint8_t c   = af.high & 1;
            af.high = static_cast<uint8_t>((af.high >> 1) | (cin << 7));
            set_flag(FLAG_Z, false); set_flag(FLAG_N, false);
            set_flag(FLAG_H, false); set_flag(FLAG_C, c);
            return 4;
        }
        case 0x10:                                   // STOP
            fetch_byte();
            halted = true;
            return 4;

        case 0x02: writebyte(bc.combo, af.high); return 8;
        case 0x0A: af.high = readbyte(bc.combo); return 8;
        case 0x12: writebyte(de.combo, af.high); return 8;
        case 0x1A: af.high = readbyte(de.combo); return 8;

        case 0x22: writebyte(hl.combo, af.high); hl.combo++; return 8;
        case 0x2A: af.high = readbyte(hl.combo); hl.combo++; return 8;
        case 0x32: writebyte(hl.combo, af.high); hl.combo--; return 8;
        case 0x3A: af.high = readbyte(hl.combo); hl.combo--; return 8;

        case 0x2F:                                   // CPL
            af.high = static_cast<uint8_t>(~af.high);
            set_flag(FLAG_N, true); set_flag(FLAG_H, true);
            return 4;

        case 0x27: {                                 // DAA
            uint8_t a = af.high;
            uint8_t corr = 0;
            bool carry = get_flag(FLAG_C);
            if (!get_flag(FLAG_N)) {
                if (carry || a > 0x99) { corr |= 0x60; carry = true; }
                if (get_flag(FLAG_H) || (a & 0x0F) > 0x09) corr |= 0x06;
                a = static_cast<uint8_t>(a + corr);
            } else {
                if (carry) corr |= 0x60;
                if (get_flag(FLAG_H)) corr |= 0x06;
                a = static_cast<uint8_t>(a - corr);
            }
            af.high = a;
            set_flag(FLAG_Z, a == 0);
            set_flag(FLAG_H, false);
            set_flag(FLAG_C, carry);
            return 4;
        }

        case 0x37:                                   // SCF
            set_flag(FLAG_N, false); set_flag(FLAG_H, false);
            set_flag(FLAG_C, true);
            return 4;

        case 0x3F:                                   // CCF
            set_flag(FLAG_N, false); set_flag(FLAG_H, false);
            set_flag(FLAG_C, !get_flag(FLAG_C));
            return 4;

        case 0x08: {                                 // LD (nn), SP
            uint16_t addr = fetch_word();
            writebyte(addr, SP & 0xFF);
            writebyte(addr + 1, (SP >> 8) & 0xFF);
            return 20;
        }

        case 0xE8: {                                 // ADD SP, e
            int8_t n = static_cast<int8_t>(fetch_byte());
            uint8_t un = static_cast<uint8_t>(n);
            af.low = 0;
            set_flag(FLAG_H, ((SP & 0x0F) + (un & 0x0F)) > 0x0F);
            set_flag(FLAG_C, ((SP & 0xFF) + un) > 0xFF);
            SP = static_cast<uint16_t>(SP + n);
            return 16;
        }

        case 0xF8: {                                 // LD HL, SP+e
            int8_t n = static_cast<int8_t>(fetch_byte());
            uint8_t un = static_cast<uint8_t>(n);
            af.low = 0;
            set_flag(FLAG_H, ((SP & 0x0F) + (un & 0x0F)) > 0x0F);
            set_flag(FLAG_C, ((SP & 0xFF) + un) > 0xFF);
            hl.combo = static_cast<uint16_t>(SP + n);
            return 12;
        }

        case 0xF9: SP = hl.combo; return 8;          // LD SP, HL
        case 0xE9: PC = hl.combo; return 4;          // JP (HL)

        case 0xE0: writebyte(0xFF00 + fetch_byte(), af.high); return 12;
        case 0xF0: af.high = readbyte(0xFF00 + fetch_byte()); return 12;
        case 0xE2: writebyte(0xFF00 + bc.low, af.high); return 8;
        case 0xF2: af.high = readbyte(0xFF00 + bc.low); return 8;

        case 0xEA: writebyte(fetch_word(), af.high); return 16;
        case 0xFA: af.high = readbyte(fetch_word()); return 16;

        case 0xF3: IME = false; return 4;            // DI
        case 0xFB: IME = true;  return 4;            // EI
        case 0xD9: PC = stack_pop(); IME = true; return 16;  // RETI

        default:
            std::cout << "Unknown opcode: 0x" << std::hex
                      << static_cast<int>(opcode) << std::endl;
            return 4;
    }
}

// ============================================================
// CB prefix: 4 families
//   0x00-0x3F: rotate/shift  (RLC, RRC, RL, RR, SLA, SRA, SWAP, SRL)
//   0x40-0x7F: BIT
//   0x80-0xBF: RES
//   0xC0-0xFF: SET
// ============================================================
uint8_t gb::execute_cb(uint8_t cb) {
    uint8_t reg  = cb & 0x07;          // 0=B 1=C 2=D 3=E 4=H 5=L 6=(HL) 7=A
    uint8_t op_f = (cb >> 3) & 0x07;   // which op / which bit

    uint8_t val = (reg == 6) ? readbyte(hl.combo) : get_register_8(reg);
    uint8_t nv  = val;

    if (cb < 0x40) {
        // ---- rotate / shift ----
        switch (op_f) {
            case 0: {   // RLC
                uint8_t c = (val >> 7) & 1;
                nv = static_cast<uint8_t>((val << 1) | c);
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 1: {   // RRC
                uint8_t c = val & 1;
                nv = static_cast<uint8_t>((val >> 1) | (c << 7));
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 2: {   // RL
                uint8_t cin = get_flag(FLAG_C) ? 1 : 0;
                uint8_t c   = (val >> 7) & 1;
                nv = static_cast<uint8_t>((val << 1) | cin);
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 3: {   // RR
                uint8_t cin = get_flag(FLAG_C) ? 1 : 0;
                uint8_t c   = val & 1;
                nv = static_cast<uint8_t>((val >> 1) | (cin << 7));
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 4: {   // SLA
                uint8_t c = (val >> 7) & 1;
                nv = static_cast<uint8_t>(val << 1);
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 5: {   // SRA (keep bit 7)
                uint8_t c = val & 1;
                nv = static_cast<uint8_t>((val >> 1) | (val & 0x80));
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
            case 6: {   // SWAP
                nv = static_cast<uint8_t>((val << 4) | (val >> 4));
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, false);
                break;
            }
            case 7: {   // SRL (bit 7 = 0)
                uint8_t c = val & 1;
                nv = static_cast<uint8_t>(val >> 1);
                set_flag(FLAG_Z, nv == 0); set_flag(FLAG_N, false);
                set_flag(FLAG_H, false);   set_flag(FLAG_C, c);
                break;
            }
        }
        if (reg == 6) writebyte(hl.combo, nv);
        else          get_register_8(reg) = nv;
        return (reg == 6) ? 16 : 8;
    }

    if (cb < 0x80) {
        // ---- BIT (no writeback, C untouched) ----
        set_flag(FLAG_Z, ((val >> op_f) & 1) == 0);
        set_flag(FLAG_N, false);
        set_flag(FLAG_H, true);
        return (reg == 6) ? 12 : 8;
    }

    if (cb < 0xC0) {
        // ---- RES ----
        nv = static_cast<uint8_t>(val & ~(1 << op_f));
        if (reg == 6) writebyte(hl.combo, nv);
        else          get_register_8(reg) = nv;
        return (reg == 6) ? 16 : 8;
    }

    // ---- SET ----
    nv = static_cast<uint8_t>(val | (1 << op_f));
    if (reg == 6) writebyte(hl.combo, nv);
    else          get_register_8(reg) = nv;
    return (reg == 6) ? 16 : 8;
}