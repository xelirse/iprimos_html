#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <errno.h>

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

/* ================= OPCIONES DE RAM ================= */
static const int RAM_OPTIONS[] = {2, 4, 8, 16, 32, 64, 128, 256, 512};
static const int N_RAM_OPTIONS = 9;

/* ================= FUENTES ================= */
static TTF_Font *F_TITLE, *F_H2, *F_SUB, *F_BODY, *F_MONO, *F_MONO_SM, *F_MONO_LG;

/* ================= ZETA Y CEROS ================= */
static const char* ZETA_STR[] = {
    "0", "0",
    "1.6449340668482264364724151666460251892189499012068",
    "1.2020569031595942853997381615114499907649862923405",
    "1.0823232337111381915160036965411679027747509519187",
    "1.0369277551433699263313654864570341680570809195019",
    "1.0173430619844491397145179297909205279018174900329",
    "1.0083492773819228268397975498497967595998635605653",
    "1.0040773561979443393786852385086524652589607906499",
    "1.0020083928260822144178527692324120604856058513949",
    "1.0009945751278180853371459589003190170060195315645"
};
static const int N_ZETA = 11;

static const char* ZEROS_STR[] = {
    "14.134725141734693", "21.022039638771554", "25.010857580145688",
    "30.424876125859513", "32.93506158773919", "37.58617815882567",
    "40.918719012147495", "43.32707328091499", "48.00515088116716",
    "49.7738324776723"
};
static const int N_ZEROS = 10;

/* ================= ESTADO ================= */
typedef struct {
    char text[128];
    int cursor;
    int sel_start;
    int sel_end;
    bool has_sel;
    bool dragging;
    int scroll_offset;
} TextInput;

typedef struct {
    bool visible;
    int x, y;
    int hover;
} ContextMenu;

typedef struct {
    TextInput inp;
    ContextMenu menu;
    bool ram_menu_open;
    int ram_selected; // Índice en RAM_OPTIONS
    bool chk_exp, chk_comb, chk_fusion, chk_grouping;
    char res_exp[1024];
    double time_exp, time_comb, time_fusion;
    bool has_exp, has_comb, has_fusion;
    bool calculating;
    bool progress_visible;
    bool input_focused;
    bool last_exceeded;
} AppState;

static AppState app;

/* ================= HILOS / PROGRESO ================= */
static volatile int      g_cancel = 0;
static volatile int      g_worker_done = 0;
static volatile int      g_worker_cancelled = 0;
static volatile int      g_worker_mem_error = 0;
static volatile uint64_t g_prog_cur = 0;
static volatile uint64_t g_prog_max = 0;
static volatile uint64_t g_worker_start_ms = 0;
static volatile uint64_t g_comb_result = 0;
static uint64_t g_comb_n = 0;
static SDL_Thread* g_thread = NULL;

static uint64_t perf_freq = 0;
static double now_ms() { return (double)SDL_GetPerformanceCounter() * 1000.0 / perf_freq; }

/* ================= HITBOXES ================= */
typedef struct {
    SDL_Rect input;
    SDL_Rect ram;
    SDL_Rect chk_exp, chk_comb, chk_fusion, chk_grouping;
    SDL_Rect btn_calc, btn_cancel;
} Layout;
static Layout L;

/* ================= UTILIDADES ================= */
static int text_width(TTF_Font* f, const char* t) {
    if (!t || !*t) return 0;
    int w=0, h=0;
    TTF_SizeUTF8(f, t, &w, &h);
    return w;
}

static void draw_text(SDL_Renderer* r, TTF_Font* f, const char* t, int x, int y, SDL_Color col, int align) {
    if (!t || !*t || !f) return;
    SDL_Surface* s = TTF_RenderUTF8_Blended(f, t, col);
    if (!s) return;
    SDL_Texture* tx = SDL_CreateTextureFromSurface(r, s);
    if (!tx) { SDL_FreeSurface(s); return; }
    SDL_Rect d = {x, y, s->w, s->h};
    if (align == 1) d.x = x - s->w/2;
    else if (align == 2) d.x = x - s->w;
    SDL_RenderCopy(r, tx, NULL, &d);
    SDL_DestroyTexture(tx);
    SDL_FreeSurface(s);
}

static void fill_rect(SDL_Renderer* r, SDL_Rect rc, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r, &rc);
}

static void draw_card(SDL_Renderer* r, SDL_Rect rc, SDL_Color border, SDL_Color bg) {
    fill_rect(r, rc, border);
    SDL_Rect in = {rc.x+1, rc.y+1, rc.w-2, rc.h-2};
    fill_rect(r, in, bg);
}

/* ================= FORMATEO ================= */
static void format_number(const char* raw, int group_size, char* out, size_t out_size) {
    if (!raw || !*raw) { snprintf(out, out_size, "-"); return; }
    bool neg = (raw[0]=='-');
    const char* s = neg ? raw+1 : raw;
    const char* dot = strchr(s, '.');

    char ipart[512], dpart[64];
    ipart[0]=0; dpart[0]=0;
    if (dot) {
        size_t len = (size_t)(dot - s);
        if (len >= sizeof(ipart)) len = sizeof(ipart)-1;
        memcpy(ipart, s, len); ipart[len]=0;
        strncpy(dpart, dot+1, sizeof(dpart)-1);
    } else {
        strncpy(ipart, s, sizeof(ipart)-1);
        ipart[sizeof(ipart)-1]=0;
    }
    int il = (int)strlen(ipart);
    int first = il % group_size;
    if (first == 0) first = group_size;

    char g[512]; int p=0;
    if (neg) g[p++]='-';
    for (int i=0;i<il;i++){
        if (i>0 && (i-first)%group_size==0) g[p++]='.';
        g[p++]=ipart[i];
    }
    g[p]=0;
    if (dpart[0]) snprintf(out, out_size, "%s,%s", g, dpart);
    else snprintf(out, out_size, "%s", g);
}

