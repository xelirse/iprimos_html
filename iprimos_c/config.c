#include "config.h"
#include "app.h"
#include "worker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void config_path(char* buf, size_t sz) {
    const char* home = getenv("HOME");
    if (!home) home = getenv("USERPROFILE");
    if (!home) home = ".";
    snprintf(buf, sz, "%s/.iprimos_config", home);
}

void save_config(void) {
    char path[512];
    config_path(path, sizeof(path));

    FILE* f = fopen(path, "w");
    if (!f) return;

    fprintf(f, "x=%s\n", app.inp.text);
    fprintf(f, "exp=%d\n", app.chk_exp ? 1 : 0);
    fprintf(f, "comb=%d\n", app.chk_comb ? 1 : 0);
    fprintf(f, "fusion=%d\n", app.chk_fusion ? 1 : 0);
    fprintf(f, "grouping=%d\n", app.chk_grouping ? 1 : 0);
    fprintf(f, "ram_idx=%d\n", app.ram_selected);
    fprintf(f, "autosave=%d\n", app.chk_autosave ? 1 : 0);
    fprintf(f, "autosave_idx=%d\n", app.autosave_idx);
    fprintf(f, "tab=%d\n", app.active_tab);
    fclose(f);
}

void load_config(void) {
    strcpy(app.inp.text, "84610182677");
    app.chk_exp = true;
    app.chk_comb = true;
    app.chk_fusion = true;
    app.chk_grouping = false;
    app.ram_selected = 2;          /* 8 GB por defecto */
    app.chk_autosave = true;
    app.autosave_idx = 0;          /* 15 minutos por defecto */
    app.autosave_menu_open = false;
    app.active_tab = 0;

    app.session_status[0] = 0;
    app.session_count = 0;
    app.current_session_file[0] = 0;

    char path[512];
    config_path(path, sizeof(path));

    FILE* f = fopen(path, "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            int v;
            if (sscanf(line, "x=%127s", app.inp.text) == 1) continue;
            if (sscanf(line, "exp=%d", &v) == 1) { app.chk_exp = (v != 0); continue; }
            if (sscanf(line, "comb=%d", &v) == 1) { app.chk_comb = (v != 0); continue; }
            if (sscanf(line, "fusion=%d", &v) == 1) { app.chk_fusion = (v != 0); continue; }
            if (sscanf(line, "grouping=%d", &v) == 1) { app.chk_grouping = (v != 0); continue; }
            if (sscanf(line, "ram_idx=%d", &v) == 1) { app.ram_selected = v; continue; }
            if (sscanf(line, "autosave=%d", &v) == 1) { app.chk_autosave = (v != 0); continue; }
            if (sscanf(line, "autosave_idx=%d", &v) == 1) { app.autosave_idx = v; continue; }
            if (sscanf(line, "tab=%d", &v) == 1) { app.active_tab = v; continue; }
        }
        fclose(f);
    }

    if (app.ram_selected < 0) app.ram_selected = 0;
    if (app.ram_selected >= N_RAM_OPTIONS) app.ram_selected = N_RAM_OPTIONS - 1;

    if (app.autosave_idx < 0) app.autosave_idx = 0;
    if (app.autosave_idx >= N_AUTOSAVE_OPTIONS) app.autosave_idx = N_AUTOSAVE_OPTIONS - 1;

    if (app.active_tab < 0 || app.active_tab > 1) app.active_tab = 0;

    g_autosave_interval_ms =
        (uint64_t)AUTOSAVE_MINUTES[app.autosave_idx] * 60ULL * 1000ULL;
    g_session_autosave = app.chk_autosave ? 1 : 0;

    app.inp.cursor = (int)strlen(app.inp.text);
    app.inp.has_sel = false;
    app.inp.sel_start = app.inp.cursor;
    app.inp.sel_end = app.inp.cursor;
    app.inp.dragging = false;
    app.inp.scroll_offset = 0;
}
