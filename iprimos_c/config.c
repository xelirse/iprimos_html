#include "config.h"
#include "app.h"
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
    fprintf(f, "exp=%d\n", app.chk_exp);
    fprintf(f, "comb=%d\n", app.chk_comb);
    fprintf(f, "fusion=%d\n", app.chk_fusion);
    fprintf(f, "grouping=%d\n", app.chk_grouping);
    fprintf(f, "ram_idx=%d\n", app.ram_selected);
    fclose(f);
}

void load_config(void) {
    strcpy(app.inp.text, "84610182677");
    app.chk_exp = true;
    app.chk_comb = true;
    app.chk_fusion = true;
    app.chk_grouping = false;
    app.ram_selected = 2; // 8 GB

    char path[512];
    config_path(path, sizeof(path));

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

    if (app.ram_selected < 0) app.ram_selected = 0;
    if (app.ram_selected >= N_RAM_OPTIONS) app.ram_selected = N_RAM_OPTIONS - 1;

    app.inp.cursor = (int)strlen(app.inp.text);
    app.inp.has_sel = false;
}
