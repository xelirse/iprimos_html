#ifndef UTIL_H
#define UTIL_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stddef.h>
#include <stdint.h>

void timing_init(void);
double now_ms(void);

int text_width(TTF_Font* f, const char* t);
void draw_text(SDL_Renderer* r, TTF_Font* f, const char* t,
               int x, int y, SDL_Color col, int align);
void fill_rect(SDL_Renderer* r, SDL_Rect rc, SDL_Color c);
void draw_card(SDL_Renderer* r, SDL_Rect rc, SDL_Color border, SDL_Color bg);

void format_number(const char* raw, int group_size, char* out, size_t out_size);
void format_duration(double ms, char* out, size_t out_size);
void format_duration_full(double ms, char* out, size_t out_size);
void format_datetime(uint64_t wms, char* out, size_t out_size);

#endif
