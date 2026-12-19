#ifndef CJ_NOTE_VEC_HOOK_V1_H
#define CJ_NOTE_VEC_HOOK_V1_H

#include "cj_note_vec_v1.h"
#include <stddef.h>
#include <stdint.h>

int  cj_note_vec_hook_init(const char *snapshot_path);
void cj_note_vec_hook_shutdown(void);

int  cj_note_vec_hook_on_upsert(uint64_t note_id, const char *text);
int  cj_note_vec_hook_on_delete(uint64_t note_id);

/* Builds a JSON body for POST /notes/search responses.
 * Returns number of bytes written (excluding NUL), or -1 on error. */
int  cj_note_vec_hook_search_json(const char *query,
                                   size_t top_k,
                                   char *out_json,
                                   size_t out_cap);

#endif
