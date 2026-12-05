#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "ppu/ppu.hpp"
#include "ui/font.hpp"
#include "ui/menu.hpp"
#include "input/keymap.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <fstream>
#include <string>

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

    SDL_Window* window = SDL_CreateWindow(
        "Game Boy",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        160 * 4, 144 * 4, SDL_WINDOW_SHOWN);
    if (!window) { std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) { std::fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, 160, 144);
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
                if (menu_state == MENU_WAITING_FOR_KEY) {
                    if (e.key.keysym.sym == SDLK_ESCAPE) {
                        menu_state = MENU_NAVIGATE;
                    } else {
                        KEYMAP[menu_selection].key = e.key.keysym.sym;
                        save_keymap("keymap.txt");
                        menu_state = MENU_NAVIGATE;
                    }
                    continue;
                }

                if (e.key.keysym.sym == SDLK_F1) {
                    if (menu_state == MENU_CLOSED) {
                        menu_state = MENU_NAVIGATE;
                        menu_selection = 0;
                        bus.joyp_state = 0x00;
                    } else {
                        menu_state = MENU_CLOSED;
                    }
                    continue;
                }

                if (menu_state == MENU_NAVIGATE) {
                    if (e.key.keysym.sym == SDLK_UP) {
                        menu_selection = (menu_selection - 1 + (int)KEYMAP.size()) % (int)KEYMAP.size();
                    }
                    else if (e.key.keysym.sym == SDLK_DOWN) {
                        menu_selection = (menu_selection + 1) % (int)KEYMAP.size();
                    }
                    else if (e.key.keysym.sym == SDLK_RETURN) {
                        menu_state = MENU_WAITING_FOR_KEY;
                    }
                    else if (e.key.keysym.sym == SDLK_ESCAPE) {
                        menu_state = MENU_CLOSED;
                    }
                    continue;
                }

                for (auto& b : KEYMAP) {
                    if (e.key.keysym.sym == b.key) {
                        uint8_t old = bus.joyp_state;
                        bus.joyp_state |= b.bit;
                        if (old != bus.joyp_state) {
                            uint8_t f = bus.readbyte(0xFF0F);
                            bus.writebyte(0xFF0F, f | 0x10);
                        }
                        break;
                    }
                }
            }
            else if (e.type == SDL_KEYUP) {
                for (auto& b : KEYMAP) {
                    if (e.key.keysym.sym == b.key) {
                        uint8_t old = bus.joyp_state;
                        bus.joyp_state &= ~b.bit;
                        if (old != bus.joyp_state) {
                            uint8_t f = bus.readbyte(0xFF0F);
                            bus.writebyte(0xFF0F, f | 0x10);
                        }
                        break;
                    }
                }
            }
        }

        if (menu_state == MENU_CLOSED) {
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
        } else {
            SDL_UpdateTexture(texture, NULL, ppu_obj.framebuffer, 160 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            draw_menu(renderer);
            SDL_RenderPresent(renderer);
            SDL_Delay(16);
        }

        if (bus.serial_output.find("Passed") != std::string::npos ||
            bus.serial_output.find("Failed") != std::string::npos) {
            std::printf("%s", bus.serial_output.c_str());
            running = false;
        }
    }

    cleanup();
    return 0;
}
