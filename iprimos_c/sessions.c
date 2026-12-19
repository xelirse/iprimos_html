#include "sessions.h"
#include "worker.h"
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#define SESS_MKDIR(p) _mkdir(p)
#else
#define SESS_MKDIR(p) mkdir(p, 0755)
#endif

typedef struct {
    char filename[256];
    char x_str[128];
    char res_exp[1024];
    char res_exp_inf[1024];
    char res_exp_sup[1024];
    uint64_t n, r, p, comb_partial, comb_result;
    double time_exp, time_comb, time_fusion, exp_val, exp_err;
    bool completed;
    bool has_small, has_large;
    int ram_selected;
    bool chk_exp, chk_comb, chk_fusion, chk_grouping;
    bool has_exp, has_comb, has_fusion, has_exp_val;
} SessionInfo;

static void write_fixed(FILE* f, const char* s, size_t n) {
    if (n == 0) return;
    char buf[1024];
    if (n > sizeof(buf)) n = sizeof(buf);
    memset(buf, 0, n);
    if (s) {
        size_t len = strlen(s);
        if (len > n - 1) len = n - 1;
        if (len > 0) memcpy(buf, s, len);
    }
    fwrite(buf, 1, n, f);
}

static void read_fixed(FILE* f, char* out, size_t n) {
    if (n == 0) return;
    char buf[1024];
    if (n > sizeof(buf)) n = sizeof(buf);
    size_t r = fread(buf, 1, n, f);
    if (r < n) memset(buf + r, 0, n - r);
    buf[n - 1] = 0;
    if (n > 1) memcpy(out, buf, n - 1);
    out[n - 1] = 0;
}

static bool write_session_header(FILE* f, BlockStore* small, BlockStore* large,
                                 uint64_t n, uint64_t r, uint64_t p,
                                 uint64_t partial, uint64_t result, int completed) {
    const char magic[8] = {'I','P','R','S','E','S','S','1'};
    if (fwrite(magic, 1, 8, f) != 8) return false;

    uint32_t version = 1;
    if (fwrite(&version, 4, 1, f) != 1) return false;

    uint8_t flags = (completed ? 1 : 0) |
                    (small ? 2 : 0) |
                    (large ? 4 : 0);
    if (fwrite(&flags, 1, 1, f) != 1) return false;

    uint8_t chk = (app.chk_exp ? 1 : 0) |
                  (app.chk_comb ? 2 : 0) |
                  (app.chk_fusion ? 4 : 0) |
                  (app.chk_grouping ? 8 : 0);
    if (fwrite(&chk, 1, 1, f) != 1) return false;

    uint8_t st = (app.has_exp ? 1 : 0) |
                 (app.has_comb ? 2 : 0) |
                 (app.has_fusion ? 4 : 0) |
                 (app.has_exp_val ? 8 : 0);
    if (fwrite(&st, 1, 1, f) != 1) return false;

    int32_t ram = app.ram_selected;
    if (fwrite(&ram, 4, 1, f) != 1) return false;

    uint64_t vals[5] = {n, r, p, partial, result};
    if (fwrite(vals, 8, 5, f) != 5) return false;

    double dvals[5] = {app.time_exp, app.time_comb, app.time_fusion,
                       app.exp_val, app.exp_err};
    if (fwrite(dvals, 8, 5, f) != 5) return false;

    write_fixed(f, app.inp.text, 128);
    write_fixed(f, app.res_exp, 1024);
    write_fixed(f, app.res_exp_inf, 1024);
    write_fixed(f, app.res_exp_sup, 1024);
    return true;
}

static bool read_session_header(FILE* f, SessionInfo* info) {
    char magic[8];
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "IPRSESS1", 8) != 0) {
        return false;
    }

    uint32_t version = 0;
    if (fread(&version, 4, 1, f) != 1 || version != 1) return false;

    uint8_t flags = 0, chk = 0, st = 0;
    if (fread(&flags, 1, 1, f) != 1) return false;
    if (fread(&chk, 1, 1, f) != 1) return false;
    if (fread(&st, 1, 1, f) != 1) return false;

    int32_t ram = 0;
    if (fread(&ram, 4, 1, f) != 1) return false;

    uint64_t vals[5];
    if (fread(vals, 8, 5, f) != 5) return false;

    double dvals[5];
    if (fread(dvals, 8, 5, f) != 5) return false;

    read_fixed(f, info->x_str, 128);
    read_fixed(f, info->res_exp, 1024);
    read_fixed(f, info->res_exp_inf, 1024);
    read_fixed(f, info->res_exp_sup, 1024);

    info->completed = (flags & 1) != 0;
    info->has_small = (flags & 2) != 0;
    info->has_large = (flags & 4) != 0;

    info->chk_exp = (chk & 1) != 0;
    info->chk_comb = (chk & 2) != 0;
    info->chk_fusion = (chk & 4) != 0;
    info->chk_grouping = (chk & 8) != 0;

    info->has_exp = (st & 1) != 0;
    info->has_comb = (st & 2) != 0;
    info->has_fusion = (st & 4) != 0;
    info->has_exp_val = (st & 8) != 0;

    info->ram_selected = (int)ram;

    info->n = vals[0];
    info->r = vals[1];
    info->p = vals[2];
    info->comb_partial = vals[3];
    info->comb_result = vals[4];

    info->time_exp = dvals[0];
    info->time_comb = dvals[1];
    info->time_fusion = dvals[2];
    info->exp_val = dvals[3];
    info->exp_err = dvals[4];
    return true;
}

