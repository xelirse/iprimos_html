#ifndef SESSIONS_H
#define SESSIONS_H

#include <stdbool.h>
#include <stdint.h>
#include "app.h"
#include "blockstore.h"

void sessions_init(void);
bool session_save_current(BlockStore* small, BlockStore* large,
                          uint64_t n, uint64_t r, uint64_t p,
                          uint64_t partial, uint64_t result, int completed);
int sessions_list(char files[MAX_SESSION_ITEMS][256],
                  char labels[MAX_SESSION_ITEMS][256],
                  int max_items);
bool session_load_file(const char* filename);
void session_manual_save(void);

#endif
