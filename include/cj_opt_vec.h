#ifndef CJ_OPT_VEC_H
#define CJ_OPT_VEC_H

#include <stddef.h>

typedef struct cj_vec_db cj_vec_db_t;

typedef struct {
    size_t id;
    float score;
} cj_vec_hit_t;

#ifdef CJANG_OPT_VEC
cj_vec_db_t *cj_vec_create(size_t dim, size_t capacity);
void cj_vec_destroy(cj_vec_db_t *db);
int cj_vec_upsert(cj_vec_db_t *db, size_t id, const float *vec);
size_t cj_vec_search_cosine(const cj_vec_db_t *db, const float *query,
                            cj_vec_hit_t *out_hits, size_t top_k);
int cj_vec_save(const cj_vec_db_t *db, const char *path);
int cj_vec_load(cj_vec_db_t *db, const char *path);
#else
static inline cj_vec_db_t *cj_vec_create(size_t dim, size_t capacity) {
    (void)dim; (void)capacity; return NULL;
}
static inline void cj_vec_destroy(cj_vec_db_t *db) { (void)db; }
static inline int cj_vec_upsert(cj_vec_db_t *db, size_t id, const float *vec) {
    (void)db; (void)id; (void)vec; return -1;
}
static inline size_t cj_vec_search_cosine(const cj_vec_db_t *db, const float *query,
                                          cj_vec_hit_t *out_hits, size_t top_k) {
    (void)db; (void)query; (void)out_hits; (void)top_k; return 0;
}
static inline int cj_vec_save(const cj_vec_db_t *db, const char *path) {
    (void)db; (void)path; return -1;
}
static inline int cj_vec_load(cj_vec_db_t *db, const char *path) {
    (void)db; (void)path; return -1;
}
#endif

#endif
