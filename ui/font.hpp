#pragma once
#include <SDL2/SDL.h>

void draw_text(SDL_Renderer* r, const char* text, int x, int y, int scale);
int  text_width(const char* text, int scale);
void draw_text_centered(SDL_Renderer* r, const char* text, int cx, int y, int scale);
