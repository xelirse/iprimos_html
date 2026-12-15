#ifndef FONTS_H
#define FONTS_H

#include <SDL2/SDL_ttf.h>

extern TTF_Font *F_TITLE, *F_H2, *F_SUB, *F_BODY, *F_MONO, *F_MONO_SM, *F_MONO_LG;

void load_fonts(void);

#endif
