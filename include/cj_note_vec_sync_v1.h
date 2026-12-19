#ifndef CJ_NOTE_VEC_SYNC_V1_H
#define CJ_NOTE_VEC_SYNC_V1_H

#include <stddef.h>

typedef enum {
    CJ_VEC_SYNC_DISABLED = 0,
    CJ_VEC_SYNC_OK = 1,
    CJ_VEC_SYNC_ERR_ARG = -1,
    CJ_VEC_SYNC_ERR_NOT_FOUND = -2,
    CJ_VEC_SYNC_ERR_CAP = -3
} cj_vec_sync_status_t;

typedef struct cj_note_vec_sync cj_note_vec_sync_t;

cj_note_vec_sync_t *cj_note_vec_sync_create(size_t capacity, int enabled);
void cj_note_vec_sync_destroy(cj_note_vec_sync_t *ctx);
void cj_note_vec_sync_set_enabled(cj_note_vec_sync_t *ctx, int enabled);

cj_vec_sync_status_t cj_note_vec_sync_upsert(
    cj_note_vec_sync_t *ctx,
    long note_id,
    const float *vec,
    size_t dim
);

cj_vec_sync_status_t cj_note_vec_sync_delete(
    cj_note_vec_sync_t *ctx,
    long note_id
);

size_t cj_note_vec_sync_count(cj_note_vec_sync_t *ctx);

#endif
