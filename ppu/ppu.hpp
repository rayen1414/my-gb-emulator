#include "bus/bus.hpp"

class ppu{
public:
    int ly=0;
    uint32_t accumulator = 0;
    Bus& bus;
    ppu(Bus& bus_ref);
    void update(uint8_t cycles);
private:
    void render();
};