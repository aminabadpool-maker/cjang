#ifndef CJ_NOTE_VEC_V1_H
#define CJ_NOTE_VEC_V1_H

#include <stddef.h>
#include <stdint.h>

#define CJ_NOTE_VEC_DIM 64u
#define CJ_NOTE_VEC_MAX 1024u

typedef struct {
    uint64_t note_id;
    float vec[CJ_NOTE_VEC_DIM];
    int active;
} cj_note_vec_entry_t;

typedef struct {
    size_t count;
    cj_note_vec_entry_t items[CJ_NOTE_VEC_MAX];
} cj_note_vec_index_t;

typedef struct {
    uint64_t note_id;
    float score;
} cj_note_vec_hit_t;

void cj_note_vec_init(cj_note_vec_index_t *idx);
void cj_note_vec_embed_text(const char *text, float out[CJ_NOTE_VEC_DIM]);
int  cj_note_vec_upsert(cj_note_vec_index_t *idx, uint64_t note_id, const char *text);
int  cj_note_vec_remove(cj_note_vec_index_t *idx, uint64_t note_id);
size_t cj_note_vec_search(const cj_note_vec_index_t *idx,
                          const char *query,
                          cj_note_vec_hit_t *hits,
                          size_t max_hits);
int  cj_note_vec_save(const cj_note_vec_index_t *idx, const char *path);
int  cj_note_vec_load(cj_note_vec_index_t *idx, const char *path);

#endif
