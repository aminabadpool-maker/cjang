#include "cj_note_vec_sync_v1.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>

static void *worker_upsert(void *arg) {
    cj_note_vec_sync_t *ctx = (cj_note_vec_sync_t *)arg;
    float v[2] = {0.5f, 0.5f};
    for (long id = 1; id <= 32; ++id) {
        assert(cj_note_vec_sync_upsert(ctx, id, v, 2) == CJ_VEC_SYNC_OK);
    }
    return NULL;
}

int main(void) {
    cj_note_vec_sync_t *ctx = cj_note_vec_sync_create(64, 0);
    assert(ctx != NULL);

    float v1[2] = {1.0f, 0.0f};
    float v2[2] = {0.0f, 1.0f};
    assert(cj_note_vec_sync_upsert(ctx, 10, v1, 2) == CJ_VEC_SYNC_DISABLED);
    assert(cj_note_vec_sync_delete(ctx, 10) == CJ_VEC_SYNC_DISABLED);

    cj_note_vec_sync_set_enabled(ctx, 1);
    assert(cj_note_vec_sync_upsert(ctx, 10, v1, 2) == CJ_VEC_SYNC_OK);
    assert(cj_note_vec_sync_upsert(ctx, 10, v2, 2) == CJ_VEC_SYNC_OK);
    assert(cj_note_vec_sync_count(ctx) == 1);
    assert(cj_note_vec_sync_delete(ctx, 10) == CJ_VEC_SYNC_OK);
    assert(cj_note_vec_sync_delete(ctx, 10) == CJ_VEC_SYNC_ERR_NOT_FOUND);
    assert(cj_note_vec_sync_count(ctx) == 0);

    pthread_t t1, t2;
    assert(pthread_create(&t1, NULL, worker_upsert, ctx) == 0);
    assert(pthread_create(&t2, NULL, worker_upsert, ctx) == 0);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    assert(cj_note_vec_sync_count(ctx) == 32);

    cj_note_vec_sync_destroy(ctx);
    printf("TEST_CJ_NOTE_VEC_SYNC_V1_OK\n");
    return 0;
}
