#include "cj_note_vec_v1.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    cj_note_vec_index_t idx;
    cj_note_vec_init(&idx);

    assert(cj_note_vec_upsert(&idx, 1, "vector search cosine similarity") == 0);
    assert(cj_note_vec_upsert(&idx, 2, "cooking pasta recipe tomato sauce") == 0);
    assert(cj_note_vec_upsert(&idx, 3, "semantic note indexing embeddings") == 0);

    cj_note_vec_hit_t hits[2];
    size_t n = cj_note_vec_search(&idx, "vector embeddings search", hits, 2);
    assert(n == 2);
    assert(hits[0].note_id == 1 || hits[0].note_id == 3);

    const char *tmp_env = getenv("TMPDIR");
    if (!tmp_env || !tmp_env[0]) tmp_env = "/tmp";
    char snap[512];
    int wn = snprintf(snap, sizeof(snap), "%s/cj_note_vec_v1_test.bin", tmp_env);
    assert(wn > 0 && (size_t)wn < sizeof(snap));

    assert(cj_note_vec_save(&idx, snap) == 0);

    cj_note_vec_index_t loaded;
    assert(cj_note_vec_load(&loaded, snap) == 0);
    unlink(snap);

    assert(cj_note_vec_remove(&loaded, 2) == 0);
    size_t n2 = cj_note_vec_search(&loaded, "pasta", hits, 2);
    assert(n2 >= 1);

    printf("TEST_CJ_NOTE_VEC_V1_OK\n");
    return 0;
}
