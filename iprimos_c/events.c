#include "events.h"
#include "app.h"
#include "worker.h"
#include "math_ops.h"
#include "input.h"
#include "config.h"
#include "fonts.h"
#include "util.h"
#include "sessions.h"
#include "blockstore.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <time.h>

void start_calculation(void) {
    if (app.inp.text[0] == 0) return;

    app.has_exp = false;
    app.has_comb = false;
    app.has_fusion = false;
    app.last_exceeded = false;
    app.comb_cancelled = false;
    app.res_exp[0] = 0;
    app.res_exp_inf[0] = 0;
    app.res_exp_sup[0] = 0;
    app.time_exp = 0.0;
    app.time_comb = 0.0;
    app.time_fusion = 0.0;
    app.has_exp_val = false;
    app.exp_err = 0.0;

    bool need_explicit = app.chk_exp || app.chk_fusion || app.chk_comb;
    if (need_explicit) {
        double t0 = now_ms();
        explicit_formula(app.inp.text,
                         app.res_exp, sizeof(app.res_exp),
                         app.res_exp_inf, sizeof(app.res_exp_inf),
                         app.res_exp_sup, sizeof(app.res_exp_sup),
                         &app.exp_err);
        app.time_exp = now_ms() - t0;

        app.exp_val = strtod(app.res_exp, NULL);
        app.has_exp_val = true;

        if (app.chk_exp || app.chk_fusion) {
            app.has_exp = true;
        }
    }

    bool is_too_big_for_uint64 = false;
    size_t len = strlen(app.inp.text);

    if (len > 20) {
        is_too_big_for_uint64 = true;
    } else if (len == 20) {
        if (strcmp(app.inp.text, "18446744073709551615") > 0) {
            is_too_big_for_uint64 = true;
        }
    }

    if (is_too_big_for_uint64) {
        app.last_exceeded = true;
        app.has_comb = false;
        return;
    }

    errno = 0;
    unsigned long long xn = strtoull(app.inp.text, NULL, 10);
    if (errno || xn < 2) {
        app.last_exceeded = true;
        app.has_comb = false;
        return;
    }

    if (g_resume_valid &&
        (g_comb_n != (uint64_t)xn || !g_resume_small || !g_resume_large)) {
        if (g_resume_small) bs_destroy(g_resume_small);
        if (g_resume_large) bs_destroy(g_resume_large);
        g_resume_small = NULL;
        g_resume_large = NULL;
        g_resume_valid = 0;
    }

    if (!g_resume_valid) {
        double r_est = sqrt((double)xn);
        double ram_limit = (double)RAM_OPTIONS[app.ram_selected]
                           * 1024.0 * 1024.0 * 1024.0;
        double ram_needed_uncompressed = r_est * 16.0;

        if (ram_needed_uncompressed > ram_limit * 16.0) {
            app.last_exceeded = true;
            app.has_comb = false;
            return;
        }

        g_comb_n = (uint64_t)xn;
        g_prog_cur = 0;
        g_prog_max = 1;
        g_comb_partial = (uint64_t)xn - 1;
        g_comb_result = 0;
    } else {
        if (g_prog_max <= 1 && g_resume_small) {
            uint64_t ent = bs_entries(g_resume_small);
            if (ent > 1) g_prog_max = ent - 1;
        }
        g_comb_result = 0;
    }

    g_ram_limit = (uint64_t)RAM_OPTIONS[app.ram_selected]
                  * 1024ULL * 1024ULL * 1024ULL;

    g_cancel = 0;
    g_worker_done = 0;
    g_worker_cancelled = 0;
    g_worker_mem_error = 0;
    g_worker_start_ms = (uint64_t)now_ms();
    g_start_wall_ms = (uint64_t)time(NULL) * 1000ULL;
    g_session_autosave = app.chk_autosave ? 1 : 0;
    g_last_autosave_ms = (uint64_t)time(NULL) * 1000ULL;
    g_save_requested = 0;

    app.calculating = true;
    app.progress_visible = true;

    g_thread = SDL_CreateThread(comb_worker, "comb", &g_comb_n);
}

