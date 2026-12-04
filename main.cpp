#include "bus/bus.hpp"
#include "cpu/cpu.hpp"
#include "cpu/interupt.hpp"
#include "timer/timer.hpp"
#include "debugger/debugger.hpp"
#include "ppu/ppu.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <fstream>

int main(int argc, char** argv) {
    std::printf("=== EMULATOR START ===\n");

    if (argc < 2) {
        std::printf("usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }
    std::printf("[1] ROM path: %s\n", argv[1]);

    std::ifstream rom_file(argv[1], std::ios::binary);
    if (!rom_file) {
        std::printf("Failed to open ROM file: %s\n", argv[1]);
        return 1;
    }

    Bus      bus;
    Timer    timer(bus);
    interupt intc(bus);
    gb       cpu(bus, intc);
    ppu      ppu(bus);
    bus.timer   = &timer;
    bus.ppu_ptr = &ppu;

    bus.read_rom(rom_file);
    std::printf("[2] ROM loaded\n");
    std::printf("    CPU start: PC=0x%04X SP=0x%04X\n", cpu.PC, cpu.SP);
    std::printf("    ROM[0x0100]=0x%02X (expect 0x31 = LD SP)\n", bus.readbyte(0x0100));
    std::printf("    ROM[0x0101]=0x%02X (expect 0xFE = SP low)\n", bus.readbyte(0x0101));
    std::printf("    ROM[0x0102]=0x%02X (expect 0xFF = SP high)\n", bus.readbyte(0x0102));
    std::printf("    ROM[0x0103]=0x%02X (expect 0x21 = LD HL)\n", bus.readbyte(0x0103));

    // Direct VRAM write/read test
    bus.writebyte(0x8000, 0xAB);
    std::printf("[3] VRAM write/read test: wrote 0xAB, read 0x%02X (expect 0xAB)\n",
                bus.readbyte(0x8000));
    bus.writebyte(0x8000, 0x00);  // reset

    // Register routing test
    bus.writebyte(0xFF40, 0x91);
    std::printf("[4] LCDC write/read: wrote 0x91, read 0x%02X (expect 0x91)\n",
                bus.readbyte(0xFF40));
    std::printf("    PPU lcdc member: 0x%02X\n", ppu.lcdc);

    // ── SDL init ──
    std::printf("[5] SDL init...\n");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Game Boy",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        160 * 4, 144 * 4,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    std::printf("[5a] SDL window created\n");

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::printf("[5b] SDL renderer created\n");

    SDL_Texture* texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        160, 144
    );
    if (!texture) {
        std::fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::printf("[5c] SDL texture created\n");

    auto cleanup = [&]() {
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    };

    // ── Step-by-step CPU trace (first 10 instructions) ──
    std::printf("[6] First 10 CPU steps:\n");
    for (int i = 0; i < 10; i++) {
        uint16_t before_pc = cpu.PC;
        uint8_t cy = cpu.cpuloop();
        timer.update(cy);
        ppu.update(cy);
        std::printf("    step %2d: PC=0x%04X -> 0x%04X  cy=%2d  AF=%04X BC=%04X DE=%04X HL=%04X SP=%04X\n",
                    i, before_pc, cpu.PC, cy,
                    cpu.af.combo, cpu.bc.combo, cpu.de.combo,
                    cpu.hl.combo, cpu.SP);
    }

    // ── Main loop ──
    std::printf("[7] Main loop start (200M steps)\n");
    uint8_t prev_ly = ppu.ly;
    int frame_count = 0;

    for (long long i = 0; i < 200'000'000; i++) {
        uint8_t cy = cpu.cpuloop();
        timer.update(cy);
        ppu.update(cy);

        // Periodic state checkpoints
        if (i == 1000 || i == 10000 || i == 100000 || i == 1000000) {
            std::printf("\n    [checkpoint @ step %lld]\n", i);
            std::printf("      CPU: PC=0x%04X SP=0x%04X AF=%04X BC=%04X DE=%04X HL=%04X halted=%d\n",
                        cpu.PC, cpu.SP, cpu.af.combo, cpu.bc.combo,
                        cpu.de.combo, cpu.hl.combo, cpu.halted);
            std::printf("      PPU: ly=%d lcdc=0x%02X scx=%d scy=%d bgp=0x%02X\n",
                        ppu.ly, ppu.lcdc, ppu.scx, ppu.scy, ppu.bgp);
            std::printf("      VRAM: [0x8000]=0x%02X [0x8010]=0x%02X [0x9800]=0x%02X [0x9801]=0x%02X [0x9BFF]=0x%02X\n",
                        bus.readbyte(0x8000), bus.readbyte(0x8010),
                        bus.readbyte(0x9800), bus.readbyte(0x9801),
                        bus.readbyte(0x9BFF));
        }

        // Frame blit
        if (ppu.ly == 0 && prev_ly != 0) {
            frame_count++;
            if (frame_count == 1 || frame_count == 2) {
                std::printf("\n    [frame %d @ step %lld]\n", frame_count, i);
                std::printf("      framebuffer[0]    = 0x%08X\n", ppu.framebuffer[0]);
                std::printf("      framebuffer[8]    = 0x%08X\n", ppu.framebuffer[8]);
                std::printf("      framebuffer[100]  = 0x%08X\n", ppu.framebuffer[100]);
                std::printf("      framebuffer[160]  = 0x%08X\n", ppu.framebuffer[160]);
                std::printf("      framebuffer[160*100] = 0x%08X\n", ppu.framebuffer[160*100]);
            }

            SDL_UpdateTexture(texture, NULL, ppu.framebuffer, 160 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
        }
        prev_ly = ppu.ly;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                std::printf("\n[8] Window closed at step %lld\n", i);
                std::printf("    Final PC=0x%04X halted=%d\n", cpu.PC, cpu.halted);
                std::printf("    Final VRAM[0x8000]=0x%02X VRAM[0x9800]=0x%02X\n",
                            bus.readbyte(0x8000), bus.readbyte(0x9800));
                cleanup();
                return 0;
            }
        }

        if (bus.serial_output.find("Passed") != std::string::npos ||
            bus.serial_output.find("Failed") != std::string::npos) {
            std::printf("\n[9] Serial verdict found: %s\n", bus.serial_output.c_str());
            cleanup();
            return 0;
        }
    }

    std::printf("\n[10] TIMEOUT at 200M steps\n");
    std::printf("    Final PC=0x%04X SP=0x%04X halted=%d\n",
                cpu.PC, cpu.SP, cpu.halted);
    std::printf("    Final PPU: ly=%d lcdc=0x%02X scx=%d scy=%d bgp=0x%02X\n",
                ppu.ly, ppu.lcdc, ppu.scx, ppu.scy, ppu.bgp);
    std::printf("    Final VRAM: [0x8000]=0x%02X [0x8010]=0x%02X [0x9800]=0x%02X [0x9801]=0x%02X\n",
                bus.readbyte(0x8000), bus.readbyte(0x8010),
                bus.readbyte(0x9800), bus.readbyte(0x9801));
    std::printf("    Final framebuffer[0] = 0x%08X\n", ppu.framebuffer[0]);
    cleanup();
    return 1;
}