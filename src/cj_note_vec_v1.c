#include "cj_note_vec_v1.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CJ_VEC_MAGIC 0x434A5631u /* "CJV1" */

typedef struct {
    uint32_t magic;
    uint32_t dim;
    uint32_t count;
    uint32_t reserved;
} cj_vec_hdr_t;

static uint64_t fnv1a_step(uint64_t h, unsigned char b) {
    h ^= (uint64_t)b;
    h *= 1099511628211ULL;
    return h;
}

static void l2_normalize(float v[CJ_NOTE_VEC_DIM]) {
    double sum = 0.0;
    for (size_t i = 0; i < CJ_NOTE_VEC_DIM; ++i) {
        sum += (double)v[i] * (double)v[i];
    }
    if (sum <= 1e-12) {
        return;
    }
    float inv = (float)(1.0 / sqrt(sum));
    for (size_t i = 0; i < CJ_NOTE_VEC_DIM; ++i) {
        v[i] *= inv;
    }
}

void cj_note_vec_init(cj_note_vec_index_t *idx) {
    if (!idx) return;
    memset(idx, 0, sizeof(*idx));
}

void cj_note_vec_embed_text(const char *text, float out[CJ_NOTE_VEC_DIM]) {
    memset(out, 0, sizeof(float) * CJ_NOTE_VEC_DIM);
    if (!text) return;

    uint64_t h = 14695981039346656037ULL;
    size_t pos = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        unsigned char c = *p;
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + ('a' - 'A'));
        h = fnv1a_step(h, c);
        size_t bucket = (size_t)(h % CJ_NOTE_VEC_DIM);
        float sign = ((h >> 63) & 1u) ? -1.0f : 1.0f;
        out[bucket] += sign * (1.0f + (float)(pos % 7u) * 0.05f);
        ++pos;
    }
    l2_normalize(out);
}

static int find_slot(const cj_note_vec_index_t *idx, uint64_t note_id) {
    for (size_t i = 0; i < idx->count; ++i) {
        if (idx->items[i].active && idx->items[i].note_id == note_id) {
            return (int)i;
        }
    }
    return -1;
}

int cj_note_vec_upsert(cj_note_vec_index_t *idx, uint64_t note_id, const char *text) {
    if (!idx || !text || note_id == 0) return -1;

    int slot = find_slot(idx, note_id);
    if (slot >= 0) {
        idx->items[slot].note_id = note_id;
        idx->items[slot].active = 1;
        cj_note_vec_embed_text(text, idx->items[slot].vec);
        return 0;
    }

    if (idx->count >= CJ_NOTE_VEC_MAX) return -2;

    cj_note_vec_entry_t *e = &idx->items[idx->count++];
    e->note_id = note_id;
    e->active = 1;
    cj_note_vec_embed_text(text, e->vec);
    return 0;
}

int cj_note_vec_remove(cj_note_vec_index_t *idx, uint64_t note_id) {
    if (!idx || note_id == 0) return -1;
    int slot = find_slot(idx, note_id);
    if (slot < 0) return 1;
    idx->items[slot].active = 0;
    memset(idx->items[slot].vec, 0, sizeof(idx->items[slot].vec));
    return 0;
}

static float dot_prod(const float a[CJ_NOTE_VEC_DIM], const float b[CJ_NOTE_VEC_DIM]) {
    double acc = 0.0;
    for (size_t i = 0; i < CJ_NOTE_VEC_DIM; ++i) {
        acc += (double)a[i] * (double)b[i];
    }
    return (float)acc;
}

size_t cj_note_vec_search(const cj_note_vec_index_t *idx,
                          const char *query,
                          cj_note_vec_hit_t *hits,
                          size_t max_hits) {
    if (!idx || !query || !hits || max_hits == 0) return 0;

    float qv[CJ_NOTE_VEC_DIM];
    cj_note_vec_embed_text(query, qv);

    size_t out_n = 0;
    for (size_t i = 0; i < idx->count; ++i) {
        if (!idx->items[i].active) continue;
        float score = dot_prod(qv, idx->items[i].vec);

        size_t ins = out_n;
        if (ins > max_hits) ins = max_hits;
        if (out_n < max_hits) {
            hits[out_n].note_id = idx->items[i].note_id;
            hits[out_n].score = score;
            ++out_n;
        } else if (score > hits[out_n - 1].score) {
            hits[out_n - 1].note_id = idx->items[i].note_id;
            hits[out_n - 1].score = score;
        } else {
            continue;
        }

        for (size_t k = out_n - 1; k > 0 && hits[k].score > hits[k - 1].score; --k) {
            cj_note_vec_hit_t tmp = hits[k - 1];
            hits[k - 1] = hits[k];
            hits[k] = tmp;
        }
        (void)ins;
    }
    return out_n;
}

int cj_note_vec_save(const cj_note_vec_index_t *idx, const char *path) {
    if (!idx || !path) return -1;
    FILE *fp = fopen(path, "wb");
    if (!fp) return -2;

    cj_vec_hdr_t hdr = {
        .magic = CJ_VEC_MAGIC,
        .dim = CJ_NOTE_VEC_DIM,
        .count = (uint32_t)idx->count,
        .reserved = 0
    };
    if (fwrite(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        return -3;
    }
    if (idx->count > 0 &&
        fwrite(idx->items, sizeof(cj_note_vec_entry_t), idx->count, fp) != idx->count) {
        fclose(fp);
        return -4;
    }
    if (fclose(fp) != 0) return -5;
    return 0;
}

int cj_note_vec_load(cj_note_vec_index_t *idx, const char *path) {
    if (!idx || !path) return -1;
    FILE *fp = fopen(path, "rb");
    if (!fp) return -2;

    cj_vec_hdr_t hdr;
    if (fread(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        return -3;
    }
    if (hdr.magic != CJ_VEC_MAGIC || hdr.dim != CJ_NOTE_VEC_DIM || hdr.count > CJ_NOTE_VEC_MAX) {
        fclose(fp);
        return -4;
    }

    cj_note_vec_init(idx);
    if (hdr.count > 0 &&
        fread(idx->items, sizeof(cj_note_vec_entry_t), hdr.count, fp) != hdr.count) {
        fclose(fp);
        return -5;
    }
    idx->count = hdr.count;
    fclose(fp);
    return 0;
}
