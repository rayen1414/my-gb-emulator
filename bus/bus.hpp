#ifndef BUS_HPP
#define BUS_HPP

#include <cstdint>
#include <fstream>
#include <vector>
class Timer; class ppu;
class Bus {
private:
    
    uint8_t rom[32768];
    uint8_t ram[8192];
    uint8_t vram[8192];
    uint8_t hram[128];
    uint8_t io[128];
    uint8_t ie_reg = 0;

public:
    Bus();
    ~Bus();
    std::string serial_output;
    uint8_t readbyte(uint16_t address);
    void writebyte(uint16_t address, uint8_t value);
    void read_rom(std::ifstream& rom_file);
    void load_bytes(const uint8_t* data, size_t len, uint16_t addr = 0x0000);
    Timer* timer = nullptr; 
    ppu* ppu_ptr = nullptr;
};

#endif