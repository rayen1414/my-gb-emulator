#pragma once
#include <SDL2/SDL.h>

enum MenuState { MENU_CLOSED, MENU_NAVIGATE, MENU_WAITING_FOR_KEY };

extern MenuState menu_state;
extern int menu_selection;

void draw_menu(SDL_Renderer* r);
