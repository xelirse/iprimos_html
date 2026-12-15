#include "input.h"
#include "util.h"
#include "config.h"
#include <string.h>
#include <stdlib.h>

void update_scroll(TextInput* inp, TTF_Font* font, int max_w) {
    if (!inp->text[0]) {
        inp->scroll_offset = 0;
        return;
    }

    int cw = text_width(font, "0");
    if (cw == 0) cw = 10;

    while (inp->scroll_offset > 0 &&
           (inp->cursor - inp->scroll_offset) * cw < 2) {
        inp->scroll_offset--;
    }

    while (inp->scroll_offset < inp->cursor &&
           (inp->cursor - inp->scroll_offset) * cw > max_w - 15) {
        inp->scroll_offset++;
    }
}

void delete_selection(TextInput* inp) {
    if (!inp->has_sel) return;

    int start = inp->sel_start < inp->sel_end ? inp->sel_start : inp->sel_end;
    int end   = inp->sel_start < inp->sel_end ? inp->sel_end : inp->sel_start;

    memmove(&inp->text[start], &inp->text[end],
            strlen(inp->text + end) + 1);
    inp->cursor = start;
    inp->has_sel = false;
    save_config();
}

void insert_text(TextInput* inp, const char* txt, int max_len) {
    if (inp->has_sel) delete_selection(inp);

    int len = (int)strlen(inp->text);
    int slen = (int)strlen(txt);
    if (len + slen > max_len) {
        slen = max_len - len;
        if (slen <= 0) return;
    }

    char tmp[256];
    if (slen > (int)sizeof(tmp) - 1) slen = (int)sizeof(tmp) - 1;
    memcpy(tmp, txt, (size_t)slen);
    tmp[slen] = 0;

    memmove(&inp->text[inp->cursor + slen], &inp->text[inp->cursor],
            (size_t)(len - inp->cursor + 1));
    memcpy(&inp->text[inp->cursor], tmp, (size_t)slen);
    inp->cursor += slen;
    save_config();
}

void copy_to_clip(TextInput* inp) {
    if (!inp->has_sel) return;

    int start = inp->sel_start < inp->sel_end ? inp->sel_start : inp->sel_end;
    int end   = inp->sel_start < inp->sel_end ? inp->sel_end : inp->sel_start;

    char tmp[256];
    int n = end - start;
    if (n < 0) n = 0;
    if (n > (int)sizeof(tmp) - 1) n = (int)sizeof(tmp) - 1;

    memcpy(tmp, &inp->text[start], (size_t)n);
    tmp[n] = 0;
    SDL_SetClipboardText(tmp);
}

void cut_to_clip(TextInput* inp) {
    if (!inp->has_sel) return;
    copy_to_clip(inp);
    delete_selection(inp);
}

void paste_from_clip(TextInput* inp) {
    if (!SDL_HasClipboardText()) return;

    char* txt = SDL_GetClipboardText();
    if (!txt) return;

    char clean[256];
    int j = 0;
    for (int i = 0; txt[i] && j < (int)sizeof(clean) - 1; i++) {
        if (txt[i] >= '0' && txt[i] <= '9') clean[j++] = txt[i];
    }
    clean[j] = 0;

    if (j > 0) insert_text(inp, clean, MAX_INPUT_DIGITS);
    SDL_free(txt);
}

int get_char_index(TextInput* inp, int mx, int ix, TTF_Font* font) {
    int cw = text_width(font, "0");
    if (cw == 0) cw = 10;

    int rel_x = mx - ix - 8;
    int idx = inp->scroll_offset + (rel_x + cw / 2) / cw;

    int len = (int)strlen(inp->text);
    if (idx < 0) idx = 0;
    if (idx > len) idx = len;
    return idx;
}
