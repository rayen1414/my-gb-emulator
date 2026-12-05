#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "ppu/ppu.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <fstream>
#include <string>

// KEYMAP
// Edit defaults here. Live remapping via F1 menu saves to keymap.txt.


struct KeyBinding {
    const char* name;
    SDL_Keycode key;
    uint8_t     bit;
};

static KeyBinding KEYMAP[] = {
    { "Right",   SDLK_RIGHT,     0x01 },
    { "Left",    SDLK_LEFT,      0x02 },
    { "Up",      SDLK_UP,        0x04 },
    { "Down",    SDLK_DOWN,      0x08 },
    { "A",       SDLK_z,         0x10 },
    { "B",       SDLK_x,         0x20 },
    { "Select",  SDLK_BACKSPACE, 0x40 },
    { "Start",   SDLK_RETURN,    0x80 },
};
static const int KEYMAP_SIZE = sizeof(KEYMAP) / sizeof(KEYMAP[0]);

// SETTINGS 

enum MenuState {
    MENU_CLOSED,
    MENU_NAVIGATE,
    MENU_WAITING_FOR_KEY,
};

static MenuState menu_state = MENU_CLOSED;
static int menu_selection = 0;

static void print_menu() {
    std::printf("\n=== SETTINGS (F1 to close) ===\n");
    for (int i = 0; i < KEYMAP_SIZE; i++) {
        const char* arrow = (i == menu_selection) ? "> " : "  ";
        std::printf("%s%-8s : %s\n", arrow, KEYMAP[i].name, SDL_GetKeyName(KEYMAP[i].key));
    }
    if (menu_state == MENU_WAITING_FOR_KEY) {
        std::printf("\nPress a key to bind to '%s'  (Esc to cancel)\n", KEYMAP[menu_selection].name);
    } else {
        std::printf("\nUp/Down: navigate   Enter: rebind   Esc: close\n");
    }
    std::fflush(stdout);
}

static void save_keymap(const char* path) {
    std::ofstream f(path);
    if (!f) return;
    for (int i = 0; i < KEYMAP_SIZE; i++)
        f << KEYMAP[i].name << "=" << SDL_GetKeyName(KEYMAP[i].key) << "\n";
}

static void load_keymap(const char* path) {
    std::ifstream f(path);
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string name    = line.substr(0, eq);
        std::string keyname = line.substr(eq + 1);
        for (int i = 0; i < KEYMAP_SIZE; i++) {
            if (name == KEYMAP[i].name) {
                SDL_Keycode kc = SDL_GetKeyFromName(keyname.c_str());
                if (kc != SDLK_UNKNOWN) KEYMAP[i].key = kc;
                break;
            }
        }
    }
}

// EMULATOR

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }
    std::ifstream rom_file(argv[1], std::ios::binary);
    if (!rom_file) {
        std::printf("Failed to open ROM: %s\n", argv[1]);
        return 1;
    }

    Bus      bus;
    Timer    timer(bus);
    interupt intc(bus);
    gb       cpu(bus, intc);
    ppu      ppu_obj(bus);
    bus.timer   = &timer;
    bus.ppu_ptr = &ppu_obj;
    bus.read_rom(rom_file);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    load_keymap("keymap.txt");
    std::printf("[INFO] Press F1 to open settings menu\n\n");

    SDL_Window* window = SDL_CreateWindow(
        "Game Boy",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        160 * 4, 144 * 4,
        SDL_WINDOW_SHOWN
    );
    if (!window) { std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) { std::fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 160, 144);
    if (!texture) { std::fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError()); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    auto cleanup = [&]() {
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    };

    uint8_t prev_ly = ppu_obj.ly;
    bool running = true;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            }
            else if (e.type == SDL_KEYDOWN) {
                // F1 always toggles menu
                if (e.key.keysym.sym == SDLK_F1) {
                    if (menu_state == MENU_CLOSED) {
                        menu_state = MENU_NAVIGATE;
                        menu_selection = 0;
                        bus.joyp_state = 0x00;   // clear to avoid stuck keys
                        print_menu();
                    } else {
                        menu_state = MENU_CLOSED;
                        std::printf("\n=== SETTINGS CLOSED ===\n\n");
                    }
                    continue;
                }

                if (menu_state == MENU_NAVIGATE) {
                    if (e.key.keysym.sym == SDLK_UP) {
                        menu_selection = (menu_selection - 1 + KEYMAP_SIZE) % KEYMAP_SIZE;
                        print_menu();
                    }
                    else if (e.key.keysym.sym == SDLK_DOWN) {
                        menu_selection = (menu_selection + 1) % KEYMAP_SIZE;
                        print_menu();
                    }
                    else if (e.key.keysym.sym == SDLK_RETURN) {
                        menu_state = MENU_WAITING_FOR_KEY;
                        print_menu();
                    }
                    else if (e.key.keysym.sym == SDLK_ESCAPE) {
                        menu_state = MENU_CLOSED;
                        std::printf("\n=== SETTINGS CLOSED ===\n\n");
                    }
                    continue;
                }

                if (menu_state == MENU_WAITING_FOR_KEY) {
                    if (e.key.keysym.sym == SDLK_ESCAPE) {
                        menu_state = MENU_NAVIGATE;
                        print_menu();
                    } else {
                        KEYMAP[menu_selection].key = e.key.keysym.sym;
                        save_keymap("keymap.txt");
                        menu_state = MENU_NAVIGATE;
                        print_menu();
                    }
                    continue;
                }

                // Normal joypad (menu closed)
                for (int i = 0; i < KEYMAP_SIZE; i++) {
                    if (e.key.keysym.sym == KEYMAP[i].key) {
                        uint8_t old = bus.joyp_state;
                        bus.joyp_state |= KEYMAP[i].bit;
                        if (old != bus.joyp_state) {
                            uint8_t f = bus.readbyte(0xFF0F);
                            bus.writebyte(0xFF0F, f | 0x10);
                        }
                        break;
                    }
                }
            }
            else if (e.type == SDL_KEYUP) {
                // Releases always processed (even in menu, to avoid stuck keys)
                for (int i = 0; i < KEYMAP_SIZE; i++) {
                    if (e.key.keysym.sym == KEYMAP[i].key) {
                        uint8_t old = bus.joyp_state;
                        bus.joyp_state &= ~KEYMAP[i].bit;
                        if (old != bus.joyp_state) {
                            uint8_t f = bus.readbyte(0xFF0F);
                            bus.writebyte(0xFF0F, f | 0x10);
                        }
                        break;
                    }
                }
            }
        }

        uint8_t cy = cpu.cpuloop();
        timer.update(cy);
        bus.tick_ppu(cy);

        if (ppu_obj.ly == 0 && prev_ly != 0) {
            SDL_UpdateTexture(texture, NULL, ppu_obj.framebuffer, 160 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            SDL_Delay(16);
        }
        prev_ly = ppu_obj.ly;

        if (bus.serial_output.find("Passed") != std::string::npos ||
            bus.serial_output.find("Failed") != std::string::npos) {
            std::printf("%s", bus.serial_output.c_str());
            running = false;
        }
    }

    cleanup();
    return 0;
}