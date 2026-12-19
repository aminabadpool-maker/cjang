#include "cj_note_vec_sync_v1.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define CJ_VEC_MAX_DIM 256u

typedef struct {
    int used;
    long note_id;
    size_t dim;
    float data[CJ_VEC_MAX_DIM];
} cj_vec_slot_t;

struct cj_note_vec_sync {
    pthread_mutex_t lock;
    int enabled;
    size_t capacity;
    cj_vec_slot_t *slots;
};

cj_note_vec_sync_t *cj_note_vec_sync_create(size_t capacity, int enabled) {
    if (capacity == 0) return NULL;
    cj_note_vec_sync_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    ctx->slots = calloc(capacity, sizeof(*ctx->slots));
    if (!ctx->slots) {
        free(ctx);
        return NULL;
    }
    if (pthread_mutex_init(&ctx->lock, NULL) != 0) {
        free(ctx->slots);
        free(ctx);
        return NULL;
    }
    ctx->capacity = capacity;
    ctx->enabled = enabled ? 1 : 0;
    return ctx;
}

void cj_note_vec_sync_destroy(cj_note_vec_sync_t *ctx) {
    if (!ctx) return;
    pthread_mutex_destroy(&ctx->lock);
    free(ctx->slots);
    free(ctx);
}

void cj_note_vec_sync_set_enabled(cj_note_vec_sync_t *ctx, int enabled) {
    if (!ctx) return;
    pthread_mutex_lock(&ctx->lock);
    ctx->enabled = enabled ? 1 : 0;
    pthread_mutex_unlock(&ctx->lock);
}

cj_vec_sync_status_t cj_note_vec_sync_upsert(
    cj_note_vec_sync_t *ctx,
    long note_id,
    const float *vec,
    size_t dim
) {
    if (!ctx || !vec || dim == 0 || dim > CJ_VEC_MAX_DIM || note_id < 0) {
        return CJ_VEC_SYNC_ERR_ARG;
    }
    pthread_mutex_lock(&ctx->lock);
    if (!ctx->enabled) {
        pthread_mutex_unlock(&ctx->lock);
        return CJ_VEC_SYNC_DISABLED;
    }
    size_t free_idx = ctx->capacity;
    for (size_t i = 0; i < ctx->capacity; ++i) {
        if (ctx->slots[i].used && ctx->slots[i].note_id == note_id) {
            ctx->slots[i].dim = dim;
            memcpy(ctx->slots[i].data, vec, dim * sizeof(float));
            pthread_mutex_unlock(&ctx->lock);
            return CJ_VEC_SYNC_OK;
        }
        if (!ctx->slots[i].used && free_idx == ctx->capacity) {
            free_idx = i;
        }
    }
    if (free_idx == ctx->capacity) {
        pthread_mutex_unlock(&ctx->lock);
        return CJ_VEC_SYNC_ERR_CAP;
    }
    ctx->slots[free_idx].used = 1;
    ctx->slots[free_idx].note_id = note_id;
    ctx->slots[free_idx].dim = dim;
    memcpy(ctx->slots[free_idx].data, vec, dim * sizeof(float));
    pthread_mutex_unlock(&ctx->lock);
    return CJ_VEC_SYNC_OK;
}

cj_vec_sync_status_t cj_note_vec_sync_delete(
    cj_note_vec_sync_t *ctx,
    long note_id
) {
    if (!ctx || note_id < 0) return CJ_VEC_SYNC_ERR_ARG;
    pthread_mutex_lock(&ctx->lock);
    if (!ctx->enabled) {
        pthread_mutex_unlock(&ctx->lock);
        return CJ_VEC_SYNC_DISABLED;
    }
    for (size_t i = 0; i < ctx->capacity; ++i) {
        if (ctx->slots[i].used && ctx->slots[i].note_id == note_id) {
            memset(&ctx->slots[i], 0, sizeof(ctx->slots[i]));
            pthread_mutex_unlock(&ctx->lock);
            return CJ_VEC_SYNC_OK;
        }
    }
    pthread_mutex_unlock(&ctx->lock);
    return CJ_VEC_SYNC_ERR_NOT_FOUND;
}

size_t cj_note_vec_sync_count(cj_note_vec_sync_t *ctx) {
    if (!ctx) return 0;
    size_t n = 0;
    pthread_mutex_lock(&ctx->lock);
    for (size_t i = 0; i < ctx->capacity; ++i) {
        if (ctx->slots[i].used) n++;
    }
    pthread_mutex_unlock(&ctx->lock);
    return n;
}