void sessions_init(void) {
    if (SESS_MKDIR("sesiones") != 0) {
        if (errno != EEXIST) {
            /* ignorar */
        }
    }
}

bool session_save_current(BlockStore* small, BlockStore* large,
                          uint64_t n, uint64_t r, uint64_t p,
                          uint64_t partial, uint64_t result, int completed) {
    sessions_init();

    char path[512];
    const char* xname = app.inp.text[0] ? app.inp.text : "0";
    snprintf(path, sizeof(path), "sesiones/sesion_%s.bin", xname);

    const char* base = strrchr(path, '/');
    if (base) base++;
    else base = path;
    strncpy(app.current_session_file, base, sizeof(app.current_session_file) - 1);
    app.current_session_file[sizeof(app.current_session_file) - 1] = 0;

    FILE* f = fopen(path, "wb");
    if (!f) {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Error al abrir %.180s", path);
        return false;
    }

    bool ok = write_session_header(f, small, large, n, r, p,
                                   partial, result, completed);
    if (ok && small) ok = bs_save_blocks(small, f);
    if (ok && large) ok = bs_save_blocks(large, f);

    fclose(f);

    if (ok) {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Guardado: %.180s", path);
    } else {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Error al guardar %.180s", path);
    }
    return ok;
}

int sessions_list(char files[MAX_SESSION_ITEMS][256],
                  char labels[MAX_SESSION_ITEMS][256],
                  int max_items) {
    sessions_init();
    int count = 0;

    DIR* d = opendir("sesiones");
    if (!d) return 0;

    struct dirent* de;
    while ((de = readdir(d)) != NULL && count < max_items) {
        const char* name = de->d_name;
        if (strncmp(name, "sesion_", 7) != 0) continue;
        size_t len = strlen(name);
        if (len < 4 || strcmp(name + len - 4, ".bin") != 0) continue;

        char path[512];
        snprintf(path, sizeof(path), "sesiones/%s", name);

        FILE* f = fopen(path, "rb");
        if (!f) continue;

        SessionInfo info;
        memset(&info, 0, sizeof(info));
        bool ok = read_session_header(f, &info);
        fclose(f);
        if (!ok) continue;

        snprintf(files[count], 256, "%s", name);

        double pct = 0.0;
        if (info.r > 0) {
            pct = (double)info.p * 100.0 / (double)info.r;
        }

        if (info.completed) {
            snprintf(labels[count], 256,
                     "x=%s | COMPLETADO | Res=%llu",
                     info.x_str,
                     (unsigned long long)info.comb_result);
        } else {
            snprintf(labels[count], 256,
                     "x=%s | p=%llu/%llu (%.1f%%) | Parcial=%llu",
                     info.x_str,
                     (unsigned long long)info.p,
                     (unsigned long long)info.r,
                     pct,
                     (unsigned long long)info.comb_partial);
        }

        count++;
    }

    closedir(d);
    return count;
}

