#ifndef INPUT_H
#define INPUT_H

#include "app.h"
#include "fonts.h"

void update_scroll(TextInput* inp, TTF_Font* font, int max_w);
void delete_selection(TextInput* inp);
void insert_text(TextInput* inp, const char* txt, int max_len);
void copy_to_clip(TextInput* inp);
void cut_to_clip(TextInput* inp);
void paste_from_clip(TextInput* inp);
int get_char_index(TextInput* inp, int mx, int ix, TTF_Font* font);

#endif
