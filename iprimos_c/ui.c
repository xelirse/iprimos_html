#include "ui.h"
#include "app.h"
#include "fonts.h"
#include "util.h"
#include "input.h"
#include "worker.h"
#include "math_ops.h"
#include "sessions.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

/* ================= COLORES ================= */
static const SDL_Color C_BG_BODY       = {17, 24, 39, 255};
static const SDL_Color C_BG_CARD       = {31, 41, 55, 255};
static const SDL_Color C_BG_INPUT      = {31, 41, 55, 255};
static const SDL_Color C_BORDER        = {55, 65, 81, 255};
static const SDL_Color C_TEXT_MAIN     = {229, 231, 235, 255};
static const SDL_Color C_TEXT_MUTED    = {156, 163, 175, 255};
static const SDL_Color C_PURPLE        = {168, 85, 247, 255};
static const SDL_Color C_PURPLE_BG     = {147, 51, 234, 255};
static const SDL_Color C_PURPLE_HOVER  = {126, 34, 206, 255};
static const SDL_Color C_BORDER_PURPLE = {76, 29, 149, 255};
static const SDL_Color C_BLUE          = {96, 165, 250, 255};
static const SDL_Color C_BORDER_BLUE   = {30, 58, 138, 255};
static const SDL_Color C_GREEN         = {74, 222, 128, 255};
static const SDL_Color C_BORDER_GREEN  = {20, 83, 45, 255};
static const SDL_Color C_YELLOW        = {234, 179, 8, 255};
static const SDL_Color C_RED           = {239, 68, 68, 255};
static const SDL_Color C_RED_HOVER     = {220, 38, 38, 255};
static const SDL_Color C_ROW_ORIGINAL  = {46, 16, 101, 255};
static const SDL_Color C_WHITE         = {255, 255, 255, 255};
static const SDL_Color C_BTN_DISABLED  = {75, 85, 99, 255};
static const SDL_Color C_DETAIL_BG     = {17, 24, 39, 255};
static const SDL_Color C_SEL_BG        = {59, 130, 246, 128};
static const SDL_Color C_BORDEAUX        = {112, 24, 48, 255};
static const SDL_Color C_BORDEAUX_HOVER  = {140, 32, 60, 255};
static const SDL_Color C_BORDEAUX_BORDER = {168, 52, 82, 255};

/* ================= FILA DE RESULTADO ================= */
typedef struct {
    const char* title;
    const char* subtitle;
    SDL_Color border;
    SDL_Color title_col;
    SDL_Color bg;
    const char* val;
    const char* time_str;
    const char* line2_str;
    bool enabled;
} Row;

/* ================= HISTORIAL DE PROGRESO ================= */
#define HIST_MAX         300
#define HIST_INTERVAL_MS 250.0

typedef struct {
    double t;
    double frac;
} ProgressSample;

static ProgressSample g_hist[HIST_MAX];
static int g_hist_count = 0;
static int g_hist_head = 0;
static double g_last_sample_t = -1e18;
static uint64_t g_hist_run_id = 0;

static void hist_reset(uint64_t run_id) {
    if (run_id != g_hist_run_id) {
        g_hist_run_id = run_id;
        g_hist_count = 0;
        g_hist_head = 0;
        g_last_sample_t = -1e18;
    }
}

static void hist_push(double t, double frac) {
    if (g_last_sample_t > -1e17 && t - g_last_sample_t < HIST_INTERVAL_MS) {
        return;
    }
    g_hist[g_hist_head].t = t;
    g_hist[g_hist_head].frac = frac;
    g_hist_head = (g_hist_head + 1) % HIST_MAX;
    if (g_hist_count < HIST_MAX) g_hist_count++;
    g_last_sample_t = t;
}

static bool hist_find_le(double target, double* out_t, double* out_frac) {
    for (int i = 1; i <= g_hist_count; i++) {
        int idx = (g_hist_head - i + HIST_MAX) % HIST_MAX;
        if (g_hist[idx].t <= target) {
            *out_t = g_hist[idx].t;
            *out_frac = g_hist[idx].frac;
            return true;
        }
    }
    return false;
}

/* ================= HELPERS DE ALINEACIÓN ================= */
static void format_double_grouped(double val, int group_size,
                                  char* out, size_t out_size) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%.0f", val);
    format_number(tmp, group_size, out, out_size);
}

static int first_group_len(const char* s) {
    if (!s) return 0;
    const char* p = s;
    if (*p == '-') p++;
    const char* end = p;
    while (*end && *end != '.' && *end != ',') end++;
    return (int)(end - p);
}

