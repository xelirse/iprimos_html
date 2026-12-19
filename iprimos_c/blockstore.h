#ifndef BLOCKSTORE_H
#define BLOCKSTORE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef struct BlockStore BlockStore;

typedef void (*BsFillFn)(uint64_t block_index, uint64_t start_idx,
                         uint32_t count, uint64_t* out, void* ctx);

BlockStore* bs_create(uint64_t entries, uint64_t ram_limit_bytes);
void bs_destroy(BlockStore* bs);

void bs_init_blocks(BlockStore* bs, BsFillFn fn, void* ctx);

uint64_t bs_get(BlockStore* bs, uint64_t idx);
void     bs_set(BlockStore* bs, uint64_t idx, uint64_t val);

void bs_free_small_dead(BlockStore* bs, uint64_t p);
void bs_free_large_dead(BlockStore* bs, uint64_t n, uint64_t p);

/* Getters para no exponer la definición de struct BlockStore */
uint64_t bs_entries(const BlockStore* bs);
uint64_t bs_num_blocks(const BlockStore* bs);

/* Serialización */
void bs_flush_all(BlockStore* bs);
bool bs_save_blocks(BlockStore* bs, FILE* f);
BlockStore* bs_load_blocks(FILE* f, uint64_t ram_limit);

#endif
