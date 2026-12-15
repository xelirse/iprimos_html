#include "fonts.h"
#include <stddef.h>

TTF_Font *F_TITLE, *F_H2, *F_SUB, *F_BODY, *F_MONO, *F_MONO_SM, *F_MONO_LG;

static TTF_Font* load_font_any(const char** paths, int size) {
    for (int i = 0; paths[i]; i++) {
        TTF_Font* f = TTF_OpenFont(paths[i], size);
        if (f) return f;
    }
    return NULL;
}

void load_fonts(void) {
    static const char* sans[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/Library/Fonts/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:/Windows/Fonts/arial.ttf",
        "./DejaVuSans.ttf",
        NULL
    };
    static const char* mono[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/Library/Fonts/DejaVuSansMono.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "./DejaVuSansMono.ttf",
        NULL
    };

    F_TITLE   = load_font_any(sans, 24);
    F_H2      = load_font_any(sans, 17);
    F_SUB     = load_font_any(sans, 12);
    F_BODY    = load_font_any(sans, 14);
    F_MONO    = load_font_any(mono, 16);
    F_MONO_SM = load_font_any(mono, 12);
    F_MONO_LG = load_font_any(mono, 20);

    if (!F_TITLE)   F_TITLE   = F_BODY;
    if (!F_MONO)    F_MONO    = F_BODY;
    if (!F_MONO_SM) F_MONO_SM = F_SUB;
    if (!F_MONO_LG) F_MONO_LG = F_MONO;
}
