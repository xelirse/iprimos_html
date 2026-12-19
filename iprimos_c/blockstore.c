#include "blockstore.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BS_BLOCK        1024u
#define BS_CACHE_SLOTS  512u
#define BS_NO_OFF       UINT64_MAX
#define BS_INVALID_TAG  UINT64_MAX

typedef struct {
    uint64_t tag;
    uint64_t* buf;
    bool dirty;
} CacheSlot;

struct BlockStore {
    uint64_t entries;
    uint64_t num_blocks;

    uint8_t*  alive;
    uint8_t** comp;
    uint32_t* comp_len;
    uint64_t* file_off;
    uint32_t* file_size;

    CacheSlot cache[BS_CACHE_SLOTS];

    uint64_t ram_used;
    uint64_t ram_limit;
    FILE* spill;

    uint64_t small_free_next;
    uint64_t large_prev_k1;
    uint64_t large_prev_k2;
    bool     large_prev_valid;
};

static void put_varint(uint8_t* out, size_t* pos, uint64_t v) {
    while (v >= 0x80) {
        out[(*pos)++] = (uint8_t)(v | 0x80);
        v >>= 7;
    }
    out[(*pos)++] = (uint8_t)v;
}

static bool get_varint(const uint8_t* in, size_t len, size_t* pos, uint64_t* out) {
    uint64_t v = 0;
    int shift = 0;
    while (*pos < len && shift <= 63) {
        uint8_t b = in[(*pos)++];
        v |= (uint64_t)(b & 0x7F) << shift;
        if (!(b & 0x80)) {
            *out = v;
            return true;
        }
        shift += 7;
    }
    return false;
}

static size_t compress_block(const uint64_t* in, uint32_t n,
                             uint8_t* out, size_t outcap) {
    if (outcap < 1) return 0;

    size_t pos = 0;
    out[pos++] = 0; /* modo: delta + zigzag varint */

    uint64_t prev = 0;
    for (uint32_t i = 0; i < n; i++) {
        int64_t d = (int64_t)(in[i] - prev);
        prev = in[i];
        uint64_t zz = ((uint64_t)d << 1) ^ (uint64_t)(d >> 63);
        if (pos + 10 > outcap) {
            pos = outcap + 1;
            break;
        }
        put_varint(out, &pos, zz);
    }

    if (pos < outcap && pos < (size_t)n * 8 + 1) {
        return pos;
    }

    if (outcap < 1 + (size_t)n * 8) return 0;
    out[0] = 1; /* modo raw */
    memcpy(out + 1, in, (size_t)n * 8);
    return 1 + (size_t)n * 8;
}

static void decompress_block(const uint8_t* in, size_t len,
                             uint64_t* out, uint32_t n) {
    if (len < 1) return;

    if (in[0] == 1) {
        if (len >= 1 + (size_t)n * 8) {
            memcpy(out, in + 1, (size_t)n * 8);
        }
        return;
    }

    size_t pos = 1;
    uint64_t prev = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t zz = 0;
        if (!get_varint(in, len, &pos, &zz)) break;
        int64_t d = (int64_t)((zz >> 1) ^ (uint64_t)(-(int64_t)(zz & 1)));
        prev = (uint64_t)((int64_t)prev + d);
        out[i] = prev;
    }
}

