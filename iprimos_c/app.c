#include "app.h"

AppState app;
Layout L;

const int RAM_OPTIONS[] = {2, 4, 8, 16, 32, 64, 128, 256, 512};
const int N_RAM_OPTIONS = 9;

const int AUTOSAVE_MINUTES[] = {15, 30, 60, 180, 360, 720};
const int N_AUTOSAVE_OPTIONS = 6;

void compute_layout(int win_w) {
    int margin = 20;
    int content_x = margin;
    int content_w = win_w - 2 * margin;

    L.tab_calc     = (SDL_Rect){ content_x,       58, 130, 28 };
    L.tab_sessions = (SDL_Rect){ content_x + 132, 58, 130, 28 };

    L.input = (SDL_Rect){ content_x + 10, 120, 480, 30 };
    L.ram   = (SDL_Rect){ content_x + 500, 120, 140, 30 };

    L.chk_exp      = (SDL_Rect){ content_x + 10, 164, 95,  20 };
    L.chk_comb     = (SDL_Rect){ content_x + 115, 164, 120, 20 };
    L.chk_fusion   = (SDL_Rect){ content_x + 245, 164, 80,  20 };
    L.chk_grouping = (SDL_Rect){ content_x + 335, 164, 145, 20 };

    L.btn_calc   = (SDL_Rect){ content_x + content_w - 160, 120, 160, 30 };
    L.btn_cancel = L.btn_calc;

    /* Pestaña de sesiones */
    L.chk_autosave     = (SDL_Rect){ content_x + 20, 112, 180, 24 };
    L.autosave_select  = (SDL_Rect){ content_x + 210, 108, 160, 28 };
    L.btn_free_session = (SDL_Rect){ content_x + content_w - 470, 108, 210, 32 };
    L.btn_save_session = (SDL_Rect){ content_x + content_w - 240, 108, 220, 32 };

    for (int i = 0; i < MAX_SESSION_ITEMS; i++) {
        L.session_items[i] = (SDL_Rect){ content_x + 10, 196 + i * 62, content_w - 20, 54 };
    }
}
