#include "ppu.hpp"
#include "bus/bus.hpp"

ppu::ppu(Bus& bus_ref) : bus(bus_ref) {}

void ppu::update(uint8_t cy) {
    if (!(lcdc & 0x80)) {
        ly = 0;
        return;
    }

    accumulator += cy;
    while (accumulator >= 456) {
        accumulator -= 456;

        if (ly < 144) {
            render_scanline(ly);
        }

        ly++;

        if (ly == 144) {
            uint8_t f = bus.readbyte(0xFF0F);
            bus.writebyte(0xFF0F, f | 0x01);
        }
        if (ly == 154) {
            ly = 0;
        }
    }
}

uint8_t ppu::bg_pixel(int x, int y) {
    int bg_x = (x + scx) & 0xFF;
    int bg_y = (y + scy) & 0xFF;

    int tile_col = bg_x / 8;
    int tile_row = bg_y / 8;
    int within_x = bg_x % 8;
    int within_y = bg_y % 8;

    uint16_t tilemap_base = (lcdc & 0x08) ? 0x1C00 : 0x1800;
    uint8_t tile_index = vram[tilemap_base + tile_row * 32 + tile_col];

    uint16_t tile_data_addr = (lcdc & 0x10)
        ? tile_index * 16
        : 0x1000 + static_cast<int8_t>(tile_index) * 16;

    uint8_t low_byte  = vram[tile_data_addr + within_y * 2];
    uint8_t high_byte = vram[tile_data_addr + within_y * 2 + 1];

    int bit = 7 - within_x;
    int lo  = (low_byte  >> bit) & 1;
    int hi  = (high_byte >> bit) & 1;
    uint8_t color_index = (hi << 1) | lo;

    uint8_t shade = (bgp >> (color_index * 2)) & 0x3;
    return shade;
}

void ppu::render_scanline(int scanline) {
    if (!(lcdc & 0x80)) {
        for (int x = 0; x < 160; ++x)
            framebuffer[scanline * 160 + x] = SHADES[0];
        return;
    }

    if (lcdc & 0x01) {
        for (int x = 0; x < 160; ++x) {
            uint8_t shade = bg_pixel(x, scanline);
            framebuffer[scanline * 160 + x] = SHADES[shade];
        }
    } else {
        for (int x = 0; x < 160; ++x)
            framebuffer[scanline * 160 + x] = SHADES[0];
    }

    if (!(lcdc & 0x02)) return;

    for (int i = 0; i < 40; i++) {
        uint8_t sprite_y = oam[i * 4 + 0];
        uint8_t sprite_x = oam[i * 4 + 1];
        uint8_t tile     = oam[i * 4 + 2];
        uint8_t attr     = oam[i * 4 + 3];

        if (sprite_y == 0) continue;

        int screen_y = (int)sprite_y - 16;
        int screen_x = (int)sprite_x - 8;

        if (scanline < screen_y || scanline >= screen_y + 8) continue;

        int row = scanline - screen_y;
        if (attr & 0x40) row = 7 - row;

        uint16_t tile_data_addr = tile * 16 + row * 2;
        uint8_t low_byte  = vram[tile_data_addr];
        uint8_t high_byte = vram[tile_data_addr + 1];

        uint8_t palette = (attr & 0x10) ? obp1 : obp0;

        for (int col = 0; col < 8; col++) {
            int px = screen_x + col;
            if (px < 0 || px >= 160) continue;

            int bit = (attr & 0x20) ? col : (7 - col);

            int lo = (low_byte  >> bit) & 1;
            int hi = (high_byte >> bit) & 1;
            int color_index = (hi << 1) | lo;

            if (color_index == 0) continue;

            uint8_t shade = (palette >> (color_index * 2)) & 0x3;
            framebuffer[scanline * 160 + px] = SHADES[shade];
        }
    }
}