static void bs_store_block(BlockStore* bs, uint64_t k, const uint64_t* data) {
    uint32_t n = BS_BLOCK;
    size_t raw = (size_t)n * 8;
    uint8_t* tmp = (uint8_t*)malloc(raw + 32);
    if (!tmp) return;

    size_t clen = compress_block(data, n, tmp, raw + 32);
    if (clen == 0) {
        free(tmp);
        return;
    }

    if (bs->comp[k]) {
        free(bs->comp[k]);
        bs->ram_used -= bs->comp_len[k];
        bs->comp[k] = NULL;
    }
    bs->comp_len[k] = (uint32_t)clen;

    bool keep_ram = (bs->ram_limit == 0) ||
                    (bs->ram_used + clen <= bs->ram_limit);

    if (keep_ram) {
        bs->comp[k] = (uint8_t*)malloc(clen);
        if (bs->comp[k]) {
            memcpy(bs->comp[k], tmp, clen);
            bs->ram_used += clen;
        }
    } else if (bs->spill) {
        bool wrote = false;
        if (bs->file_off[k] != BS_NO_OFF && clen <= bs->file_size[k]) {
            if (fseek(bs->spill, (long)bs->file_off[k], SEEK_SET) == 0 &&
                fwrite(tmp, 1, clen, bs->spill) == clen) {
                fflush(bs->spill);
                wrote = true;
            }
        }
        if (!wrote) {
            fseek(bs->spill, 0, SEEK_END);
            long off = ftell(bs->spill);
            if (off >= 0 && fwrite(tmp, 1, clen, bs->spill) == clen) {
                fflush(bs->spill);
                bs->file_off[k] = (uint64_t)off;
                bs->file_size[k] = (uint32_t)clen;
            }
        }
    } else {
        bs->comp[k] = (uint8_t*)malloc(clen);
        if (bs->comp[k]) {
            memcpy(bs->comp[k], tmp, clen);
            bs->ram_used += clen;
        }
    }

    free(tmp);
}

static void bs_load_block(BlockStore* bs, uint64_t k, uint64_t* out) {
    if (bs->comp[k]) {
        decompress_block(bs->comp[k], bs->comp_len[k], out, BS_BLOCK);
        return;
    }
    if (bs->spill && bs->file_off[k] != BS_NO_OFF) {
        uint8_t* tmp = (uint8_t*)malloc(bs->comp_len[k]);
        if (!tmp) return;
        if (fseek(bs->spill, (long)bs->file_off[k], SEEK_SET) == 0 &&
            fread(tmp, 1, bs->comp_len[k], bs->spill) == bs->comp_len[k]) {
            decompress_block(tmp, bs->comp_len[k], out, BS_BLOCK);
        }
        free(tmp);
        return;
    }
    memset(out, 0, (size_t)BS_BLOCK * 8);
}

static uint64_t* bs_ensure(BlockStore* bs, uint64_t k) {
    uint32_t slot = (uint32_t)(k % BS_CACHE_SLOTS);
    CacheSlot* cs = &bs->cache[slot];

    if (cs->tag != k) {
        if (cs->tag != BS_INVALID_TAG && cs->dirty) {
            bs_store_block(bs, cs->tag, cs->buf);
        }
        cs->tag = k;
        cs->dirty = false;
        bs_load_block(bs, k, cs->buf);
    }
    return cs->buf;
}

BlockStore* bs_create(uint64_t entries, uint64_t ram_limit_bytes) {
    if (entries == 0) entries = 1;

    BlockStore* bs = (BlockStore*)calloc(1, sizeof(BlockStore));
    if (!bs) return NULL;

    bs->entries = entries;
    bs->num_blocks = (entries + BS_BLOCK - 1) / BS_BLOCK;
    bs->ram_limit = ram_limit_bytes;

    bs->alive     = (uint8_t*)calloc(bs->num_blocks, 1);
    bs->comp      = (uint8_t**)calloc(bs->num_blocks, sizeof(uint8_t*));
    bs->comp_len  = (uint32_t*)calloc(bs->num_blocks, sizeof(uint32_t));
    bs->file_off  = (uint64_t*)malloc(bs->num_blocks * sizeof(uint64_t));
    bs->file_size = (uint32_t*)calloc(bs->num_blocks, sizeof(uint32_t));

    for (uint64_t i = 0; i < bs->num_blocks; i++) {
        bs->file_off[i] = BS_NO_OFF;
    }

    for (uint32_t i = 0; i < BS_CACHE_SLOTS; i++) {
        bs->cache[i].tag = BS_INVALID_TAG;
        bs->cache[i].buf = (uint64_t*)malloc((size_t)BS_BLOCK * 8);
        bs->cache[i].dirty = false;
    }

    bs->spill = tmpfile();
    bs->small_free_next = 0;
    bs->large_prev_valid = false;

    return bs;
}