static void format_duration(double ms, char* out, size_t out_size) {
    if (ms < 1000) { snprintf(out, out_size, "%6.1f ms", ms); return; }
    double sec = ms / 1000.0;
    if (sec < 60) { snprintf(out, out_size, "%4.1f s", sec); return; }
    
    int ts = (int)sec;
    int m = ts / 60;
    int s = ts % 60;
    if (m < 60) { snprintf(out, out_size, "%2dm %2ds", m, s); return; }
    
    int h = m / 60;
    m %= 60;
    if (h < 24) { snprintf(out, out_size, "%2dh %2dm", h, m); return; }
    
    int d = h / 24;
    h %= 24;
    snprintf(out, out_size, "%3dd %2dh %2dm", d, h, m);
}

static void format_datetime(uint64_t wms, char* out, size_t out_size) {
    time_t t=(time_t)(wms/1000);
    struct tm* tm=localtime(&t);
    if (!tm) { snprintf(out, out_size, "-"); return; }
    snprintf(out, out_size, "%02d/%02d/%04d %02d:%02d:%02d",
             tm->tm_mday, tm->tm_mon+1, tm->tm_year+1900,
             tm->tm_hour, tm->tm_min, tm->tm_sec);
}

/* ================= MPFR: FÓRMULA EXPLÍCITA ================= */
static int explicit_formula(const char* x_str, char* out, size_t out_size) {
    mpfr_prec_t prec = 256; // Más precisión para números de 47 dígitos
    mpfr_t x,R,lnx,sqrtx,corr,term,tmp,z,gamma,denom;
    mpfr_init2(x,prec); mpfr_init2(R,prec); mpfr_init2(lnx,prec);
    mpfr_init2(sqrtx,prec); mpfr_init2(corr,prec); mpfr_init2(term,prec);
    mpfr_init2(tmp,prec); mpfr_init2(z,prec); mpfr_init2(gamma,prec);
    mpfr_init2(denom,prec);

    if (mpfr_set_str(x, x_str, 10, MPFR_RNDN) != 0 || mpfr_sgn(x) <= 0) {
        snprintf(out, out_size, "0.0000");
        goto cleanup;
    }

    mpfr_log(lnx, x, MPFR_RNDN);
    mpfr_sqrt(sqrtx, x, MPFR_RNDN);

    mpfr_set_ui(R, 1, MPFR_RNDN);
    mpfr_set_ui(term, 1, MPFR_RNDN);
    for (int k=1;k<=50;k++){
        mpfr_mul(term, term, lnx, MPFR_RNDN);
        mpfr_div_ui(term, term, k, MPFR_RNDN);
        mpfr_div_ui(tmp, term, k, MPFR_RNDN);
        if (k+1 < N_ZETA) mpfr_set_str(z, ZETA_STR[k+1], 10, MPFR_RNDN);
        else               mpfr_set_ui(z, 1, MPFR_RNDN);
        mpfr_div(tmp, tmp, z, MPFR_RNDN);
        mpfr_add(R, R, tmp, MPFR_RNDN);
    }

    mpfr_set_ui(corr, 0, MPFR_RNDN);
    for (int i=0;i<N_ZEROS;i++){
        mpfr_set_str(gamma, ZEROS_STR[i], 10, MPFR_RNDN);
        mpfr_mul(tmp, gamma, lnx, MPFR_RNDN);
        mpfr_cos(tmp, tmp, MPFR_RNDN);
        mpfr_sqr(denom, gamma, MPFR_RNDN);
        mpfr_add_d(denom, denom, 0.25, MPFR_RNDN);
        mpfr_div(tmp, tmp, denom, MPFR_RNDN);
        mpfr_add(corr, corr, tmp, MPFR_RNDN);
    }
    mpfr_mul(corr, corr, sqrtx, MPFR_RNDN);
    mpfr_div(corr, corr, lnx, MPFR_RNDN);
    mpfr_sub(R, R, corr, MPFR_RNDN);

    mpfr_snprintf(out, out_size, "%.4Rf", R);

cleanup:
    mpfr_clear(x); mpfr_clear(R); mpfr_clear(lnx); mpfr_clear(sqrtx);
    mpfr_clear(corr); mpfr_clear(term); mpfr_clear(tmp); mpfr_clear(z);
    mpfr_clear(gamma); mpfr_clear(denom);
    return 0;
}

/* ================= COMBINATORIO ================= */
static int comb_worker(void* data) {
    uint64_t n = *(uint64_t*)data;
    g_worker_start_ms = (uint64_t)now_ms();

    if (n < 2) { g_comb_result=0; g_worker_done=1; return 0; }

    uint64_t r = (uint64_t)sqrt((double)n);
    while ((r+1) * (r+1) <= n) r++;
    while (r * r > n) r--;

    uint64_t* small = malloc((r+1) * sizeof(uint64_t));
    uint64_t* large = malloc((r+1) * sizeof(uint64_t));
    if (!small || !large) {
        free(small); free(large);
        g_worker_mem_error = 1;
        g_worker_done = 1;
        return 0;
    }
    g_prog_max = r;

    for (uint64_t i=1;i<=r;i++){
        small[i] = i - 1;
        large[i] = n / i - 1;
    }

    for (uint64_t p=2;p<=r;p++){
        if (g_cancel) { g_worker_cancelled = 1; break; }

        if (small[p] > small[p-1]) {
            uint64_t sp = small[p-1];
            uint64_t p2 = p * p;

            uint64_t max_i = n / p2;
            if (max_i > r) max_i = r;
            for (uint64_t i=1;i<=max_i;i++){
                uint64_t v  = n / i;
                uint64_t vp = v / p;
                uint64_t s_vp = (vp <= r) ? small[vp] : large[n / vp];
                large[i] -= s_vp - sp;
            }

            if (p2 <= r) {
                uint64_t v = r;
                for (;;) {
                    uint64_t vp = v / p;
                    small[v] -= small[vp] - sp;
                    if (v == p2) break;
                    v--;
                }
            }
        }
        g_prog_cur = p;
    }

    if (!g_worker_cancelled) g_comb_result = (n <= r) ? small[n] : large[1];

    free(small); free(large);
    g_prog_cur = r;
    g_worker_done = 1;
    return 0;
}

