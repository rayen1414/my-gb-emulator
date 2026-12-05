#pragma once
#include <SDL2/SDL.h>
#include <array>
#include <cstdint>

struct KeyBinding {
    const char* name;
    SDL_Keycode key;
    uint8_t     bit;
};

extern std::array<KeyBinding, 8> KEYMAP;

void save_keymap(const char* path);
void load_keymap(const char* path);