void bs_destroy(BlockStore* bs) {
    if (!bs) return;

    for (uint64_t i = 0; i < bs->num_blocks; i++) {
        if (bs->comp && bs->comp[i]) free(bs->comp[i]);
    }

    for (uint32_t i = 0; i < BS_CACHE_SLOTS; i++) {
        if (bs->cache[i].buf) free(bs->cache[i].buf);
    }

    if (bs->spill) fclose(bs->spill);

    free(bs->alive);
    free(bs->comp);
    free(bs->comp_len);
    free(bs->file_off);
    free(bs->file_size);
    free(bs);
}

uint64_t bs_entries(const BlockStore* bs) {
    return bs ? bs->entries : 0;
}

uint64_t bs_num_blocks(const BlockStore* bs) {
    return bs ? bs->num_blocks : 0;
}

void bs_init_blocks(BlockStore* bs, BsFillFn fn, void* ctx) {
    uint64_t* tmp = (uint64_t*)malloc((size_t)BS_BLOCK * 8);
    if (!tmp) return;

    for (uint64_t k = 0; k < bs->num_blocks; k++) {
        memset(tmp, 0, (size_t)BS_BLOCK * 8);

        uint64_t start = k * BS_BLOCK;
        uint64_t rem = bs->entries - start;
        uint32_t count = (rem >= BS_BLOCK) ? BS_BLOCK : (uint32_t)rem;

        fn(k, start, count, tmp, ctx);

        bs->alive[k] = 1;
        bs->comp_len[k] = 0;
        bs->comp[k] = NULL;
        bs_store_block(bs, k, tmp);
    }

    free(tmp);
}

uint64_t bs_get(BlockStore* bs, uint64_t idx) {
    if (idx >= bs->entries) return 0;

    uint64_t k = idx / BS_BLOCK;
    uint32_t off = (uint32_t)(idx % BS_BLOCK);

    if (k >= bs->num_blocks || !bs->alive[k]) return 0;

    uint64_t* buf = bs_ensure(bs, k);
    return buf[off];
}

void bs_set(BlockStore* bs, uint64_t idx, uint64_t val) {
    if (idx >= bs->entries) return;

    uint64_t k = idx / BS_BLOCK;
    uint32_t off = (uint32_t)(idx % BS_BLOCK);

    if (k >= bs->num_blocks || !bs->alive[k]) return;

    uint64_t* buf = bs_ensure(bs, k);
    buf[off] = val;
    bs->cache[k % BS_CACHE_SLOTS].dirty = true;
}

static void bs_free_block(BlockStore* bs, uint64_t k) {
    if (k >= bs->num_blocks || !bs->alive[k]) return;

    bs->alive[k] = 0;

    if (bs->comp[k]) {
        free(bs->comp[k]);
        bs->comp[k] = NULL;
        bs->ram_used -= bs->comp_len[k];
    }

    uint32_t slot = (uint32_t)(k % BS_CACHE_SLOTS);
    if (bs->cache[slot].tag == k) {
        bs->cache[slot].tag = BS_INVALID_TAG;
        bs->cache[slot].dirty = false;
    }
}

void bs_free_small_dead(BlockStore* bs, uint64_t p) {
    if (p <= 2) return;

    uint64_t dead_before = p - 1;

    while (bs->small_free_next < bs->num_blocks) {
        uint64_t k = bs->small_free_next;
        uint64_t end = (k + 1) * BS_BLOCK - 1;
        if (end >= bs->entries) end = bs->entries - 1;

        if (end < dead_before) {
            bs_free_block(bs, k);
            bs->small_free_next++;
        } else {
            break;
        }
    }
}