/* ================= PERSISTENCIA ================= */
static void config_path(char* buf, size_t sz) {
    const char* home = getenv("HOME");
    if (!home) home = getenv("USERPROFILE");
    if (!home) home = ".";
    snprintf(buf, sz, "%s/.iprimos_config", home);
}

static void save_config() {
    char path[512]; config_path(path, sizeof(path));
    FILE* f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "x=%s\n", app.inp.text);
    fprintf(f, "exp=%d\n", app.chk_exp);
    fprintf(f, "comb=%d\n", app.chk_comb);
    fprintf(f, "fusion=%d\n", app.chk_fusion);
    fprintf(f, "grouping=%d\n", app.chk_grouping);
    fprintf(f, "ram_idx=%d\n", app.ram_selected);
    fclose(f);
}

static void load_config() {
    strcpy(app.inp.text, "84610182677");
    app.chk_exp = app.chk_comb = app.chk_fusion = true;
    app.chk_grouping = false;
    app.ram_selected = 2; // 8 GB por defecto
    char path[512]; config_path(path, sizeof(path));
    FILE* f = fopen(path, "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            int v;
            if (sscanf(line, "x=%127s", app.inp.text) == 1) continue;
            if (sscanf(line, "exp=%d", &v) == 1) { app.chk_exp = v; continue; }
            if (sscanf(line, "comb=%d", &v) == 1) { app.chk_comb = v; continue; }
            if (sscanf(line, "fusion=%d", &v) == 1) { app.chk_fusion = v; continue; }
            if (sscanf(line, "grouping=%d", &v) == 1) { app.chk_grouping = v; continue; }
            if (sscanf(line, "ram_idx=%d", &v) == 1) { app.ram_selected = v; continue; }
        }
        fclose(f);
    }
    app.inp.cursor = strlen(app.inp.text);
    app.inp.has_sel = false;
}

/* ================= CARGA DE FUENTES ================= */
static TTF_Font* load_font_any(const char** paths, int size) {
    for (int i = 0; paths[i]; i++) {
        TTF_Font* f = TTF_OpenFont(paths[i], size);
        if (f) return f;
    }
    return NULL;
}

static void load_fonts() {
    static const char* sans[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/Library/Fonts/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:/Windows/Fonts/arial.ttf",
        "./DejaVuSans.ttf", NULL
    };
    static const char* mono[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/Library/Fonts/DejaVuSansMono.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "./DejaVuSansMono.ttf", NULL
    };
    F_TITLE   = load_font_any(sans, 24);
    F_H2      = load_font_any(sans, 17);
    F_SUB     = load_font_any(sans, 12);
    F_BODY    = load_font_any(sans, 14);
    F_MONO    = load_font_any(mono, 16);
    F_MONO_SM = load_font_any(mono, 12);
    F_MONO_LG = load_font_any(mono, 20);
    if (!F_TITLE) F_TITLE = F_BODY;
    if (!F_MONO)  F_MONO  = F_BODY;
    if (!F_MONO_SM) F_MONO_SM = F_SUB;
    if (!F_MONO_LG) F_MONO_LG = F_MONO;
}

/* ================= LAYOUT ================= */
static void compute_layout(int win_w) {
    int margin = 20;
    int content_x = margin;
    int content_w = win_w - 2*margin;

    // Input más ancho para soportar 47 dígitos visualmente
    L.input = (SDL_Rect){ content_x + 10, 88, 480, 30 };
    
    // Dropdown de RAM
    L.ram = (SDL_Rect){ content_x + 500, 88, 140, 30 };

    // Checkboxes (debajo del input)
    L.chk_exp      = (SDL_Rect){ content_x + 10, 132, 95,  20 };
    L.chk_comb     = (SDL_Rect){ content_x + 115, 132, 120, 20 };
    L.chk_fusion   = (SDL_Rect){ content_x + 245, 132, 80,  20 };
    L.chk_grouping = (SDL_Rect){ content_x + 335, 132, 145, 20 };

    L.btn_calc   = (SDL_Rect){ content_x + content_w - 160, 88, 160, 30 };
    L.btn_cancel = L.btn_calc;
}

/* ================= LÓGICA DE TEXTO ================= */
static void update_scroll(TextInput* inp, TTF_Font* font, int max_w) {
    if (!inp->text[0]) { inp->scroll_offset = 0; return; }
    int cw = text_width(font, "0"); 
    if (cw == 0) cw = 10;

    while (inp->scroll_offset > 0 && (inp->cursor - inp->scroll_offset) * cw < 2) {
        inp->scroll_offset--;
    }
    while (inp->scroll_offset < inp->cursor && (inp->cursor - inp->scroll_offset) * cw > max_w - 15) {
        inp->scroll_offset++;
    }
}

static void delete_selection(TextInput* inp) {
    if (!inp->has_sel) return;
    int start = inp->sel_start < inp->sel_end ? inp->sel_start : inp->sel_end;
    int end   = inp->sel_start < inp->sel_end ? inp->sel_end : inp->sel_start;
    memmove(&inp->text[start], &inp->text[end], strlen(inp->text + end) + 1);
    inp->cursor = start;
    inp->has_sel = false;
    save_config();
}

static void insert_text(TextInput* inp, const char* txt, int max_len) {
    if (inp->has_sel) delete_selection(inp);
    int len = strlen(inp->text);
    int slen = strlen(txt);
    if (len + slen > max_len) {
        slen = max_len - len;
        if (slen <= 0) return;
    }
    char tmp[256];
    strncpy(tmp, txt, slen);
    tmp[slen] = 0;

    memmove(&inp->text[inp->cursor + slen], &inp->text[inp->cursor], len - inp->cursor + 1);
    memcpy(&inp->text[inp->cursor], tmp, slen);
    inp->cursor += slen;
    save_config();
}

