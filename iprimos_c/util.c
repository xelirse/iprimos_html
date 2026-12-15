#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

static uint64_t perf_freq = 0;

void timing_init(void) {
    perf_freq = SDL_GetPerformanceFrequency();
}

double now_ms(void) {
    if (perf_freq == 0) return 0.0;
    return (double)SDL_GetPerformanceCounter() * 1000.0 / (double)perf_freq;
}

int text_width(TTF_Font* f, const char* t) {
    if (!f || !t || !*t) return 0;
    int w = 0, h = 0;
    TTF_SizeUTF8(f, t, &w, &h);
    return w;
}

void draw_text(SDL_Renderer* r, TTF_Font* f, const char* t,
               int x, int y, SDL_Color col, int align) {
    if (!r || !f || !t || !*t) return;
    SDL_Surface* s = TTF_RenderUTF8_Blended(f, t, col);
    if (!s) return;
    SDL_Texture* tx = SDL_CreateTextureFromSurface(r, s);
    if (!tx) { SDL_FreeSurface(s); return; }
    SDL_Rect d = {x, y, s->w, s->h};
    if (align == 1) d.x = x - s->w / 2;
    else if (align == 2) d.x = x - s->w;
    SDL_RenderCopy(r, tx, NULL, &d);
    SDL_DestroyTexture(tx);
    SDL_FreeSurface(s);
}

void fill_rect(SDL_Renderer* r, SDL_Rect rc, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r, &rc);
}

void draw_card(SDL_Renderer* r, SDL_Rect rc, SDL_Color border, SDL_Color bg) {
    fill_rect(r, rc, border);
    SDL_Rect in = {rc.x + 1, rc.y + 1, rc.w - 2, rc.h - 2};
    fill_rect(r, in, bg);
}

void format_number(const char* raw, int group_size, char* out, size_t out_size) {
    if (!raw || !*raw) {
        snprintf(out, out_size, "-");
        return;
    }

    bool neg = (raw[0] == '-');
    const char* s = neg ? raw + 1 : raw;
    const char* dot = strchr(s, '.');

    char ipart[512];
    char dpart[64];
    ipart[0] = 0;
    dpart[0] = 0;

    if (dot) {
        size_t len = (size_t)(dot - s);
        if (len >= sizeof(ipart)) len = sizeof(ipart) - 1;
        memcpy(ipart, s, len);
        ipart[len] = 0;
        strncpy(dpart, dot + 1, sizeof(dpart) - 1);
        dpart[sizeof(dpart) - 1] = 0;
    } else {
        strncpy(ipart, s, sizeof(ipart) - 1);
        ipart[sizeof(ipart) - 1] = 0;
    }

    int il = (int)strlen(ipart);
    int first = il % group_size;
    if (first == 0) first = group_size;

    char g[512];
    int p = 0;
    if (neg) g[p++] = '-';
    for (int i = 0; i < il; i++) {
        if (i > 0 && (i - first) % group_size == 0) g[p++] = '.';
        g[p++] = ipart[i];
    }
    g[p] = 0;

    if (dpart[0]) snprintf(out, out_size, "%s,%s", g, dpart);
    else snprintf(out, out_size, "%s", g);
}

void format_duration(double ms, char* out, size_t out_size) {
    if (ms < 0) { snprintf(out, out_size, "0.0 ms"); return; }
    if (ms < 1000) { snprintf(out, out_size, "%6.1f ms", ms); return; }

    double sec = ms / 1000.0;
    if (sec < 60) { snprintf(out, out_size, "%4.1f s", sec); return; }

    int64_t ts = (int64_t)sec;
    int64_t m = ts / 60;
    int64_t s = ts % 60;
    if (m < 60) {
        snprintf(out, out_size, "%2lldm %2llds", (long long)m, (long long)s);
        return;
    }

    int64_t h = m / 60;
    m %= 60;
    if (h < 24) {
        snprintf(out, out_size, "%2lldh %2lldm", (long long)h, (long long)m);
        return;
    }

    int64_t d = h / 24;
    h %= 24;
    snprintf(out, out_size, "%3lldd %2lldh %2lldm",
             (long long)d, (long long)h, (long long)m);
}

void format_duration_full(double ms, char* out, size_t out_size) {
    bool neg = (ms < 0.0);
    double a = neg ? -ms : ms;

    double total_sec_d = a / 1000.0;
    if (total_sec_d > 9.0e18) total_sec_d = 9.0e18;
    int64_t total_sec = (int64_t)total_sec_d;

    int64_t sec = total_sec % 60;
    int64_t total_min = total_sec / 60;
    int64_t min = total_min % 60;
    int64_t total_h = total_min / 60;
    int64_t hour = total_h % 24;
    int64_t total_days = total_h / 24;

    int64_t years = total_days / 365;
    int64_t rem_days = total_days % 365;
    int64_t months = rem_days / 30;
    int64_t days = rem_days % 30;

    char sign[2] = "";
    if (neg) strcpy(sign, "-");

    if (years > 0) {
        snprintf(out, out_size, "%s%3lldy %2lldmo %2lldd %2lldh %2lldm %2llds",
                 sign,
                 (long long)years, (long long)months, (long long)days,
                 (long long)hour, (long long)min, (long long)sec);
    } else if (months > 0) {
        snprintf(out, out_size, "%s%2lldmo %2lldd %2lldh %2lldm %2llds",
                 sign,
                 (long long)months, (long long)days,
                 (long long)hour, (long long)min, (long long)sec);
    } else if (days > 0) {
        snprintf(out, out_size, "%s%3lldd %2lldh %2lldm %2llds",
                 sign,
                 (long long)days,
                 (long long)hour, (long long)min, (long long)sec);
    } else if (hour > 0) {
        snprintf(out, out_size, "%s%2lldh %2lldm %2llds",
                 sign,
                 (long long)hour, (long long)min, (long long)sec);
    } else if (min > 0) {
        snprintf(out, out_size, "%s%2lldm %2llds",
                 sign,
                 (long long)min, (long long)sec);
    } else {
        snprintf(out, out_size, "%s%llds",
                 sign,
                 (long long)sec);
    }
}
void format_datetime(uint64_t wms, char* out, size_t out_size) {
    time_t t = (time_t)(wms / 1000ULL);
    struct tm* tm = localtime(&t);
    if (!tm) {
        snprintf(out, out_size, "-");
        return;
    }
    snprintf(out, out_size, "%02d/%02d/%04d %02d:%02d:%02d",
             tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900,
             tm->tm_hour, tm->tm_min, tm->tm_sec);
}