void bs_free_large_dead(BlockStore* bs, uint64_t n, uint64_t p) {
    if (p < 2) return;

    uint64_t p2 = p * p;
    uint64_t w = n / p2;

    uint64_t k1 = w / BS_BLOCK + 1;
    int64_t k2s = (int64_t)(p / BS_BLOCK) - 1;
    if (k2s < 0) return;

    uint64_t k2 = (uint64_t)k2s;
    if (k2 >= bs->num_blocks) k2 = bs->num_blocks - 1;
    if (k1 > k2) return;

    if (!bs->large_prev_valid) {
        for (uint64_t k = k1; k <= k2; k++) {
            bs_free_block(bs, k);
        }
        bs->large_prev_k1 = k1;
        bs->large_prev_k2 = k2;
        bs->large_prev_valid = true;
        return;
    }

    uint64_t prev1 = bs->large_prev_k1;
    uint64_t prev2 = bs->large_prev_k2;

    if (k1 < prev1) {
        for (uint64_t k = k1; k < prev1; k++) {
            bs_free_block(bs, k);
        }
    }
    if (k2 > prev2) {
        for (uint64_t k = prev2 + 1; k <= k2; k++) {
            bs_free_block(bs, k);
        }
    }

    bs->large_prev_k1 = (k1 < prev1) ? k1 : prev1;
    bs->large_prev_k2 = (k2 > prev2) ? k2 : prev2;
}

/* ================= Serialización ================= */

void bs_flush_all(BlockStore* bs) {
    if (!bs) return;

    for (uint32_t i = 0; i < BS_CACHE_SLOTS; i++) {
        CacheSlot* cs = &bs->cache[i];
        if (cs->tag != BS_INVALID_TAG && cs->dirty) {
            bs_store_block(bs, cs->tag, cs->buf);
            cs->dirty = false;
        }
    }
}

bool bs_save_blocks(BlockStore* bs, FILE* f) {
    if (!bs || !f) return false;

    bs_flush_all(bs);

    const char magic[4] = {'B', 'S', '0', '1'};
    if (fwrite(magic, 1, 4, f) != 4) return false;

    if (fwrite(&bs->entries, sizeof(uint64_t), 1, f) != 1) return false;
    if (fwrite(&bs->num_blocks, sizeof(uint64_t), 1, f) != 1) return false;
    if (fwrite(&bs->small_free_next, sizeof(uint64_t), 1, f) != 1) return false;
    if (fwrite(&bs->large_prev_k1, sizeof(uint64_t), 1, f) != 1) return false;
    if (fwrite(&bs->large_prev_k2, sizeof(uint64_t), 1, f) != 1) return false;

    uint8_t lv = bs->large_prev_valid ? 1 : 0;
    if (fwrite(&lv, 1, 1, f) != 1) return false;

    uint64_t* tmp_raw = NULL;

    for (uint64_t k = 0; k < bs->num_blocks; k++) {
        uint8_t al = bs->alive[k];
        if (fwrite(&al, 1, 1, f) != 1) return false;

        uint32_t clen = 0;
        const uint8_t* data = NULL;
        uint8_t* spill_buf = NULL;
        uint8_t* raw_buf = NULL;

        if (al) {
            if (bs->comp[k] && bs->comp_len[k] > 0) {
                data = bs->comp[k];
                clen = bs->comp_len[k];
            } else if (bs->spill &&
                       bs->file_off[k] != BS_NO_OFF &&
                       bs->file_size[k] > 0) {
                clen = bs->file_size[k];
                spill_buf = (uint8_t*)malloc(clen);
                if (spill_buf) {
                    if (fseek(bs->spill, (long)bs->file_off[k], SEEK_SET) == 0 &&
                        fread(spill_buf, 1, clen, bs->spill) == clen) {
                        data = spill_buf;
                    } else {
                        free(spill_buf);
                        spill_buf = NULL;
                        clen = 0;
                    }
                }
            }

            if (!data && clen == 0) {
                if (!tmp_raw) {
                    tmp_raw = (uint64_t*)malloc((size_t)BS_BLOCK * 8);
                }
                if (tmp_raw) {
                    bs_load_block(bs, k, tmp_raw);
                    uint8_t* cbuf = (uint8_t*)malloc((size_t)BS_BLOCK * 8 + 32);
                    if (cbuf) {
                        size_t c = compress_block(tmp_raw, BS_BLOCK, cbuf,
                                                  (size_t)BS_BLOCK * 8 + 32);
                        if (c > 0) {
                            raw_buf = cbuf;
                            data = cbuf;
                            clen = (uint32_t)c;
                        } else {
                            free(cbuf);
                        }
                    }
                }
            }
        }

        if (fwrite(&clen, sizeof(uint32_t), 1, f) != 1) {
            if (spill_buf) free(spill_buf);
            if (raw_buf) free(raw_buf);
            if (tmp_raw) free(tmp_raw);
            return false;
        }

        if (clen > 0 && data) {
            if (fwrite(data, 1, clen, f) != clen) {
                if (spill_buf) free(spill_buf);
                if (raw_buf) free(raw_buf);
                if (tmp_raw) free(tmp_raw);
                return false;
            }
        }

        if (spill_buf) free(spill_buf);
        if (raw_buf) free(raw_buf);
    }

    if (tmp_raw) free(tmp_raw);
    return true;
}