bool session_load_file(const char* filename) {
    if (app.calculating) {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Cancele el cálculo antes de cargar una sesión.");
        return false;
    }

    char path[512];
    snprintf(path, sizeof(path), "sesiones/%s", filename);

    FILE* f = fopen(path, "rb");
    if (!f) {
        snprintf(app.session_status, sizeof(app.session_status),
                 "No se pudo abrir %.180s", filename);
        return false;
    }

    SessionInfo info;
    memset(&info, 0, sizeof(info));
    if (!read_session_header(f, &info)) {
        fclose(f);
        snprintf(app.session_status, sizeof(app.session_status),
                 "Cabecera de sesión inválida.");
        return false;
    }

    strncpy(app.current_session_file, filename, sizeof(app.current_session_file) - 1);
    app.current_session_file[sizeof(app.current_session_file) - 1] = 0;

    strncpy(app.inp.text, info.x_str, INPUT_BUF_SIZE - 1);
    app.inp.text[INPUT_BUF_SIZE - 1] = 0;
    app.inp.cursor = (int)strlen(app.inp.text);
    app.inp.has_sel = false;
    app.inp.sel_start = app.inp.cursor;
    app.inp.sel_end = app.inp.cursor;
    app.inp.dragging = false;
    app.inp.scroll_offset = 0;

    strncpy(app.res_exp, info.res_exp, sizeof(app.res_exp) - 1);
    app.res_exp[sizeof(app.res_exp) - 1] = 0;
    strncpy(app.res_exp_inf, info.res_exp_inf, sizeof(app.res_exp_inf) - 1);
    app.res_exp_inf[sizeof(app.res_exp_inf) - 1] = 0;
    strncpy(app.res_exp_sup, info.res_exp_sup, sizeof(app.res_exp_sup) - 1);
    app.res_exp_sup[sizeof(app.res_exp_sup) - 1] = 0;

    app.chk_exp = info.chk_exp;
    app.chk_comb = info.chk_comb;
    app.chk_fusion = info.chk_fusion;
    app.chk_grouping = info.chk_grouping;

    if (info.ram_selected < 0) info.ram_selected = 0;
    if (info.ram_selected >= N_RAM_OPTIONS) info.ram_selected = N_RAM_OPTIONS - 1;
    app.ram_selected = info.ram_selected;

    app.time_exp = info.time_exp;
    app.time_comb = info.time_comb;
    app.time_fusion = info.time_fusion;
    app.exp_val = info.exp_val;
    app.exp_err = info.exp_err;
    app.has_exp_val = info.has_exp_val;

    app.calculating = false;
    app.progress_visible = false;
    app.comb_cancelled = false;
    app.last_exceeded = false;

    if (info.completed) {
        app.has_exp = info.has_exp;
        app.has_comb = true;
        app.has_fusion = info.has_fusion;
        g_comb_result = info.comb_result;
        g_comb_n = info.n;

        fclose(f);
        save_config();
        snprintf(app.session_status, sizeof(app.session_status),
                 "Sesión completada cargada: %.150s", filename);
        return true;
    }

    app.has_exp = info.has_exp;
    app.has_comb = false;
    app.has_fusion = false;

    if (info.has_small && info.has_large) {
        uint64_t ram_limit = (uint64_t)RAM_OPTIONS[app.ram_selected]
                             * 1024ULL * 1024ULL * 1024ULL;

        BlockStore* small = bs_load_blocks(f, ram_limit);
        BlockStore* large = small ? bs_load_blocks(f, ram_limit) : NULL;

        if (small && large) {
            if (g_resume_small) bs_destroy(g_resume_small);
            if (g_resume_large) bs_destroy(g_resume_large);

            g_resume_small = small;
            g_resume_large = large;
            g_resume_p = info.p;
            g_resume_valid = 1;

            g_comb_n = info.n;
            g_comb_partial = info.comb_partial;
            g_prog_cur = info.p;

            uint64_t ent = bs_entries(small);
            g_prog_max = (info.r > 0) ? info.r : (ent > 1 ? ent - 1 : 1);
        } else {
            if (small) bs_destroy(small);
            if (large) bs_destroy(large);
            g_resume_valid = 0;
        }
    } else {
        g_resume_valid = 0;
    }

    fclose(f);
    save_config();

    if (g_resume_valid) {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Cargada: %.120s - Presione Calcular para reanudar.", filename);
    } else {
        snprintf(app.session_status, sizeof(app.session_status),
                 "Cargada: %.120s (sin bloques reanudables).", filename);
    }
    return true;
}

void session_manual_save(void) {
    if (app.calculating) {
        g_save_requested = 1;
        snprintf(app.session_status, sizeof(app.session_status),
                 "Guardado solicitado...");
        return;
    }

    if (g_resume_valid && g_resume_small && g_resume_large) {
        uint64_t ent = bs_entries(g_resume_small);
        uint64_t r_val = (ent > 1) ? (ent - 1) : 1;

        bool ok = session_save_current(g_resume_small, g_resume_large,
                                       g_comb_n,
                                       r_val,
                                       g_resume_p,
                                       g_comb_partial,
                                       0, 0);
        snprintf(app.session_status, sizeof(app.session_status),
                 ok ? "Sesión parcial guardada." : "Error al guardar sesión.");
        return;
    }

    if (app.has_comb) {
        errno = 0;
        unsigned long long xn = strtoull(app.inp.text, NULL, 10);
        if (!errno && xn >= 2) {
            bool ok = session_save_current(NULL, NULL,
                                           (uint64_t)xn, 0, 0,
                                           g_comb_result, g_comb_result, 1);
            snprintf(app.session_status, sizeof(app.session_status),
                     ok ? "Sesión completada guardada." : "Error al guardar.");
            return;
        }
    }

    snprintf(app.session_status, sizeof(app.session_status),
             "No hay cálculo activo para guardar.");
}
