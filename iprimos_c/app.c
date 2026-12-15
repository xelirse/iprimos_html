#include "app.h"

AppState app;
Layout L;

const int RAM_OPTIONS[] = {2, 4, 8, 16, 32, 64, 128, 256, 512};
const int N_RAM_OPTIONS = 9;

void compute_layout(int win_w) {
    int margin = 20;
    int content_x = margin;
    int content_w = win_w - 2 * margin;

    L.input = (SDL_Rect){ content_x + 10, 88, 480, 30 };
    L.ram   = (SDL_Rect){ content_x + 500, 88, 140, 30 };

    L.chk_exp      = (SDL_Rect){ content_x + 10, 132, 95,  20 };
    L.chk_comb     = (SDL_Rect){ content_x + 115, 132, 120, 20 };
    L.chk_fusion   = (SDL_Rect){ content_x + 245, 132, 80,  20 };
    L.chk_grouping = (SDL_Rect){ content_x + 335, 132, 145, 20 };

    L.btn_calc   = (SDL_Rect){ content_x + content_w - 160, 88, 160, 30 };
    L.btn_cancel = L.btn_calc;
}
