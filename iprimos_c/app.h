#ifndef APP_H
#define APP_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define MAX_INPUT_DIGITS 47
#define INPUT_BUF_SIZE   128
#define MAX_SESSION_ITEMS 7

typedef struct {
    char text[INPUT_BUF_SIZE];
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
    int ram_selected;
    bool chk_exp, chk_comb, chk_fusion, chk_grouping;
    char res_exp[1024];
    char res_exp_inf[1024];
    char res_exp_sup[1024];
    double time_exp, time_comb, time_fusion;
    bool has_exp, has_comb, has_fusion;
    bool calculating;
    bool progress_visible;
    bool input_focused;
    bool last_exceeded;
    bool comb_cancelled;

    double exp_val;
    double exp_err;
    bool has_exp_val;

    /* Pestaña Sesiones */
    int active_tab;          /* 0 = Calculadora, 1 = Sesiones */
    bool chk_autosave;
    int autosave_idx;        /* índice en AUTOSAVE_MINUTES */
    bool autosave_menu_open;
    char session_status[256];
    char session_files[MAX_SESSION_ITEMS][256];
    char session_labels[MAX_SESSION_ITEMS][256];
    int session_count;
    char current_session_file[256];
} AppState;

typedef struct {
    SDL_Rect input;
    SDL_Rect ram;
    SDL_Rect chk_exp, chk_comb, chk_fusion, chk_grouping;
    SDL_Rect btn_calc, btn_cancel;

    SDL_Rect tab_calc;
    SDL_Rect tab_sessions;
    SDL_Rect chk_autosave;
    SDL_Rect autosave_select;
    SDL_Rect btn_free_session;
    SDL_Rect btn_save_session;
    SDL_Rect session_items[MAX_SESSION_ITEMS];
} Layout;

extern AppState app;
extern Layout L;

extern const int RAM_OPTIONS[];
extern const int N_RAM_OPTIONS;

extern const int AUTOSAVE_MINUTES[];
extern const int N_AUTOSAVE_OPTIONS;

void compute_layout(int win_w);

#endif
