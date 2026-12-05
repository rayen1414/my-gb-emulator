#include "ui/menu.hpp"
#include "ui/font.hpp"
#include "input/keymap.hpp"
#include <cstdio>
#include <cstddef>

MenuState menu_state = MENU_CLOSED;
int menu_selection = 0;

void draw_menu(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 210);
    SDL_Rect full = { 0, 0, 640, 576 };
    SDL_RenderFillRect(r, &full);

    SDL_SetRenderDrawColor(r, 220, 200, 0, 255);
    draw_text_centered(r, "SETTINGS", 320, 40, 3);

    SDL_SetRenderDrawColor(r, 150, 150, 150, 255);
    draw_text_centered(r, "F1 TO CLOSE", 320, 90, 1);

    int y = 140;
    for (std::size_t i = 0; i < KEYMAP.size(); i++) {
        bool selected = ((int)i == menu_selection);

        if (selected) {
            SDL_SetRenderDrawColor(r, 220, 200, 0, 255);
            SDL_Rect hl = { 60, y - 6, 520, 26 };
            SDL_RenderFillRect(r, &hl);
            SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        } else {
            SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        }

        char line[64];
        std::snprintf(line, sizeof(line), "%s : %s",
                      KEYMAP[i].name, SDL_GetKeyName(KEYMAP[i].key));
        draw_text(r, line, 80, y, 2);

        y += 32;
    }

    SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
    if (menu_state == MENU_WAITING_FOR_KEY) {
        char hint[64];
        std::snprintf(hint, sizeof(hint), "PRESS A KEY FOR %s", KEYMAP[menu_selection].name);
        draw_text_centered(r, hint, 320, 500, 2);
        SDL_SetRenderDrawColor(r, 150, 150, 150, 255);
        draw_text_centered(r, "ESC TO CANCEL", 320, 540, 1);
    } else {
        draw_text_centered(r, "UP DOWN NAV   ENTER REBIND   ESC CLOSE", 320, 500, 1);
    }
}