static void copy_to_clip(TextInput* inp) {
    if (!inp->has_sel) return;
    int start = inp->sel_start < inp->sel_end ? inp->sel_start : inp->sel_end;
    int end   = inp->sel_start < inp->sel_end ? inp->sel_end : inp->sel_start;
    char tmp[256];
    memcpy(tmp, &inp->text[start], end - start);
    tmp[end-start] = 0;
    SDL_SetClipboardText(tmp);
}

static void cut_to_clip(TextInput* inp) {
    if (!inp->has_sel) return;
    copy_to_clip(inp);
    delete_selection(inp);
}

static void paste_from_clip(TextInput* inp) {
    if (!SDL_HasClipboardText()) return;
    char* txt = SDL_GetClipboardText();
    if (txt) {
        char clean[256]; int j=0;
        for (int i=0; txt[i] && j<250; i++) {
            if (txt[i] >= '0' && txt[i] <= '9') clean[j++] = txt[i];
        }
        clean[j] = 0;
        if (j>0) insert_text(inp, clean, 47);
        SDL_free(txt);
    }
}

static int get_char_index(TextInput* inp, int mx, int ix, TTF_Font* font) {
    int cw = text_width(font, "0");
    if (cw == 0) cw = 10;
    int rel_x = mx - ix - 8;
    int idx = inp->scroll_offset + (rel_x + cw/2) / cw;
    int len = strlen(inp->text);
    if (idx < 0) idx = 0;
    if (idx > len) idx = len;
    return idx;
}

/* ================= DIBUJO ================= */
static void draw_input(SDL_Renderer* r) {
    SDL_Rect rc = L.input;
    fill_rect(r, rc, app.input_focused ? C_PURPLE : C_BORDER);
    SDL_Rect inin = {rc.x+1, rc.y+1, rc.w-2, rc.h-2};
    fill_rect(r, inin, C_BG_INPUT);

    int cw = text_width(F_MONO, "0");
    if (cw == 0) cw = 10;
    update_scroll(&app.inp, F_MONO, rc.w - 16);

    int tx = rc.x + 8;
    int ty = rc.y + (rc.h - 16)/2;

    SDL_RenderSetClipRect(r, &inin);

    if (app.inp.has_sel) {
        int start = app.inp.sel_start < app.inp.sel_end ? app.inp.sel_start : app.inp.sel_end;
        int end   = app.inp.sel_start < app.inp.sel_end ? app.inp.sel_end : app.inp.sel_start;
        int x1 = tx + (start - app.inp.scroll_offset) * cw;
        int x2 = tx + (end - app.inp.scroll_offset) * cw;
        if (x1 < tx) x1 = tx;
        if (x2 > rc.x + rc.w - 8) x2 = rc.x + rc.w - 8;
        if (x1 < x2) fill_rect(r, (SDL_Rect){x1, ty, x2-x1, 18}, C_SEL_BG);
    }

    char buf[256];
    strncpy(buf, app.inp.text, sizeof(buf)-1); buf[sizeof(buf)-1]=0;
    int scx = tx + (0 - app.inp.scroll_offset) * cw;
    draw_text(r, F_MONO, buf, scx, ty, C_WHITE, 0);

    if (app.input_focused && ((int)(now_ms()/500) & 1)) {
        int cx = tx + (app.inp.cursor - app.inp.scroll_offset) * cw;
        fill_rect(r, (SDL_Rect){cx, ty, 2, 18}, C_WHITE);
    }
    SDL_RenderSetClipRect(r, NULL);
}

static void draw_context_menu(SDL_Renderer* r) {
    if (!app.menu.visible) return;
    const char* items[] = {"Cortar", "Copiar", "Pegar", "Seleccionar todo"};
    int item_h = 24, menu_w = 140;
    int menu_h = 4 * item_h;

    SDL_Rect bg = {app.menu.x, app.menu.y, menu_w, menu_h};
    fill_rect(r, bg, C_BORDER);
    SDL_Rect in = {bg.x+1, bg.y+1, bg.w-2, bg.h-2};
    fill_rect(r, in, C_BG_CARD);

    for (int i=0; i<4; i++) {
        SDL_Rect item_rc = {app.menu.x+1, app.menu.y + 1 + i*item_h, menu_w-2, item_h};
        if (app.menu.hover == i) fill_rect(r, item_rc, C_PURPLE_BG);
        draw_text(r, F_BODY, items[i], item_rc.x + 10, item_rc.y + 5, C_TEXT_MAIN, 0);
    }
}

static void draw_ram_dropdown(SDL_Renderer* r) {
    SDL_Rect rc = L.ram;
    fill_rect(r, rc, C_BORDER);
    SDL_Rect in = {rc.x+1, rc.y+1, rc.w-2, rc.h-2};
    fill_rect(r, in, C_BG_INPUT);

    char text[32];
    snprintf(text, sizeof(text), "%d GB", RAM_OPTIONS[app.ram_selected]);
    draw_text(r, F_BODY, text, rc.x + 12, rc.y + 7, C_TEXT_MAIN, 0);
    draw_text(r, F_BODY, "v", rc.x + rc.w - 20, rc.y + 7, C_TEXT_MUTED, 0);

    if (app.ram_menu_open) {
        int item_h = 28;
        SDL_Rect menu = {rc.x, rc.y + rc.h, rc.w, N_RAM_OPTIONS * item_h};
        
        fill_rect(r, menu, C_BORDER);
        SDL_Rect min = {menu.x+1, menu.y+1, menu.w-2, menu.h-2};
        fill_rect(r, min, C_BG_CARD);

        int mx, my;
        SDL_GetMouseState(&mx, &my);

        for (int i = 0; i < N_RAM_OPTIONS; i++) {
            SDL_Rect item = {rc.x + 1, rc.y + rc.h + 1 + i*item_h, rc.w - 2, item_h};
            bool hover = (mx >= item.x && mx <= item.x + item.w && my >= item.y && my <= item.y + item.h);
            
            if (hover) fill_rect(r, item, C_PURPLE_BG);
            else if (i == app.ram_selected) fill_rect(r, item, C_BG_BODY);

            char opt_text[32];
            snprintf(opt_text, sizeof(opt_text), "%d GB", RAM_OPTIONS[i]);
            draw_text(r, F_BODY, opt_text, item.x + 12, item.y + 6, C_TEXT_MAIN, 0);
        }
    }
}

