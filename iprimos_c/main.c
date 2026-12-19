#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>
#include <stdint.h>

#include "app.h"
#include "fonts.h"
#include "util.h"
#include "config.h"
#include "events.h"
#include "ui.h"
#include "worker.h"
#include "sessions.h"
#include "blockstore.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    if (TTF_Init() != 0) return 1;

    timing_init();

    SDL_Window* win = SDL_CreateWindow(
        "Pi(x) sin Criba - C + SDL2",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1200, 680, SDL_WINDOW_SHOWN);
    if (!win) return 1;

    SDL_Renderer* ren = SDL_CreateRenderer(
        win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) return 1;

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    load_fonts();
    load_config();
    compute_layout(1200);

    sessions_init();
    g_session_autosave = app.chk_autosave ? 1 : 0;

    bool quit = false;

    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            handle_event(&e, &quit);
        }

        if (app.calculating && g_worker_done) {
            app.calculating = false;
            app.progress_visible = false;

            if (g_worker_mem_error) {
                app.last_exceeded = true;
            } else if (g_worker_cancelled) {
                app.comb_cancelled = true;
            } else {
                app.has_comb = true;
                app.time_comb = now_ms() - (double)g_worker_start_ms;
                app.time_fusion = app.time_comb;
                app.has_fusion = true;
            }

            if (g_thread) {
                SDL_WaitThread(g_thread, NULL);
                g_thread = NULL;
            }
        }

        draw_ui(ren, 1200);
        SDL_RenderPresent(ren);
    }

    if (g_thread) {
        g_cancel = 1;
        SDL_WaitThread(g_thread, NULL);
        g_thread = NULL;
    }

    if (g_resume_small) {
        bs_destroy(g_resume_small);
        g_resume_small = NULL;
    }
    if (g_resume_large) {
        bs_destroy(g_resume_large);
        g_resume_large = NULL;
    }

    save_config();

    TTF_Quit();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
