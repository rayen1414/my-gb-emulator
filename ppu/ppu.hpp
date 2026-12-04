#include "bus/bus.hpp"
class ppu {
public:
    ppu(Bus& bus_ref);

    void update(uint8_t cycles);
    uint8_t bg_pixel(int x, int y);
    void render_scanline(int scanline);

    // Registers — owned by PPU
    uint8_t lcdc = 0x91;   // 0xFF40
    uint8_t scx  = 0x00;   // 0xFF43
    uint8_t scy  = 0x00;   // 0xFF42
    uint8_t bgp  = 0xFC;   // 0xFF47
    uint8_t ly   = 0;      // 0xFF44

    uint8_t oam[0xA0] = {0};   // 40 sprites × 4 bytes (Y, X, tile, attr)
    //framebuffer for the current frame
    uint32_t framebuffer[160 * 144];

    static constexpr uint32_t SHADES[4] = {
    0xFFFFFFFF,   // shade 0 = white
    0xFFAAAAAA,   // shade 1 = light gray
    0xFF555555,   // shade 2 = dark gray
    0xFF000000,   // shade 3 = black
    };

    uint32_t accumulator = 0;
    Bus& bus;
};