void menu_action(int action) {
    if (action == 0) cut_to_clip(&app.inp);
    else if (action == 1) copy_to_clip(&app.inp);
    else if (action == 2) paste_from_clip(&app.inp);
    else if (action == 3) {
        app.inp.sel_start = 0;
        app.inp.sel_end = (int)strlen(app.inp.text);
        app.inp.has_sel = true;
    }
    app.menu.visible = false;
}

void handle_click(SDL_Event* e) {
    int mx = e->button.x;
    int my = e->button.y;

    /* Menú contextual de texto */
    if (app.menu.visible) {
        if (e->button.button == SDL_BUTTON_LEFT) {
            int item_h = 24;
            int rel_y = my - app.menu.y - 1;
            if (mx >= app.menu.x && mx <= app.menu.x + 140 &&
                rel_y >= 0 && rel_y < 4 * item_h) {
                menu_action(rel_y / item_h);
                return;
            } else {
                app.menu.visible = false;
            }
        } else {
            app.menu.visible = false;
        }
    }

    /* Menú desplegable de RAM */
    if (app.ram_menu_open) {
        int item_h = 28;
        int rel_y = my - (L.ram.y + L.ram.h);
        if (e->button.button == SDL_BUTTON_LEFT &&
            mx >= L.ram.x && mx <= L.ram.x + L.ram.w &&
            rel_y >= 0 && rel_y < N_RAM_OPTIONS * item_h) {
            app.ram_selected = rel_y / item_h;
            save_config();
            app.ram_menu_open = false;
            return;
        } else {
            app.ram_menu_open = false;
        }
    }

    if (e->button.button == SDL_BUTTON_LEFT) {
        /* Pestañas */
        if (mx >= L.tab_calc.x && mx < L.tab_calc.x + L.tab_calc.w &&
            my >= L.tab_calc.y && my < L.tab_calc.y + L.tab_calc.h) {
            app.active_tab = 0;
            app.input_focused = false;
            app.autosave_menu_open = false;
            SDL_StopTextInput();
            save_config();
            return;
        }

        if (mx >= L.tab_sessions.x && mx < L.tab_sessions.x + L.tab_sessions.w &&
            my >= L.tab_sessions.y && my < L.tab_sessions.y + L.tab_sessions.h) {
            app.active_tab = 1;
            app.input_focused = false;
            app.autosave_menu_open = false;
            SDL_StopTextInput();
            app.session_count = sessions_list(app.session_files,
                                              app.session_labels,
                                              MAX_SESSION_ITEMS);
            save_config();
            return;
        }

        /* Pestaña Sesiones */
        if (app.active_tab == 1) {
            /* Checkbox autosave */
            if (mx >= L.chk_autosave.x &&
                mx < L.chk_autosave.x + L.chk_autosave.w &&
                my >= L.chk_autosave.y &&
                my < L.chk_autosave.y + L.chk_autosave.h) {
                app.chk_autosave = !app.chk_autosave;
                g_session_autosave = app.chk_autosave ? 1 : 0;
                save_config();
                return;
            }

            /* Select de intervalo */
            bool in_select =
                (mx >= L.autosave_select.x &&
                 mx < L.autosave_select.x + L.autosave_select.w &&
                 my >= L.autosave_select.y &&
                 my < L.autosave_select.y + L.autosave_select.h);

            if (in_select) {
                app.autosave_menu_open = !app.autosave_menu_open;
                return;
            }

            if (app.autosave_menu_open) {
                int item_h = 26;
                int rel_y = my - (L.autosave_select.y + L.autosave_select.h);
                if (mx >= L.autosave_select.x &&
                    mx <= L.autosave_select.x + L.autosave_select.w &&
                    rel_y >= 0 && rel_y < N_AUTOSAVE_OPTIONS * item_h) {
                    int idx = rel_y / item_h;
                    if (idx < 0) idx = 0;
                    if (idx >= N_AUTOSAVE_OPTIONS) idx = N_AUTOSAVE_OPTIONS - 1;
                    app.autosave_idx = idx;
                    g_autosave_interval_ms =
                        (uint64_t)AUTOSAVE_MINUTES[app.autosave_idx] * 60ULL * 1000ULL;
                    save_config();
                    app.autosave_menu_open = false;
                    return;
                }

                /* Clic fuera del menú: cerrarlo y consumir el clic */
                app.autosave_menu_open = false;
                return;
            }

            /* Botón Liberar sesión */
            if (mx >= L.btn_free_session.x &&
                mx < L.btn_free_session.x + L.btn_free_session.w &&
                my >= L.btn_free_session.y &&
                my < L.btn_free_session.y + L.btn_free_session.h) {

                if (app.calculating) {
                    snprintf(app.session_status, sizeof(app.session_status),
                             "Cancele el cálculo antes de liberar la sesión.");
                    return;
                }

                if (g_resume_small) {
                    bs_destroy(g_resume_small);
                    g_resume_small = NULL;
                }
                if (g_resume_large) {
                    bs_destroy(g_resume_large);
                    g_resume_large = NULL;
                }
                g_resume_valid = 0;
                g_resume_p = 0;

                snprintf(app.session_status, sizeof(app.session_status),
                         "Sesión liberada (RAM recuperada).");
                return;
            }

            /* Botón Guardar sesión ahora */
            if (mx >= L.btn_save_session.x &&
                mx < L.btn_save_session.x + L.btn_save_session.w &&
                my >= L.btn_save_session.y &&
                my < L.btn_save_session.y + L.btn_save_session.h) {
                session_manual_save();
                app.session_count = sessions_list(app.session_files,
                                                  app.session_labels,
                                                  MAX_SESSION_ITEMS);
                return;
            }

            /* Lista de sesiones */
            for (int i = 0; i < app.session_count && i < MAX_SESSION_ITEMS; i++) {
                SDL_Rect rc = L.session_items[i];
                if (mx >= rc.x && mx < rc.x + rc.w &&
                    my >= rc.y && my < rc.y + rc.h) {
                    if (session_load_file(app.session_files[i])) {
                        app.session_count = sessions_list(app.session_files,
                                                          app.session_labels,
                                                          MAX_SESSION_ITEMS);
                    }
                    return;
                }
            }

            return;
        }
    }

    /* Clic derecho en input (solo calculadora) */
    if (e->button.button == SDL_BUTTON_RIGHT) {
        if (app.active_tab == 0 &&
            mx >= L.input.x && mx < L.input.x + L.input.w &&
            my >= L.input.y && my < L.input.y + L.input.h) {
            app.menu.visible = true;
            app.menu.x = mx;
            app.menu.y = my;
            app.input_focused = true;
            SDL_StartTextInput();
            return;
        }
    }

    /* Clic izquierdo en calculadora */
    if (e->button.button == SDL_BUTTON_LEFT && app.active_tab == 0) {
        if (mx >= L.ram.x && mx < L.ram.x + L.ram.w &&
            my >= L.ram.y && my < L.ram.y + L.ram.h) {
            app.ram_menu_open = !app.ram_menu_open;
            return;
        }

        if (mx >= L.input.x && mx < L.input.x + L.input.w &&
            my >= L.input.y && my < L.input.y + L.input.h) {
            app.input_focused = true;
            SDL_StartTextInput();

            int idx = get_char_index(&app.inp, mx, L.input.x, F_MONO);

            if (!(SDL_GetModState() & KMOD_SHIFT)) {
                app.inp.cursor = idx;
                app.inp.sel_start = idx;
                app.inp.sel_end = idx;
                app.inp.has_sel = false;
                app.inp.dragging = true;
            } else {
                app.inp.cursor = idx;
                app.inp.sel_end = idx;
                app.inp.has_sel = true;
            }
        } else {
            app.input_focused = false;
            SDL_StopTextInput();
            app.inp.has_sel = false;
        }

        if (mx >= L.chk_exp.x && mx < L.chk_exp.x + L.chk_exp.w &&
            my >= L.chk_exp.y && my < L.chk_exp.y + L.chk_exp.h) {
            app.chk_exp = !app.chk_exp;
        } else if (mx >= L.chk_comb.x &&
                   mx < L.chk_comb.x + L.chk_comb.w &&
                   my >= L.chk_comb.y &&
                   my < L.chk_comb.y + L.chk_comb.h) {
            app.chk_comb = !app.chk_comb;
        } else if (mx >= L.chk_fusion.x &&
                   mx < L.chk_fusion.x + L.chk_fusion.w &&
                   my >= L.chk_fusion.y &&
                   my < L.chk_fusion.y + L.chk_fusion.h) {
            app.chk_fusion = !app.chk_fusion;
        } else if (mx >= L.chk_grouping.x &&
                   mx < L.chk_grouping.x + L.chk_grouping.w &&
                   my >= L.chk_grouping.y &&
                   my < L.chk_grouping.y + L.chk_grouping.h) {
            app.chk_grouping = !app.chk_grouping;
        } else if (!app.calculating &&
                   mx >= L.btn_calc.x &&
                   mx < L.btn_calc.x + L.btn_calc.w &&
                   my >= L.btn_calc.y &&
                   my < L.btn_calc.y + L.btn_calc.h) {
            start_calculation();
        } else if (app.calculating && !g_worker_done &&
                   mx >= L.btn_cancel.x &&
                   mx < L.btn_cancel.x + L.btn_cancel.w &&
                   my >= L.btn_cancel.y &&
                   my < L.btn_cancel.y + L.btn_cancel.h) {
            g_cancel = 1;
        }

        save_config();
    }
}
void handle_event(SDL_Event* e, bool* quit) {
    switch (e->type) {
    case SDL_QUIT:
        *quit = true;
        break;

    case SDL_MOUSEBUTTONDOWN:
        handle_click(e);
        break;

    case SDL_MOUSEBUTTONUP:
        if (e->button.button == SDL_BUTTON_LEFT) {
            app.inp.dragging = false;
        }
        break;

    case SDL_MOUSEMOTION:
        if (app.menu.visible) {
            int item_h = 24;
            int rel_y = e->motion.y - app.menu.y - 1;
            if (e->motion.x >= app.menu.x &&
                e->motion.x <= app.menu.x + 140 &&
                rel_y >= 0 && rel_y < 4 * item_h) {
                app.menu.hover = rel_y / item_h;
            } else {
                app.menu.hover = -1;
            }
        }

        if (app.inp.dragging) {
            int idx = get_char_index(&app.inp, e->motion.x,
                                     L.input.x, F_MONO);
            if (idx != app.inp.cursor) {
                app.inp.cursor = idx;
                app.inp.sel_end = idx;
                if (app.inp.sel_end != app.inp.sel_start) {
                    app.inp.has_sel = true;
                }
            }
        }
        break;

    case SDL_TEXTINPUT:
        if (app.input_focused) {
            char clean[128];
            int j = 0;
            for (const char* p = e->text.text; *p; p++) {
                if (*p >= '0' && *p <= '9') clean[j++] = *p;
            }
            clean[j] = 0;
            if (j > 0) insert_text(&app.inp, clean, MAX_INPUT_DIGITS);
        }
        break;

    case SDL_KEYDOWN:
        if (app.input_focused) {
            SDL_Keymod mod = SDL_GetModState();
            bool shift = (mod & KMOD_SHIFT) != 0;
            bool ctrl  = (mod & KMOD_CTRL) != 0;
            int len = (int)strlen(app.inp.text);

            if (ctrl) {
                if (e->key.keysym.sym == SDLK_a) {
                    app.inp.sel_start = 0;
                    app.inp.sel_end = len;
                    app.inp.has_sel = true;
                    app.inp.cursor = len;
                } else if (e->key.keysym.sym == SDLK_c) {
                    copy_to_clip(&app.inp);
                } else if (e->key.keysym.sym == SDLK_v) {
                    paste_from_clip(&app.inp);
                } else if (e->key.keysym.sym == SDLK_x) {
                    cut_to_clip(&app.inp);
                } else if (e->key.keysym.sym == SDLK_RETURN) {
                    start_calculation();
                }
            } else {
                if (e->key.keysym.sym == SDLK_BACKSPACE) {
                    if (app.inp.has_sel) {
                        delete_selection(&app.inp);
                    } else if (app.inp.cursor > 0) {
                        memmove(&app.inp.text[app.inp.cursor - 1],
                                &app.inp.text[app.inp.cursor],
                                (size_t)(len - app.inp.cursor + 1));
                        app.inp.cursor--;
                        save_config();
                    }
                } else if (e->key.keysym.sym == SDLK_DELETE) {
                    if (app.inp.has_sel) {
                        delete_selection(&app.inp);
                    } else if (app.inp.cursor < len) {
                        memmove(&app.inp.text[app.inp.cursor],
                                &app.inp.text[app.inp.cursor + 1],
                                (size_t)(len - app.inp.cursor));
                        save_config();
                    }
                } else if (e->key.keysym.sym == SDLK_LEFT) {
                    if (!shift && app.inp.has_sel) {
                        app.inp.cursor =
                            app.inp.sel_start < app.inp.sel_end
                                ? app.inp.sel_start
                                : app.inp.sel_end;
                        app.inp.has_sel = false;
                    } else {
                        if (app.inp.cursor > 0) app.inp.cursor--;
                        if (shift) {
                            app.inp.sel_end = app.inp.cursor;
                            app.inp.has_sel =
                                (app.inp.sel_end != app.inp.sel_start);
                        } else {
                            app.inp.sel_start = app.inp.cursor;
                            app.inp.has_sel = false;
                        }
                    }
                } else if (e->key.keysym.sym == SDLK_RIGHT) {
                    if (!shift && app.inp.has_sel) {
                        app.inp.cursor =
                            app.inp.sel_start > app.inp.sel_end
                                ? app.inp.sel_start
                                : app.inp.sel_end;
                        app.inp.has_sel = false;
                    } else {
                        if (app.inp.cursor < len) app.inp.cursor++;
                        if (shift) {
                            app.inp.sel_end = app.inp.cursor;
                            app.inp.has_sel =
                                (app.inp.sel_end != app.inp.sel_start);
                        } else {
                            app.inp.sel_start = app.inp.cursor;
                            app.inp.has_sel = false;
                        }
                    }
                } else if (e->key.keysym.sym == SDLK_HOME) {
                    app.inp.cursor = 0;
                    if (shift) {
                        app.inp.sel_end = 0;
                        app.inp.has_sel =
                            (app.inp.sel_end != app.inp.sel_start);
                    } else {
                        app.inp.sel_start = 0;
                        app.inp.has_sel = false;
                    }
                } else if (e->key.keysym.sym == SDLK_END) {
                    app.inp.cursor = len;
                    if (shift) {
                        app.inp.sel_end = len;
                        app.inp.has_sel =
                            (app.inp.sel_end != app.inp.sel_start);
                    } else {
                        app.inp.sel_start = len;
                        app.inp.has_sel = false;
                    }
                } else if (e->key.keysym.sym == SDLK_ESCAPE) {
                    app.input_focused = false;
                    SDL_StopTextInput();
                } else if (e->key.keysym.sym == SDLK_RETURN) {
                    start_calculation();
                }
            }
        }
        break;

    default:
        break;
    }
}
