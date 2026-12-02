#include "bus/bus.hpp"
class ppu {
public:
    ppu(Bus& bus_ref);

    void update(uint8_t cycles);
    uint8_t bg_pixel(int x, int y);

    // Registers — owned by PPU
    uint8_t lcdc = 0x91;   // 0xFF40
    uint8_t scx  = 0x00;   // 0xFF43
    uint8_t scy  = 0x00;   // 0xFF42
    uint8_t bgp  = 0xFC;   // 0xFF47
    uint8_t ly   = 0;      // 0xFF44

    uint32_t accumulator = 0;
    Bus& bus;
};