#include "ppu/ppu.hpp"

ppu::ppu(Bus& bus_ref) : bus(bus_ref) {}

void ppu::update(uint8_t cy) {
    accumulator += cy;
    while (accumulator >= 456) {
        accumulator -= 456;
        ly++;
        if (ly == 144) {
            uint8_t f = bus.readbyte(0xFF0F);
            bus.writebyte(0xFF0F, f | 0x01);
        }
        if (ly == 154) ly = 0;
    }
}