static void draw_ui(SDL_Renderer* r, int win_w) {
    SDL_SetRenderDrawColor(r, C_BG_BODY.r, C_BG_BODY.g, C_BG_BODY.b, 255);
    SDL_RenderClear(r);

    int margin = 20;
    int content_x = margin;
    int content_w = win_w - 2*margin;

    draw_text(r, F_TITLE, "Pi(x) sin Criba", content_x, 8, C_PURPLE, 0);
    int tW = text_width(F_TITLE, "Pi(x) sin Criba");
    draw_text(r, F_SUB, "Explícito (50 cifras), Combinatorio y Fusión", content_x + tW + 14, 20, C_TEXT_MUTED, 0);
    fill_rect(r, (SDL_Rect){content_x, 52, content_w, 1}, C_BORDER);

    // Controles superiores (ahora más altos)
    SDL_Rect ctl = {content_x, 60, content_w, 104};
    draw_card(r, ctl, C_BORDER, C_BG_CARD);

    draw_text(r, F_SUB, "Valor de x (máx 47 dígitos):", L.input.x, 70, C_TEXT_MUTED, 0);
    draw_input(r);

    draw_text(r, F_SUB, "Límite de RAM:", L.ram.x, 70, C_TEXT_MUTED, 0);
    draw_ram_dropdown(r);

    struct { SDL_Rect* r; const char* label; bool* v; SDL_Color col; } cbs[] = {
        {&L.chk_exp,      "Explícito",       &app.chk_exp,      C_TEXT_MAIN},
        {&L.chk_comb,     "Combinatorio",    &app.chk_comb,     C_TEXT_MAIN},
        {&L.chk_fusion,   "Fusión",          &app.chk_fusion,   C_TEXT_MAIN},
        {&L.chk_grouping, "Agrupar de a 6",  &app.chk_grouping, C_YELLOW}
    };
    for (int i=0;i<4;i++){
        SDL_Rect* hb = cbs[i].r;
        int bx = hb->x, by = hb->y + 2;
        SDL_Rect sq = {bx, by, 16, 16};
        fill_rect(r, sq, *cbs[i].v ? C_PURPLE_BG : C_BORDER);
        SDL_Rect sqi = {bx+2, by+2, 12, 12};
        fill_rect(r, sqi, *cbs[i].v ? C_PURPLE_BG : C_BG_INPUT);
        if (*cbs[i].v) draw_text(r, F_BODY, "✓", bx+1, by-1, C_WHITE, 0);
        draw_text(r, F_BODY, cbs[i].label, bx+22, by, cbs[i].col, 0);
    }

    if (!app.calculating) {
        SDL_Rect b = L.btn_calc;
        fill_rect(r, b, C_PURPLE_BG);
        int tw = text_width(F_BODY, "Calcular");
        draw_text(r, F_BODY, "Calcular", b.x + (b.w - tw)/2, b.y + 7, C_WHITE, 0);
    } else {
        bool cancelando = (g_cancel && !g_worker_done);
        SDL_Rect b = L.btn_cancel;
        fill_rect(r, b, cancelando ? C_BTN_DISABLED : C_RED);
        const char* txt = cancelando ? "Cancelando..." : "Cancelar";
        int tw = text_width(F_BODY, txt);
        draw_text(r, F_BODY, txt, b.x + (b.w - tw)/2, b.y + 7, C_WHITE, 0);
    }

    int y = 176; // Bajado por el aumento del top-control
    if (app.progress_visible) {
        SDL_Rect pg = {content_x, y, content_w, 110};
        draw_card(r, pg, C_BORDER, C_BG_CARD);
        int px = pg.x + 14;
        int pw = pg.w - 28;

        char pct[32];
        float prog = 0;
        if (g_prog_max > 0) prog = (float)g_prog_cur / (float)g_prog_max;
        if (prog > 1) prog = 1;
        snprintf(pct, sizeof(pct), "%.2f%%", prog*100.0f);
        draw_text(r, F_BODY, "Procesando...", px, pg.y+8, C_TEXT_MAIN, 0);
        draw_text(r, F_BODY, pct, pg.x + pg.w - 14, pg.y+8, C_TEXT_MAIN, 2);

        SDL_Rect bar_bg = {px, pg.y+30, pw, 8};
        fill_rect(r, bar_bg, C_BORDER);
        int fillw = (int)(pw * prog);
        if (fillw > 0) fill_rect(r, (SDL_Rect){px, pg.y+30, fillw, 8}, C_PURPLE_BG);

        char bufs[8][256];
        uint64_t cur = g_prog_cur, mx = g_prog_max;
        double elapsed = now_ms() - g_worker_start_ms;
        double estRemain = 0;
        if (cur > 0 && mx > 0) estRemain = elapsed / cur * (double)(mx - cur);
        double minR = estRemain * 0.8, maxR = estRemain * 1.2;

        char d1[64], d2[64], d3[64], d4[64], d5[64];
        format_duration(elapsed, d1, sizeof(d1));
        format_duration(minR, d2, sizeof(d2));
        format_duration(maxR, d3, sizeof(d3));

        uint64_t nowWall = (uint64_t)time(NULL) * 1000ULL;
        format_datetime(nowWall - (uint64_t)elapsed, d4, sizeof(d4));
        char finMin[64], finMax[64];
        format_datetime(nowWall + (uint64_t)minR, finMin, sizeof(finMin));
        format_datetime(nowWall + (uint64_t)maxR, finMax, sizeof(finMax));
        snprintf(d5, sizeof(d5), "%s - %s", finMin, finMax);

        int gap = 6;
        int cw = (pw - 2*gap) / 3;
        SDL_Rect cells[3] = {
            {px, pg.y+46, cw, 20},
            {px + cw + gap, pg.y+46, cw, 20},
            {px + 2*(cw+gap), pg.y+46, cw, 20}
        };
        snprintf(bufs[0], sizeof(bufs[0]), "Procesando: %llu / %llu", (unsigned long long)cur, (unsigned long long)mx);
        snprintf(bufs[1], sizeof(bufs[1]), "Transcurrido: %s", d1);
        snprintf(bufs[2], sizeof(bufs[2]), "Restante: %s - %s", d2, d3);

        for (int i=0;i<3;i++){
            fill_rect(r, cells[i], C_DETAIL_BG);
            draw_text(r, F_MONO_SM, bufs[i], cells[i].x+6, cells[i].y+4, C_TEXT_MUTED, 0);
        }

        int cw2 = (pw - gap) / 2;
        SDL_Rect c2[2] = {
            {px, pg.y+72, cw2, 20},
            {px + cw2 + gap, pg.y+72, cw2, 20}
        };
        snprintf(bufs[3], sizeof(bufs[3]), "Inicio: %s", d4);
        snprintf(bufs[4], sizeof(bufs[4]), "Fin: %s", d5);

        for (int i=0;i<2;i++){
            fill_rect(r, c2[i], C_DETAIL_BG);
            draw_text(r, F_MONO_SM, bufs[3+i], c2[i].x+6, c2[i].y+4, C_TEXT_MUTED, 0);
        }
        y += 122;
    }

    struct {
        const char* title;
        const char* subtitle;
        SDL_Color border;
        SDL_Color title_col;
        SDL_Color bg;
        const char* val;
        const char* time_str;
        bool enabled;
    } rows[4];

    char orig_disp[1024];
    format_number(app.inp.text, app.chk_grouping ? 6 : 3, orig_disp, sizeof(orig_disp));

    char exp_disp[1024] = "-", comb_disp[64] = "-", fusion_disp[64] = "-";
    char exp_t[64]="Tiempo: -", comb_t[64]="Tiempo: -", fusion_t[64]="Tiempo: -";

    if (app.has_exp) {
        format_number(app.res_exp, app.chk_grouping ? 6 : 3, exp_disp, sizeof(exp_disp));
        char d[32]; format_duration(app.time_exp, d, sizeof(d));
        snprintf(exp_t, sizeof(exp_t), "Tiempo: %s", d);
    }
    if (app.has_comb) {
        char tmp[64];
        snprintf(tmp, sizeof(tmp), "%llu", (unsigned long long)g_comb_result);
        format_number(tmp, app.chk_grouping ? 6 : 3, comb_disp, sizeof(comb_disp));
        char d[32]; format_duration(app.time_comb, d, sizeof(d));
        snprintf(comb_t, sizeof(comb_t), "Tiempo: %s", d);
        strncpy(fusion_disp, comb_disp, sizeof(fusion_disp));
        char d2[32]; format_duration(app.time_fusion, d2, sizeof(d2));
        snprintf(fusion_t, sizeof(fusion_t), "Tiempo: %s", d2);
    }
    if (app.last_exceeded) {
        strcpy(comb_disp, "Límite excedido (RAM o > uint64)");
        strcpy(fusion_disp, "Límite excedido (RAM o > uint64)");
    }

    rows[0] = (typeof(rows[0])){"Número Original", "Valor de entrada (x)",
        C_PURPLE, C_PURPLE, C_ROW_ORIGINAL, orig_disp, "", true};
    rows[1] = (typeof(rows[1])){"1. Fórmula Explícita", "Riemann R(x) (50 cifras de precisión)",
        C_BORDER_PURPLE, C_PURPLE, C_BG_CARD, exp_disp, exp_t, app.chk_exp};
    rows[2] = (typeof(rows[2])){"2. Combinatorio", "Algoritmo Lucy_Hedgehog (Exacto)",
        C_BORDER_BLUE, C_BLUE, C_BG_CARD, comb_disp, comb_t, app.chk_comb};
    rows[3] = (typeof(rows[3])){"3. Fusión", "Híbrido (Exacto + Rápido)",
        C_BORDER_GREEN, C_GREEN, C_BG_CARD, fusion_disp, fusion_t, app.chk_fusion};

    for (int i=0;i<4;i++){
        SDL_Rect rc = {content_x, y, content_w, 72};
        SDL_Color bg = rows[i].bg;
        if (!rows[i].enabled) {
            bg.r = bg.r*6/10; bg.g = bg.g*6/10; bg.b = bg.b*6/10;
        }
        draw_card(r, rc, rows[i].border, bg);

        draw_text(r, F_H2, rows[i].title, rc.x+16, rc.y+12, rows[i].title_col, 0);
        draw_text(r, F_SUB, rows[i].subtitle, rc.x+16, rc.y+36, C_TEXT_MUTED, 0);

        draw_text(r, F_MONO_LG, rows[i].val, rc.x + rc.w - 16, rc.y+12, C_WHITE, 2);
        if (rows[i].time_str[0])
            draw_text(r, F_MONO_SM, rows[i].time_str, rc.x + rc.w - 16, rc.y+42, C_TEXT_MUTED, 2);

        y += 80;
    }

    draw_context_menu(r);
    draw_ram_dropdown(r); // Dibujar al final para que quede encima de todo
}

