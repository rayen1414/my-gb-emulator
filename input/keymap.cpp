#include "input/keymap.hpp"
#include <fstream>
#include <string>

std::array<KeyBinding, 8> KEYMAP = {{
    { "Right",   SDLK_RIGHT,     0x01 },
    { "Left",    SDLK_LEFT,      0x02 },
    { "Up",      SDLK_UP,        0x04 },
    { "Down",    SDLK_DOWN,      0x08 },
    { "A",       SDLK_z,         0x10 },
    { "B",       SDLK_x,         0x20 },
    { "Select",  SDLK_BACKSPACE, 0x40 },
    { "Start",   SDLK_RETURN,    0x80 },
}};

void save_keymap(const char* path) {
    std::ofstream f(path);
    if (!f) return;
    for (const auto& b : KEYMAP)
        f << b.name << "=" << SDL_GetKeyName(b.key) << "\n";
}

void load_keymap(const char* path) {
    std::ifstream f(path);
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string name    = line.substr(0, eq);
        std::string keyname = line.substr(eq + 1);
        for (auto& b : KEYMAP) {
            if (name == b.name) {
                SDL_Keycode kc = SDL_GetKeyFromName(keyname.c_str());
                if (kc != SDLK_UNKNOWN) b.key = kc;
                break;
            }
        }
    }
}
