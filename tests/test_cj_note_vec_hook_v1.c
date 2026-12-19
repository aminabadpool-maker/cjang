#include "cj_note_vec_hook_v1.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    const char *tmp = getenv("TMPDIR");
    if (!tmp || !tmp[0]) tmp = "/tmp";
    char snap[512];
    snprintf(snap, sizeof(snap), "%s/cj_vec_hook_test.bin", tmp);
    unlink(snap);

    assert(cj_note_vec_hook_init(snap) == 0);
    assert(cj_note_vec_hook_on_upsert(10, "c11 vector search note") == 0);
    assert(cj_note_vec_hook_on_upsert(11, "pasta tomato recipe") == 0);

    char json[1024];
    int n = cj_note_vec_hook_search_json("vector note", 2, json, sizeof(json));
    assert(n > 0);
    assert(strstr(json, "\"note_id\":10") != NULL);

    assert(cj_note_vec_hook_on_delete(11) == 0);
    cj_note_vec_hook_shutdown();
    unlink(snap);

    printf("TEST_CJ_NOTE_VEC_HOOK_V1_OK\n");
    return 0;
}
