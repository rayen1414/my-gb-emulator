#include "interupt.hpp"

interupt::interupt(Bus& bus) : bus(bus)
{
}
int interupt::pending() const
{
    uint8_t ie  = bus.readbyte(0xFFFF);       // ie register is at 0xFFFF(if the interrupt enable flag is set, this register is used to enable/disable specific interrupts)
    uint8_t iff = bus.readbyte(0xFF0F);     // iff register is at 0xFF0F
    uint8_t mask = ie & iff & 0x1F;
    if (mask == 0) return -1;
    for (int i = 0; i < 5; i++)
        if (mask & (1 << i)) return i;
    return -1;
}
interupt::~interupt()
{
}