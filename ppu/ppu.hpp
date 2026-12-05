#pragma once
#include <cstdint>

class Bus;

class ppu {
public:
    ppu(Bus& bus_ref);

    void update(uint8_t cycles);
    uint8_t bg_pixel(int x, int y);
    void render_scanline(int scanline);

    uint8_t vram[0x2000] = {0};
    uint8_t oam[0xA0] = {0};

    uint8_t lcdc = 0x91;
    uint8_t scx  = 0x00;
    uint8_t scy  = 0x00;
    uint8_t bgp  = 0xFC;
    uint8_t obp0 = 0xFF;
    uint8_t obp1 = 0xFF;
    uint8_t ly   = 0;

    uint32_t framebuffer[160 * 144] = {0};
    uint32_t accumulator = 0;

    static constexpr uint32_t SHADES[4] = {
        0xFFFFFFFF, 0xFFAAAAAA, 0xFF555555, 0xFF000000
    };

    Bus& bus;
};