/* ================= LÓGICA PRINCIPAL ================= */
static void start_calculation() {
    if (app.inp.text[0] == 0) return;

    app.has_exp = app.has_comb = app.has_fusion = false;
    app.last_exceeded = false;
    app.res_exp[0]=0;
    app.time_exp=app.time_comb=app.time_fusion=0;

    if (app.chk_exp || app.chk_fusion) {
        double t0 = now_ms();
        explicit_formula(app.inp.text, app.res_exp, sizeof(app.res_exp));
        app.time_exp = now_ms() - t0;
        app.has_exp = true;
    }

    // Verificar límites del Combinatorio
    bool is_too_big_for_uint64 = false;
    if (strlen(app.inp.text) > 20) {
        is_too_big_for_uint64 = true;
    } else if (strlen(app.inp.text) == 20) {
        if (strcmp(app.inp.text, "18446744073709551615") > 0) is_too_big_for_uint64 = true;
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

    // Verificar límite de RAM
    double r_est = sqrt((double)xn);
    double ram_needed = r_est * 16.0; // 2 arrays * 8 bytes * r
    double ram_limit = RAM_OPTIONS[app.ram_selected] * 1024.0 * 1024.0 * 1024.0;
    if (ram_needed > ram_limit) {
        app.last_exceeded = true;
        app.has_comb = false;
        return;
    }

    g_comb_n = (uint64_t)xn;
    g_cancel = 0;
    g_worker_done = 0;
    g_worker_cancelled = 0;
    g_worker_mem_error = 0;
    g_prog_cur = 0;
    g_prog_max = 1;
    g_comb_result = 0;
    app.calculating = true;
    app.progress_visible = true;
    g_thread = SDL_CreateThread(comb_worker, "comb", &g_comb_n);
}

static void menu_action(int action) {
    if (action == 0) cut_to_clip(&app.inp);
    else if (action == 1) copy_to_clip(&app.inp);
    else if (action == 2) paste_from_clip(&app.inp);
    else if (action == 3) {
        app.inp.sel_start = 0;
        app.inp.sel_end = strlen(app.inp.text);
        app.inp.has_sel = true;
    }
    app.menu.visible = false;
}

static void handle_click(SDL_Event* e) {
    int mx = e->button.x, my = e->button.y;

    if (app.menu.visible) {
        if (e->button.button == SDL_BUTTON_LEFT) {
            int item_h = 24;
            int rel_y = my - app.menu.y - 1;
            if (mx >= app.menu.x && mx <= app.menu.x + 140 &&
                rel_y >= 0 && rel_y < 4 * item_h) {
                menu_action(rel_y / item_h);
                return;
            } else app.menu.visible = false;
        } else app.menu.visible = false;
    }

    if (app.ram_menu_open) {
        int item_h = 28;
        int rel_y = my - (L.ram.y + L.ram.h);
        if (mx >= L.ram.x && mx <= L.ram.x + L.ram.w && rel_y >= 0 && rel_y < N_RAM_OPTIONS * item_h) {
            app.ram_selected = rel_y / item_h;
            save_config();
        }
        app.ram_menu_open = false;
        return;
    }

    if (e->button.button == SDL_BUTTON_RIGHT) {
        if (mx>=L.input.x && mx<L.input.x+L.input.w &&
            my>=L.input.y && my<L.input.y+L.input.h) {
            app.menu.visible = true;
            app.menu.x = mx;
            app.menu.y = my;
            app.input_focused = true;
            SDL_StartTextInput();
            return;
        }
    }

    if (e->button.button == SDL_BUTTON_LEFT) {
        // Dropdown de RAM
        if (mx>=L.ram.x && mx<L.ram.x+L.ram.w && my>=L.ram.y && my<L.ram.y+L.ram.h) {
            app.ram_menu_open = !app.ram_menu_open;
            return;
        }

        if (mx>=L.input.x && mx<L.input.x+L.input.w && my>=L.input.y && my<L.input.y+L.input.h) {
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

        if (mx>=L.chk_exp.x && mx<L.chk_exp.x+L.chk_exp.w && my>=L.chk_exp.y && my<L.chk_exp.y+L.chk_exp.h) app.chk_exp = !app.chk_exp;
        else if (mx>=L.chk_comb.x && mx<L.chk_comb.x+L.chk_comb.w && my>=L.chk_comb.y && my<L.chk_comb.y+L.chk_comb.h) app.chk_comb = !app.chk_comb;
        else if (mx>=L.chk_fusion.x && mx<L.chk_fusion.x+L.chk_fusion.w && my>=L.chk_fusion.y && my<L.chk_fusion.y+L.chk_fusion.h) app.chk_fusion = !app.chk_fusion;
        else if (mx>=L.chk_grouping.x && mx<L.chk_grouping.x+L.chk_grouping.w && my>=L.chk_grouping.y && my<L.chk_grouping.y+L.chk_grouping.h) app.chk_grouping = !app.chk_grouping;

        else if (!app.calculating && mx>=L.btn_calc.x && mx<L.btn_calc.x+L.btn_calc.w && my>=L.btn_calc.y && my<L.btn_calc.y+L.btn_calc.h) start_calculation();
        else if (app.calculating && !g_worker_done && mx>=L.btn_cancel.x && mx<L.btn_cancel.x+L.btn_cancel.w && my>=L.btn_cancel.y && my<L.btn_cancel.y+L.btn_cancel.h) g_cancel = 1;

        save_config();
    }
}

static void handle_event(SDL_Event* e, bool* quit) {
    switch (e->type) {
    case SDL_QUIT: *quit = true; break;
    case SDL_MOUSEBUTTONDOWN: handle_click(e); break;
    case SDL_MOUSEBUTTONUP:
        if (e->button.button == SDL_BUTTON_LEFT) app.inp.dragging = false;
        break;
    case SDL_MOUSEMOTION:
        if (app.menu.visible) {
            int item_h = 24;
            int rel_y = e->motion.y - app.menu.y - 1;
            if (e->motion.x >= app.menu.x && e->motion.x <= app.menu.x + 140 && rel_y >= 0 && rel_y < 4 * item_h)
                app.menu.hover = rel_y / item_h;
            else app.menu.hover = -1;
        }
        if (app.inp.dragging) {
            int idx = get_char_index(&app.inp, e->motion.x, L.input.x, F_MONO);
            if (idx != app.inp.cursor) {
                app.inp.cursor = idx;
                app.inp.sel_end = idx;
                if (app.inp.sel_end != app.inp.sel_start) app.inp.has_sel = true;
            }
        }
        break;
    case SDL_TEXTINPUT:
        if (app.input_focused) {
            char clean[128]; int j=0;
            for (const char* p = e->text.text; *p; p++) {
                if (*p>='0' && *p<='9') clean[j++] = *p;
            }
            clean[j] = 0;
            if (j > 0) insert_text(&app.inp, clean, 47);
        }
        break;
    case SDL_KEYDOWN:
        if (app.input_focused) {
            SDL_Keymod mod = SDL_GetModState();
            bool shift = (mod & KMOD_SHIFT);
            bool ctrl  = (mod & KMOD_CTRL);
            int len = strlen(app.inp.text);

            if (ctrl) {
                if (e->key.keysym.sym == SDLK_a) {
                    app.inp.sel_start = 0;
                    app.inp.sel_end = len;
                    app.inp.has_sel = true;
                    app.inp.cursor = len;
                } else if (e->key.keysym.sym == SDLK_c) copy_to_clip(&app.inp);
                else if (e->key.keysym.sym == SDLK_v) paste_from_clip(&app.inp);
                else if (e->key.keysym.sym == SDLK_x) cut_to_clip(&app.inp);
                else if (e->key.keysym.sym == SDLK_RETURN) start_calculation();
            } else {
                if (e->key.keysym.sym == SDLK_BACKSPACE) {
                    if (app.inp.has_sel) delete_selection(&app.inp);
                    else if (app.inp.cursor > 0) {
                        memmove(&app.inp.text[app.inp.cursor-1], &app.inp.text[app.inp.cursor], len - app.inp.cursor + 1);
                        app.inp.cursor--;
                        save_config();
                    }
                } else if (e->key.keysym.sym == SDLK_DELETE) {
                    if (app.inp.has_sel) delete_selection(&app.inp);
                    else if (app.inp.cursor < len) {
                        memmove(&app.inp.text[app.inp.cursor], &app.inp.text[app.inp.cursor+1], len - app.inp.cursor);
                        save_config();
                    }
                } else if (e->key.keysym.sym == SDLK_LEFT) {
                    if (!shift && app.inp.has_sel) {
                        app.inp.cursor = app.inp.sel_start < app.inp.sel_end ? app.inp.sel_start : app.inp.sel_end;
                        app.inp.has_sel = false;
                    } else {
                        if (app.inp.cursor > 0) app.inp.cursor--;
                        if (shift) { app.inp.sel_end = app.inp.cursor; app.inp.has_sel = (app.inp.sel_end != app.inp.sel_start); }
                        else { app.inp.sel_start = app.inp.cursor; app.inp.has_sel = false; }
                    }
                } else if (e->key.keysym.sym == SDLK_RIGHT) {
                    if (!shift && app.inp.has_sel) {
                        app.inp.cursor = app.inp.sel_start > app.inp.sel_end ? app.inp.sel_start : app.inp.sel_end;
                        app.inp.has_sel = false;
                    } else {
                        if (app.inp.cursor < len) app.inp.cursor++;
                        if (shift) { app.inp.sel_end = app.inp.cursor; app.inp.has_sel = (app.inp.sel_end != app.inp.sel_start); }
                        else { app.inp.sel_start = app.inp.cursor; app.inp.has_sel = false; }
                    }
                } else if (e->key.keysym.sym == SDLK_HOME) {
                    app.inp.cursor = 0;
                    if (shift) { app.inp.sel_end = 0; app.inp.has_sel = (app.inp.sel_end != app.inp.sel_start); }
                    else { app.inp.sel_start = 0; app.inp.has_sel = false; }
                } else if (e->key.keysym.sym == SDLK_END) {
                    app.inp.cursor = len;
                    if (shift) { app.inp.sel_end = len; app.inp.has_sel = (app.inp.sel_end != app.inp.sel_start); }
                    else { app.inp.sel_start = len; app.inp.has_sel = false; }
                } else if (e->key.keysym.sym == SDLK_ESCAPE) {
                    app.input_focused = false;
                    SDL_StopTextInput();
                } else if (e->key.keysym.sym == SDLK_RETURN) start_calculation();
            }
        }
        break;
    }
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    if (TTF_Init() != 0) return 1;
    perf_freq = SDL_GetPerformanceFrequency();

    SDL_Window* win = SDL_CreateWindow("Pi(x) sin Criba - C + SDL2",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1200, 680, SDL_WINDOW_SHOWN); // Ventana más ancha
    if (!win) return 1;

    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) return 1;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    load_fonts();
    load_config();
    compute_layout(1200);

    bool quit = false;
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) handle_event(&e, &quit);

        if (app.calculating && g_worker_done) {
            app.calculating = false;
            app.progress_visible = false;
            if (g_worker_mem_error) app.last_exceeded = true;
            else if (!g_worker_cancelled) {
                app.has_comb = true;
                app.time_comb = now_ms() - (double)g_worker_start_ms;
                app.time_fusion = app.time_comb;
                app.has_fusion = true;
            }
            if (g_thread) { SDL_WaitThread(g_thread, NULL); g_thread = NULL; }
        }

        draw_ui(ren, 1200);
        SDL_RenderPresent(ren);
    }

    if (g_thread) { g_cancel = 1; SDL_WaitThread(g_thread, NULL); }
    save_config();
    TTF_Quit();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
