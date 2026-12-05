#pragma once
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

class Timer;
class ppu;

class Bus {
public:
    Bus();
    ~Bus();

    uint8_t readbyte(uint16_t address);
    void writebyte(uint16_t address, uint8_t value);
    void read_rom(std::ifstream& rom_file);
    void load_bytes(const uint8_t* data, size_t len, uint16_t addr = 0x0000);
    void tick_ppu(uint8_t cy);

    std::string serial_output;
    Timer* timer = nullptr;
    ppu*   ppu_ptr = nullptr;

    uint8_t joyp_state = 0x00;

private:
    uint8_t rom[32768] = {0};
    uint8_t ram[8192]  = {0};
    uint8_t io[128]    = {0};
    uint8_t hram[128]  = {0};
    uint8_t ie_reg     = 0;
};