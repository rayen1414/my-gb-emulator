#include "ppu/ppu.hpp"

ppu::ppu(Bus& bus_ref) : bus(bus_ref) {}

void ppu::update(uint8_t cy) {
    accumulator += cy;
    while (accumulator >= 456) {
        accumulator -= 456;
        if (ly < 144) {
            render_scanline(ly);   // render current line 
        }
        ly++;
        if (ly == 144) {
            uint8_t f = bus.readbyte(0xFF0F);
            bus.writebyte(0xFF0F, f | 0x01);
        }
        if (ly == 154) ly = 0;
    }
}uint8_t ppu::bg_pixel(int x, int y) {
    int bg_x = (x + scx) & 0xFF;
    int bg_y = (y + scy) & 0xFF;

    int tile_col = bg_x / 8;
    int tile_row = bg_y / 8;
    int within_x = bg_x % 8;
    int within_y = bg_y % 8;

    uint16_t tilemap_base = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    uint8_t tile_index = bus.readbyte(tilemap_base + tile_row * 32 + tile_col);

    uint16_t tile_data_addr = (lcdc & 0x10)
        ? 0x8000 + tile_index * 16
        : 0x9000 + static_cast<int8_t>(tile_index) * 16;

    uint8_t low_byte  = bus.readbyte(tile_data_addr + within_y * 2);
    uint8_t high_byte = bus.readbyte(tile_data_addr + within_y * 2 + 1);

    int bit = 7 - within_x;
    int lo  = (low_byte  >> bit) & 1;
    int hi  = (high_byte >> bit) & 1;
    uint8_t color_index = (hi << 1) | lo;

    uint8_t shade = (bgp >> (color_index * 2)) & 0x3;
    return shade;
}
void ppu::render_scanline(int scanline) {
    for (int x = 0; x < 160; ++x) {
        uint8_t shade = bg_pixel(x, scanline);
        framebuffer[scanline * 160 + x] = SHADES[shade];
    }
}