static void pad_to_first_len(const char* in, int max_first,
                             char* out, size_t out_size) {
    if (!in || !*in) {
        if (out_size > 0) out[0] = 0;
        return;
    }

    const char* p = in;
    bool neg = (*p == '-');
    const char* start = neg ? p + 1 : p;

    const char* end = start;
    while (*end && *end != '.' && *end != ',') end++;

    int len = (int)(end - start);
    int pad = max_first - len;
    if (pad < 0) pad = 0;

    size_t pos = 0;
    if (neg && pos < out_size - 1) out[pos++] = '-';
    for (int i = 0; i < pad && pos < out_size - 1; i++) out[pos++] = ' ';
    strncpy(out + pos, start, out_size - 1 - pos);
    out[out_size - 1] = 0;
}

/* ================= DIBUJO DE COMPONENTES ================= */
void draw_input(SDL_Renderer* r) {
    SDL_Rect rc = L.input;
    fill_rect(r, rc, app.input_focused ? C_PURPLE : C_BORDER);
    SDL_Rect inin = {rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2};
    fill_rect(r, inin, C_BG_INPUT);

    int cw = text_width(F_MONO, "0");
    if (cw == 0) cw = 10;

    update_scroll(&app.inp, F_MONO, rc.w - 16);

    int tx = rc.x + 8;
    int ty = rc.y + (rc.h - 16) / 2;

    SDL_RenderSetClipRect(r, &inin);

    if (app.inp.has_sel) {
        int start = app.inp.sel_start < app.inp.sel_end
                        ? app.inp.sel_start
                        : app.inp.sel_end;
        int end   = app.inp.sel_start < app.inp.sel_end
                        ? app.inp.sel_end
                        : app.inp.sel_start;
        int x1 = tx + (start - app.inp.scroll_offset) * cw;
        int x2 = tx + (end - app.inp.scroll_offset) * cw;
        if (x1 < tx) x1 = tx;
        if (x2 > rc.x + rc.w - 8) x2 = rc.x + rc.w - 8;
        if (x1 < x2) {
            fill_rect(r, (SDL_Rect){x1, ty, x2 - x1, 18}, C_SEL_BG);
        }
    }

    char buf[256];
    strncpy(buf, app.inp.text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;

    int scx = tx + (0 - app.inp.scroll_offset) * cw;
    draw_text(r, F_MONO, buf, scx, ty, C_WHITE, 0);

    if (app.input_focused && ((int)(now_ms() / 500) & 1)) {
        int cx = tx + (app.inp.cursor - app.inp.scroll_offset) * cw;
        fill_rect(r, (SDL_Rect){cx, ty, 2, 18}, C_WHITE);
    }

    SDL_RenderSetClipRect(r, NULL);
}

void draw_context_menu(SDL_Renderer* r) {
    if (!app.menu.visible) return;

    const char* items[] = {"Cortar", "Copiar", "Pegar", "Seleccionar todo"};
    int item_h = 24;
    int menu_w = 140;
    int menu_h = 4 * item_h;

    SDL_Rect bg = {app.menu.x, app.menu.y, menu_w, menu_h};
    fill_rect(r, bg, C_BORDER);
    SDL_Rect in = {bg.x + 1, bg.y + 1, bg.w - 2, bg.h - 2};
    fill_rect(r, in, C_BG_CARD);

    for (int i = 0; i < 4; i++) {
        SDL_Rect item_rc = {app.menu.x + 1,
                            app.menu.y + 1 + i * item_h,
                            menu_w - 2,
                            item_h};
        if (app.menu.hover == i) fill_rect(r, item_rc, C_PURPLE_BG);
        draw_text(r, F_BODY, items[i], item_rc.x + 10, item_rc.y + 5,
                  C_TEXT_MAIN, 0);
    }
}

void draw_ram_dropdown(SDL_Renderer* r) {
    SDL_Rect rc = L.ram;
    fill_rect(r, rc, C_BORDER);
    SDL_Rect in = {rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2};
    fill_rect(r, in, C_BG_INPUT);

    char text[32];
    snprintf(text, sizeof(text), "%d GB", RAM_OPTIONS[app.ram_selected]);
    draw_text(r, F_BODY, text, rc.x + 12, rc.y + 7, C_TEXT_MAIN, 0);
    draw_text(r, F_BODY, "v", rc.x + rc.w - 20, rc.y + 7, C_TEXT_MUTED, 0);

    if (!app.ram_menu_open) return;

    int item_h = 28;
    SDL_Rect menu = {rc.x, rc.y + rc.h, rc.w, N_RAM_OPTIONS * item_h};

    fill_rect(r, menu, C_BORDER);
    SDL_Rect min = {menu.x + 1, menu.y + 1, menu.w - 2, menu.h - 2};
    fill_rect(r, min, C_BG_CARD);

    int mx, my;
    SDL_GetMouseState(&mx, &my);

    for (int i = 0; i < N_RAM_OPTIONS; i++) {
        SDL_Rect item = {rc.x + 1,
                         rc.y + rc.h + 1 + i * item_h,
                         rc.w - 2,
                         item_h};
        bool hover = (mx >= item.x && mx <= item.x + item.w &&
                      my >= item.y && my <= item.y + item.h);

        if (hover) fill_rect(r, item, C_PURPLE_BG);
        else if (i == app.ram_selected) fill_rect(r, item, C_BG_BODY);

        char opt_text[32];
        snprintf(opt_text, sizeof(opt_text), "%d GB", RAM_OPTIONS[i]);
        draw_text(r, F_BODY, opt_text, item.x + 12, item.y + 6,
                  C_TEXT_MAIN, 0);
    }
}

/* ================= PESTAÑA SESIONES ================= */
static void format_autosave_interval(int minutes, char* out, size_t n) {
    if (minutes < 60) {
        snprintf(out, n, "%d min", minutes);
    } else if (minutes == 60) {
        snprintf(out, n, "1 hora");
    } else {
        snprintf(out, n, "%d horas", minutes / 60);
    }
}

static void draw_sessions_tab(SDL_Renderer* r, int content_x, int content_w) {
    SDL_Rect panel = {content_x, 92, content_w, 560};
    draw_card(r, panel, C_BORDER, C_BG_CARD);

    int mx, my;
    SDL_GetMouseState(&mx, &my);

    /* checkbox autosave */
    SDL_Rect hb = L.chk_autosave;
    int bx = hb.x;
    int by = hb.y;

    SDL_Rect sq = {bx, by, 16, 16};
    fill_rect(r, sq, app.chk_autosave ? C_PURPLE_BG : C_BORDER);
    SDL_Rect sqi = {bx + 2, by + 2, 12, 12};
    fill_rect(r, sqi, app.chk_autosave ? C_PURPLE_BG : C_BG_INPUT);
    if (app.chk_autosave) draw_text(r, F_BODY, "✓", bx + 1, by - 1, C_WHITE, 0);
    draw_text(r, F_BODY, "Autoguardar cada:", bx + 22, by, C_TEXT_MAIN, 0);

    /* select de intervalo */
    SDL_Rect rc = L.autosave_select;
    fill_rect(r, rc, app.autosave_menu_open ? C_PURPLE : C_BORDER);
    SDL_Rect in = {rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2};
    fill_rect(r, in, C_BG_INPUT);

    char lbl[32];
    format_autosave_interval(AUTOSAVE_MINUTES[app.autosave_idx], lbl, sizeof(lbl));
    draw_text(r, F_BODY, lbl, rc.x + 12, rc.y + 6, C_TEXT_MAIN, 0);
    draw_text(r, F_BODY, "v", rc.x + rc.w - 20, rc.y + 6, C_TEXT_MUTED, 0);

    /* botón liberar sesión */
    SDL_Rect bf = L.btn_free_session;
    bool hover_f = (mx >= bf.x && mx < bf.x + bf.w && my >= bf.y && my < bf.y + bf.h);
    SDL_Color fcol = app.calculating ? C_BTN_DISABLED : (hover_f ? C_RED_HOVER : C_RED);
    fill_rect(r, bf, fcol);
    const char* ftxt = "Liberar sesión";
    int ftw = text_width(F_BODY, ftxt);
    draw_text(r, F_BODY, ftxt, bf.x + (bf.w - ftw) / 2, bf.y + 8, C_WHITE, 0);

    /* botón guardar ahora */
    SDL_Rect b = L.btn_save_session;
    bool hover = (mx >= b.x && mx < b.x + b.w && my >= b.y && my < b.y + b.h);
    fill_rect(r, b, hover ? C_PURPLE_HOVER : C_PURPLE_BG);
    const char* txt = "Guardar sesión ahora";
    int tw = text_width(F_BODY, txt);
    draw_text(r, F_BODY, txt, b.x + (b.w - tw) / 2, b.y + 8, C_WHITE, 0);

    draw_text(r, F_SUB,
              "Sesiones guardadas en ./sesiones/ (clic en una para cargar):",
              content_x + 20, 164, C_TEXT_MUTED, 0);

    if (app.session_count == 0) {
        draw_text(r, F_BODY, "No hay sesiones guardadas.",
                  content_x + 20, 200, C_TEXT_MUTED, 0);
    } else {
        for (int i = 0; i < app.session_count && i < MAX_SESSION_ITEMS; i++) {
            SDL_Rect irc = L.session_items[i];
            bool hov = (mx >= irc.x && mx < irc.x + irc.w &&
                        my >= irc.y && my < irc.y + irc.h);
            bool active = (app.current_session_file[0] &&
                           strcmp(app.session_files[i], app.current_session_file) == 0);

            SDL_Color bg = C_BG_CARD;
            SDL_Color bd = C_BORDER;
            SDL_Color title_col = C_PURPLE;

            if (active) {
                bg = hov ? C_BORDEAUX_HOVER : C_BORDEAUX;
                bd = C_BORDEAUX_BORDER;
                title_col = C_WHITE;
            } else if (hov) {
                bg = C_ROW_ORIGINAL;
                bd = C_PURPLE;
            }

            draw_card(r, irc, bd, bg);

            draw_text(r, F_H2, app.session_files[i],
                      irc.x + 14, irc.y + 8, title_col, 0);
            draw_text(r, F_MONO_SM, app.session_labels[i],
                      irc.x + 14, irc.y + 32, C_TEXT_MUTED, 0);
        }
    }

    if (app.session_status[0]) {
        draw_text(r, F_SUB, app.session_status,
                  content_x + 20, 660, C_TEXT_MUTED, 0);
    }

    /* menú desplegable del intervalo (se dibuja al final para quedar encima) */
    if (app.autosave_menu_open) {
        int item_h = 26;
        SDL_Rect menu = {rc.x, rc.y + rc.h, rc.w, N_AUTOSAVE_OPTIONS * item_h};
        fill_rect(r, menu, C_BORDER);
        SDL_Rect min = {menu.x + 1, menu.y + 1, menu.w - 2, menu.h - 2};
        fill_rect(r, min, C_BG_CARD);

        for (int i = 0; i < N_AUTOSAVE_OPTIONS; i++) {
            SDL_Rect item = {rc.x + 1,
                             rc.y + rc.h + 1 + i * item_h,
                             rc.w - 2,
                             item_h};
            bool hover = (mx >= item.x && mx <= item.x + item.w &&
                          my >= item.y && my <= item.y + item.h);

            if (hover) fill_rect(r, item, C_PURPLE_BG);
            else if (i == app.autosave_idx) fill_rect(r, item, C_BG_BODY);

            char opt[32];
            format_autosave_interval(AUTOSAVE_MINUTES[i], opt, sizeof(opt));
            draw_text(r, F_BODY, opt, item.x + 12, item.y + 5, C_TEXT_MAIN, 0);
        }
    }
}

/* ================= DIBUJO PRINCIPAL ================= */
void draw_ui(SDL_Renderer* r, int win_w) {
    SDL_SetRenderDrawColor(r, C_BG_BODY.r, C_BG_BODY.g, C_BG_BODY.b, 255);
    SDL_RenderClear(r);

    int margin = 20;
    int content_x = margin;
    int content_w = win_w - 2 * margin;

    /* ===== HEADER ===== */
    draw_text(r, F_TITLE, "Pi(x) sin Criba", content_x, 8, C_PURPLE, 0);
    int tW = text_width(F_TITLE, "Pi(x) sin Criba");
    draw_text(r, F_SUB, "Explícito (50 cifras), Combinatorio y Fusión",
              content_x + tW + 14, 20, C_TEXT_MUTED, 0);
    fill_rect(r, (SDL_Rect){content_x, 52, content_w, 1}, C_BORDER);

    /* ===== PESTAÑAS ===== */
    bool calc_active = (app.active_tab == 0);
    bool sess_active = (app.active_tab == 1);

    SDL_Rect tc = L.tab_calc;
    fill_rect(r, tc, calc_active ? C_PURPLE_BG : C_BG_CARD);
    draw_text(r, F_BODY, "Calculadora", tc.x + 12, tc.y + 6,
              calc_active ? C_WHITE : C_TEXT_MUTED, 0);

    SDL_Rect ts = L.tab_sessions;
    fill_rect(r, ts, sess_active ? C_PURPLE_BG : C_BG_CARD);
    draw_text(r, F_BODY, "Sesiones", ts.x + 12, ts.y + 6,
              sess_active ? C_WHITE : C_TEXT_MUTED, 0);

    if (sess_active) {
        static uint64_t last_refresh = 0;
        uint64_t now_t = (uint64_t)now_ms();
        if (now_t - last_refresh > 500) {
            app.session_count = sessions_list(app.session_files,
                                              app.session_labels,
                                              MAX_SESSION_ITEMS);
            last_refresh = now_t;
        }

        draw_sessions_tab(r, content_x, content_w);
        draw_context_menu(r);
        return;
    }

    /* ===== CONTROLES SUPERIORES ===== */
    SDL_Rect ctl = {content_x, 92, content_w, 104};
    draw_card(r, ctl, C_BORDER, C_BG_CARD);

    draw_text(r, F_SUB, "Valor de x (máx 47 dígitos):",
              L.input.x, 102, C_TEXT_MUTED, 0);
    draw_input(r);

    draw_text(r, F_SUB, "Límite de RAM:", L.ram.x, 102, C_TEXT_MUTED, 0);
    draw_ram_dropdown(r);

    /* Checkboxes */
    struct {
        SDL_Rect* r;
        const char* label;
        bool* v;
        SDL_Color col;
    } cbs[] = {
        {&L.chk_exp,      "Explícito",      &app.chk_exp,      C_TEXT_MAIN},
        {&L.chk_comb,     "Combinatorio",   &app.chk_comb,     C_TEXT_MAIN},
        {&L.chk_fusion,   "Fusión",         &app.chk_fusion,   C_TEXT_MAIN},
        {&L.chk_grouping, "Agrupar de a 6", &app.chk_grouping, C_YELLOW}
    };

    for (int i = 0; i < 4; i++) {
        SDL_Rect* hb = cbs[i].r;
        int bx = hb->x;
        int by = hb->y + 2;

        SDL_Rect sq = {bx, by, 16, 16};
        fill_rect(r, sq, *cbs[i].v ? C_PURPLE_BG : C_BORDER);
        SDL_Rect sqi = {bx + 2, by + 2, 12, 12};
        fill_rect(r, sqi, *cbs[i].v ? C_PURPLE_BG : C_BG_INPUT);
        if (*cbs[i].v) draw_text(r, F_BODY, "✓", bx + 1, by - 1, C_WHITE, 0);
        draw_text(r, F_BODY, cbs[i].label, bx + 22, by, cbs[i].col, 0);
    }

    /* Botones con hover */
    int mouse_x, mouse_y;
    SDL_GetMouseState(&mouse_x, &mouse_y);

    if (!app.calculating) {
        SDL_Rect b = L.btn_calc;
        bool hover = (mouse_x >= b.x && mouse_x < b.x + b.w &&
                      mouse_y >= b.y && mouse_y < b.y + b.h);
        fill_rect(r, b, hover ? C_PURPLE_HOVER : C_PURPLE_BG);
        int tw = text_width(F_BODY, "Calcular");
        draw_text(r, F_BODY, "Calcular", b.x + (b.w - tw) / 2,
                  b.y + 7, C_WHITE, 0);
    } else {
        bool cancelando = (g_cancel && !g_worker_done);
        SDL_Rect b = L.btn_cancel;
        bool hover = (mouse_x >= b.x && mouse_x < b.x + b.w &&
                      mouse_y >= b.y && mouse_y < b.y + b.h);

        SDL_Color col = C_BTN_DISABLED;
        if (!cancelando) col = hover ? C_RED_HOVER : C_RED;
        fill_rect(r, b, col);

        const char* txt = cancelando ? "Cancelando..." : "Cancelar";
        int tw = text_width(F_BODY, txt);
        draw_text(r, F_BODY, txt, b.x + (b.w - tw) / 2, b.y + 7, C_WHITE, 0);
    }

    /* ===== BARRA DE PROGRESO ===== */
    int y = 208;
    if (app.progress_visible) {
        SDL_Rect pg = {content_x, y, content_w, 110};
        draw_card(r, pg, C_BORDER, C_BG_CARD);

        int px = pg.x + 14;
        int pw = pg.w - 28;

        uint64_t cur = g_prog_cur;
        uint64_t maxp = g_prog_max;

        double elapsed = now_ms() - (double)g_worker_start_ms;
        if (elapsed < 0.0) elapsed = 0.0;
        if (g_worker_start_ms == 0) elapsed = 0.0;

        double frac = work_fraction((double)cur, (double)maxp,
                                    (double)g_comb_n);
        if (maxp <= 1 || g_comb_n < 4) frac = 0.0;
        if (frac < 0.0) frac = 0.0;
        if (frac > 1.0) frac = 1.0;

        hist_reset(g_worker_start_ms);
        hist_push(elapsed, frac);

        double prog = frac;
        double estRemain = 0.0;

        if (prog > 1e-9 && elapsed > 0.0) {
            /* Estimación global */
            double rate_global = prog / elapsed;
            double e_global = 0.0;
            if (rate_global > 0.0) {
                e_global = (1.0 - prog) / rate_global;
            }

            bool has_1s = false;
            bool has_1m = false;
            double e_1s = 0.0;
            double e_1m = 0.0;

            /* Último segundo */
            if (elapsed >= 1000.0) {
                double ts2, fs;
                bool found = hist_find_le(elapsed - 1000.0, &ts2, &fs);

                if (!found && g_hist_count > 0) {
                    int oldest_idx =
                        (g_hist_head - g_hist_count + HIST_MAX) % HIST_MAX;
                    ts2 = g_hist[oldest_idx].t;
                    fs = g_hist[oldest_idx].frac;
                    found = true;
                }

                if (found) {
                    double dt = elapsed - ts2;
                    if (dt >= 500.0 && frac > fs) {
                        double rate_1s = (frac - fs) / dt;
                        if (rate_1s > 0.0) {
                            e_1s = (1.0 - frac) / rate_1s;
                            has_1s = true;
                        }
                    }
                }
            }

            /* Último minuto */
            if (elapsed >= 55000.0) {
                double ts2, fs;
                bool found = hist_find_le(elapsed - 60000.0, &ts2, &fs);

                if (!found && g_hist_count > 0) {
                    int oldest_idx =
                        (g_hist_head - g_hist_count + HIST_MAX) % HIST_MAX;
                    ts2 = g_hist[oldest_idx].t;
                    fs = g_hist[oldest_idx].frac;
                    found = true;
                }

                if (found) {
                    double dt = elapsed - ts2;
                    if (dt >= 30000.0 && frac > fs) {
                        double rate_1m = (frac - fs) / dt;
                        if (rate_1m > 0.0) {
                            e_1m = (1.0 - frac) / rate_1m;
                            has_1m = true;
                        }
                    }
                }
            }

            /* Promedio de las estimaciones válidas */
            double sum = 0.0;
            int count = 0;

            if (e_global > 0.0) { sum += e_global; count++; }
            if (has_1s)         { sum += e_1s;     count++; }
            if (has_1m)         { sum += e_1m;     count++; }

            if (count > 0) {
                estRemain = sum / (double)count;
            }
        }

        if (estRemain < 0.0) estRemain = 0.0;

        double minR = estRemain * 0.8;
        double maxR = estRemain * 1.2;
        if (minR < 0.0) minR = 0.0;
        if (maxR < 0.0) maxR = 0.0;

        if (minR > 9.0e18) minR = 9.0e18;
        if (maxR > 9.0e18) maxR = 9.0e18;

        char pct[32];
        snprintf(pct, sizeof(pct), "%.2f%%", prog * 100.0);

        draw_text(r, F_BODY, "Procesando...", px, pg.y + 8,
                  C_TEXT_MAIN, 0);
        draw_text(r, F_BODY, pct, pg.x + pg.w - 14, pg.y + 8,
                  C_TEXT_MAIN, 2);

        SDL_Rect bar_bg = {px, pg.y + 30, pw, 8};
        fill_rect(r, bar_bg, C_BORDER);
        int fillw = (int)(pw * prog);
        if (fillw > 0) {
            fill_rect(r, (SDL_Rect){px, pg.y + 30, fillw, 8}, C_PURPLE_BG);
        }

        char bufs[8][256];
        char d1[64], d2[64], d3[64], d4[64], d5[128];

        format_duration_full(elapsed, d1, sizeof(d1));
        format_duration_full(minR, d2, sizeof(d2));
        format_duration_full(maxR, d3, sizeof(d3));

        format_datetime(g_start_wall_ms, d4, sizeof(d4));

        uint64_t nowWall = (uint64_t)time(NULL) * 1000ULL;
        char finMin[32], finMax[32];
        format_datetime(nowWall + (uint64_t)minR, finMin, sizeof(finMin));
        format_datetime(nowWall + (uint64_t)maxR, finMax, sizeof(finMax));
        snprintf(d5, sizeof(d5), "%s - %s", finMin, finMax);

        int gap = 6;
        int avail = pw - 2 * gap;
        int cw1 = avail * 25 / 100;
        int cw2 = avail * 25 / 100;
        int cw3 = avail - cw1 - cw2;

        SDL_Rect cells[3] = {
            {px, pg.y + 46, cw1, 20},
            {px + cw1 + gap, pg.y + 46, cw2, 20},
            {px + cw1 + cw2 + 2 * gap, pg.y + 46, cw3, 20}
        };

        snprintf(bufs[0], sizeof(bufs[0]), "Procesando: %llu / %llu",
                 (unsigned long long)cur, (unsigned long long)maxp);
        snprintf(bufs[1], sizeof(bufs[1]), "Transcurrido: %s", d1);
        snprintf(bufs[2], sizeof(bufs[2]), "Restante: %s - %s", d2, d3);

        for (int i = 0; i < 3; i++) {
            fill_rect(r, cells[i], C_DETAIL_BG);
            SDL_RenderSetClipRect(r, &cells[i]);
            draw_text(r, F_MONO_SM, bufs[i], cells[i].x + 6,
                      cells[i].y + 4, C_TEXT_MUTED, 0);
            SDL_RenderSetClipRect(r, NULL);
        }

        int avail2 = pw - gap;
        int cw4 = avail2 * 35 / 100;
        int cw5 = avail2 - cw4;

        SDL_Rect c2[2] = {
            {px, pg.y + 72, cw4, 20},
            {px + cw4 + gap, pg.y + 72, cw5, 20}
        };

        snprintf(bufs[3], sizeof(bufs[3]), "Inicio: %s", d4);
        snprintf(bufs[4], sizeof(bufs[4]), "Fin: %s", d5);

        for (int i = 0; i < 2; i++) {
            fill_rect(r, c2[i], C_DETAIL_BG);
            SDL_RenderSetClipRect(r, &c2[i]);
            draw_text(r, F_MONO_SM, bufs[3 + i], c2[i].x + 6,
                      c2[i].y + 4, C_TEXT_MUTED, 0);
            SDL_RenderSetClipRect(r, NULL);
        }

        y += 122;
    }

    /* ===== RESULTADOS (4 filas) ===== */
    Row rows[4];

    char orig_disp[1024];
    format_number(app.inp.text, app.chk_grouping ? 6 : 3,
                  orig_disp, sizeof(orig_disp));

    char exp_disp[1024] = "-";
    char comb_disp[256] = "-";
    char fusion_disp[256] = "-";
    char exp_t[256] = "Tiempo: -";
    char exp_t2[256] = "";
    char comb_t[256] = "Tiempo: -";
    char comb_t2[256] = "";
    char fusion_t[256] = "Tiempo: -";
    char fusion_t2[256] = "";
    char exp_sub[160] = "Riemann R(x) (50 cifras de precisión)";

    char comb_sub_buf[160] = "Algoritmo Lucy_Hedgehog (Exacto)";
    char fusion_sub_buf[160] = "Híbrido (Exacto + Rápido)";
    const char* comb_sub   = comb_sub_buf;
    const char* fusion_sub = fusion_sub_buf;

    if (app.has_exp) {
        int gs = app.chk_grouping ? 6 : 3;
        char e_tmp[128], ei_tmp[128], es_tmp[128];
        format_number(app.res_exp, gs, e_tmp, sizeof(e_tmp));
        format_number(app.res_exp_inf, gs, ei_tmp, sizeof(ei_tmp));
        format_number(app.res_exp_sup, gs, es_tmp, sizeof(es_tmp));

        int mf = first_group_len(e_tmp);
        int f2 = first_group_len(ei_tmp);
        int f3 = first_group_len(es_tmp);
        if (f2 > mf) mf = f2;
        if (f3 > mf) mf = f3;

        char ep[160], eip[160], esp[160];
        pad_to_first_len(e_tmp, mf, ep, sizeof(ep));
        pad_to_first_len(ei_tmp, mf, eip, sizeof(eip));
        pad_to_first_len(es_tmp, mf, esp, sizeof(esp));

        snprintf(exp_disp, sizeof(exp_disp), "%s", ep);
        snprintf(exp_t, sizeof(exp_t), "Inf: %s", eip);
        snprintf(exp_t2, sizeof(exp_t2), "Sup: %s", esp);

        char d[32];
        format_duration(app.time_exp, d, sizeof(d));
        snprintf(exp_sub, sizeof(exp_sub), "Riemann R(x) - Tiempo: %s", d);
    }

    if (app.has_comb) {
        char tmp[64];
        snprintf(tmp, sizeof(tmp), "%llu",
                 (unsigned long long)g_comb_result);
        format_number(tmp, app.chk_grouping ? 6 : 3,
                      comb_disp, sizeof(comb_disp));

        char d[32];
        format_duration(app.time_comb, d, sizeof(d));
        snprintf(comb_t, sizeof(comb_t), "Tiempo: %s", d);
        comb_t2[0] = 0;

        snprintf(fusion_disp, sizeof(fusion_disp), "%s", comb_disp);

        char d2[32];
        format_duration(app.time_fusion, d2, sizeof(d2));
        snprintf(fusion_t, sizeof(fusion_t), "Tiempo: %s", d2);
        fusion_t2[0] = 0;

    } else if (app.last_exceeded) {
        snprintf(comb_disp, sizeof(comb_disp),
                 "Límite excedido (RAM o > uint64)");
        snprintf(fusion_disp, sizeof(fusion_disp),
                 "Límite excedido (RAM o > uint64)");
        comb_t[0] = 0; comb_t2[0] = 0;
        fusion_t[0] = 0; fusion_t2[0] = 0;

    } else if (app.calculating && !g_worker_done) {
        double cur_frac = work_fraction((double)g_prog_cur,
                                        (double)g_prog_max,
                                        (double)g_comb_n);
        if (cur_frac < 0.0) cur_frac = 0.0;
        if (cur_frac > 1.0) cur_frac = 1.0;

        double parcial = (double)g_comb_partial;
        double exp_val = app.has_exp_val ? app.exp_val : parcial;
        double amplitud = app.exp_err * (1.0 - cur_frac);
        if (amplitud < 0.0) amplitud = 0.0;

        double lo = (parcial < exp_val) ? parcial : exp_val;
        double hi = (parcial > exp_val) ? parcial : exp_val;

        double inf = lo - amplitud;
        if (inf < 0.0) inf = 0.0;
        double sup = hi + amplitud;
        double res = parcial;

        int gs = app.chk_grouping ? 6 : 3;
        char res_str[128], inf_str[128], sup_str[128];
        format_double_grouped(res, gs, res_str, sizeof(res_str));
        format_double_grouped(inf, gs, inf_str, sizeof(inf_str));
        format_double_grouped(sup, gs, sup_str, sizeof(sup_str));

        int mf = first_group_len(res_str);
        int f2 = first_group_len(inf_str);
        int f3 = first_group_len(sup_str);
        if (f2 > mf) mf = f2;
        if (f3 > mf) mf = f3;

        char res_pad[160], inf_pad[160], sup_pad[160];
        pad_to_first_len(res_str, mf, res_pad, sizeof(res_pad));
        pad_to_first_len(inf_str, mf, inf_pad, sizeof(inf_pad));
        pad_to_first_len(sup_str, mf, sup_pad, sizeof(sup_pad));

        snprintf(comb_disp, sizeof(comb_disp), "Res: %s", res_pad);
        snprintf(fusion_disp, sizeof(fusion_disp), "Res: %s", res_pad);

        snprintf(comb_t, sizeof(comb_t), "Inf: %s", inf_pad);
        snprintf(comb_t2, sizeof(comb_t2), "Sup: %s", sup_pad);

        snprintf(fusion_t, sizeof(fusion_t), "Inf: %s", inf_pad);
        snprintf(fusion_t2, sizeof(fusion_t2), "Sup: %s", sup_pad);

        snprintf(comb_sub_buf, sizeof(comb_sub_buf),
                 "Algoritmo Lucy_Hedgehog (calculando... %.1f%%)",
                 cur_frac * 100.0);
        snprintf(fusion_sub_buf, sizeof(fusion_sub_buf),
                 "Híbrido (calculando... %.1f%%)",
                 cur_frac * 100.0);

    } else if (app.comb_cancelled) {
        char tmp[64];
        char fmt[48];
        snprintf(tmp, sizeof(tmp), "%llu",
                 (unsigned long long)g_comb_partial);
        format_number(tmp, app.chk_grouping ? 6 : 3, fmt, sizeof(fmt));

        snprintf(comb_disp, sizeof(comb_disp), "≈ %s", fmt);
        snprintf(fusion_disp, sizeof(fusion_disp), "≈ %s", fmt);
        snprintf(comb_t, sizeof(comb_t), "(cancelado - parcial)");
        comb_t2[0] = 0;
        snprintf(fusion_t, sizeof(fusion_t), "(cancelado - parcial)");
        fusion_t2[0] = 0;
    }

    rows[0] = (Row){"Número Original", "Valor de entrada (x)",
                    C_PURPLE, C_PURPLE, C_ROW_ORIGINAL,
                    orig_disp, "", "", true};

    rows[1] = (Row){"1. Fórmula Explícita", exp_sub,
                    C_BORDER_PURPLE, C_PURPLE, C_BG_CARD,
                    exp_disp, exp_t, exp_t2, app.chk_exp};

    rows[2] = (Row){"2. Combinatorio", comb_sub,
                    C_BORDER_BLUE, C_BLUE, C_BG_CARD,
                    comb_disp, comb_t, comb_t2, app.chk_comb};

    rows[3] = (Row){"3. Fusión", fusion_sub,
                    C_BORDER_GREEN, C_GREEN, C_BG_CARD,
                    fusion_disp, fusion_t, fusion_t2, app.chk_fusion};

    for (int i = 0; i < 4; i++) {
        SDL_Rect rc = {content_x, y, content_w, 78};
        SDL_Color bg = rows[i].bg;
        if (!rows[i].enabled) {
            bg.r = (Uint8)(bg.r * 6 / 10);
            bg.g = (Uint8)(bg.g * 6 / 10);
            bg.b = (Uint8)(bg.b * 6 / 10);
        }

        draw_card(r, rc, rows[i].border, bg);

        draw_text(r, F_H2, rows[i].title, rc.x + 16, rc.y + 12,
                  rows[i].title_col, 0);
        draw_text(r, F_SUB, rows[i].subtitle, rc.x + 16, rc.y + 38,
                  C_TEXT_MUTED, 0);

        bool has_three = (rows[i].time_str[0] && rows[i].line2_str[0]);

        if (has_three) {
            draw_text(r, F_MONO, rows[i].val,
                      rc.x + rc.w - 16, rc.y + 6, C_WHITE, 2);
            draw_text(r, F_MONO, rows[i].time_str,
                      rc.x + rc.w - 16, rc.y + 27, C_TEXT_MUTED, 2);
            draw_text(r, F_MONO, rows[i].line2_str,
                      rc.x + rc.w - 16, rc.y + 48, C_TEXT_MUTED, 2);
        } else {
            draw_text(r, F_MONO_LG, rows[i].val,
                      rc.x + rc.w - 16, rc.y + 6, C_WHITE, 2);

            if (rows[i].time_str[0]) {
                draw_text(r, F_MONO_SM, rows[i].time_str,
                          rc.x + rc.w - 16, rc.y + 33, C_TEXT_MUTED, 2);
            }

            if (rows[i].line2_str[0]) {
                draw_text(r, F_MONO_SM, rows[i].line2_str,
                          rc.x + rc.w - 16, rc.y + 51, C_TEXT_MUTED, 2);
            }
        }

        y += 84;
    }

    draw_context_menu(r);
    draw_ram_dropdown(r);
}
