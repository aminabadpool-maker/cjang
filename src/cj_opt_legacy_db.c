#ifdef CJANG_OPT_LEGACY_DB

#include "cj_opt_legacy_db.h"
#include <stdlib.h>
#include <string.h>

struct cj_legacy_db {
    char *target;
};

cj_legacy_db_t *cj_legacy_db_open(const char *dsn_or_path) {
    if (!dsn_or_path || dsn_or_path[0] == '\0') return NULL;
    cj_legacy_db_t *db = calloc(1, sizeof(*db));
    if (!db) return NULL;
    size_t n = strlen(dsn_or_path) + 1;
    db->target = malloc(n);
    if (!db->target) {
        free(db);
        return NULL;
    }
    memcpy(db->target, dsn_or_path, n);
    return db;
}

void cj_legacy_db_close(cj_legacy_db_t *db) {
    if (!db) return;
    free(db->target);
    free(db);
}

/* جایگاه اتصال به درایور/دیتابیس قدیمی انتخابی کاربر */
int cj_legacy_db_put(cj_legacy_db_t *db, const char *key, const char *val) {
    (void)db; (void)key; (void)val;
    return 0;
}

int cj_legacy_db_get(cj_legacy_db_t *db, const char *key, char *out, size_t out_cap) {
    (void)db; (void)key;
    if (out && out_cap > 0) out[0] = '\0';
    return -1;
}

#else
typedef int cj_legacy_db_unit_empty;
#endif
