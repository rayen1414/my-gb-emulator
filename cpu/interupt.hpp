#pragma once
#include "../bus/bus.hpp"
class interupt
{
private:
    Bus& bus;
public:
    interupt(Bus& bus);
    int pending() const;//returns the index of the highest priority pending interrupt, or -1 if none are pending
    ~interupt();
};


