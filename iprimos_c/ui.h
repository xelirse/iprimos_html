#ifndef UI_H
#define UI_H

#include <SDL2/SDL.h>

void draw_input(SDL_Renderer* r);
void draw_context_menu(SDL_Renderer* r);
void draw_ram_dropdown(SDL_Renderer* r);
void draw_ui(SDL_Renderer* r, int win_w);

#endif
