#ifndef CJ_OPT_LEGACY_DB_H
#define CJ_OPT_LEGACY_DB_H

#include <stddef.h>

typedef struct cj_legacy_db cj_legacy_db_t;

#ifdef CJANG_OPT_LEGACY_DB
cj_legacy_db_t *cj_legacy_db_open(const char *dsn_or_path);
void cj_legacy_db_close(cj_legacy_db_t *db);
int cj_legacy_db_put(cj_legacy_db_t *db, const char *key, const char *val);
int cj_legacy_db_get(cj_legacy_db_t *db, const char *key, char *out, size_t out_cap);
#else
static inline cj_legacy_db_t *cj_legacy_db_open(const char *dsn_or_path) {
    (void)dsn_or_path; return NULL;
}
static inline void cj_legacy_db_close(cj_legacy_db_t *db) { (void)db; }
static inline int cj_legacy_db_put(cj_legacy_db_t *db, const char *key, const char *val) {
    (void)db; (void)key; (void)val; return -1;
}
static inline int cj_legacy_db_get(cj_legacy_db_t *db, const char *key, char *out, size_t out_cap) {
    (void)db; (void)key; (void)out; (void)out_cap; return -1;
}
#endif

#endif