BlockStore* bs_load_blocks(FILE* f, uint64_t ram_limit) {
    if (!f) return NULL;

    char magic[4];
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "BS01", 4) != 0) {
        return NULL;
    }

    uint64_t entries = 0, num_blocks = 0, sfn = 0, lk1 = 0, lk2 = 0;
    if (fread(&entries, sizeof(uint64_t), 1, f) != 1) return NULL;
    if (fread(&num_blocks, sizeof(uint64_t), 1, f) != 1) return NULL;
    if (fread(&sfn, sizeof(uint64_t), 1, f) != 1) return NULL;
    if (fread(&lk1, sizeof(uint64_t), 1, f) != 1) return NULL;
    if (fread(&lk2, sizeof(uint64_t), 1, f) != 1) return NULL;

    uint8_t lv = 0;
    if (fread(&lv, 1, 1, f) != 1) return NULL;

    BlockStore* bs = bs_create(entries, ram_limit);
    if (!bs) return NULL;

    if (bs->num_blocks != num_blocks) {
        bs_destroy(bs);
        return NULL;
    }

    bs->small_free_next = sfn;
    bs->large_prev_k1 = lk1;
    bs->large_prev_k2 = lk2;
    bs->large_prev_valid = (lv != 0);

    for (uint64_t k = 0; k < num_blocks; k++) {
        uint8_t al = 0;
        if (fread(&al, 1, 1, f) != 1) {
            bs_destroy(bs);
            return NULL;
        }
        bs->alive[k] = al;

        uint32_t clen = 0;
        if (fread(&clen, sizeof(uint32_t), 1, f) != 1) {
            bs_destroy(bs);
            return NULL;
        }

        if (clen > 0) {
            uint8_t* buf = (uint8_t*)malloc(clen);
            if (!buf) {
                bs_destroy(bs);
                return NULL;
            }

            if (fread(buf, 1, clen, f) != clen) {
                free(buf);
                bs_destroy(bs);
                return NULL;
            }

            if (bs->ram_limit == 0 || bs->ram_used + clen <= bs->ram_limit) {
                bs->comp[k] = buf;
                bs->comp_len[k] = clen;
                bs->ram_used += clen;
            } else if (bs->spill) {
                fseek(bs->spill, 0, SEEK_END);
                long off = ftell(bs->spill);
                if (off >= 0 && fwrite(buf, 1, clen, bs->spill) == clen) {
                    fflush(bs->spill);
                    bs->file_off[k] = (uint64_t)off;
                    bs->file_size[k] = clen;
                }
                free(buf);
            } else {
                bs->comp[k] = buf;
                bs->comp_len[k] = clen;
                bs->ram_used += clen;
            }
        }
    }

    return bs;
}
