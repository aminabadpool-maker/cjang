#ifdef CJANG_OPT_VEC

#include "cj_opt_vec.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t id;
    int active;
    float *data;
} cj_vec_row_t;

struct cj_vec_db {
    size_t dim;
    size_t capacity;
    cj_vec_row_t *rows;
};

typedef struct {
    char magic[4];
    uint32_t dim;
    uint32_t capacity;
    uint32_t active_count;
} cj_vec_file_hdr_t;

cj_vec_db_t *cj_vec_create(size_t dim, size_t capacity) {
    if (dim == 0 || capacity == 0) return NULL;
    cj_vec_db_t *db = calloc(1, sizeof(*db));
    if (!db) return NULL;
    db->dim = dim;
    db->capacity = capacity;
    db->rows = calloc(capacity, sizeof(*db->rows));
    if (!db->rows) {
        free(db);
        return NULL;
    }
    for (size_t i = 0; i < capacity; i++) {
        db->rows[i].data = calloc(dim, sizeof(float));
        if (!db->rows[i].data) {
            for (size_t j = 0; j < i; j++) free(db->rows[j].data);
            free(db->rows);
            free(db);
            return NULL;
        }
    }
    return db;
}

void cj_vec_destroy(cj_vec_db_t *db) {
    if (!db) return;
    if (db->rows) {
        for (size_t i = 0; i < db->capacity; i++) {
            free(db->rows[i].data);
        }
        free(db->rows);
    }
    free(db);
}

int cj_vec_upsert(cj_vec_db_t *db, size_t id, const float *vec) {
    if (!db || !vec) return -1;
    size_t free_idx = db->capacity;
    for (size_t i = 0; i < db->capacity; i++) {
        if (db->rows[i].active && db->rows[i].id == id) {
            memcpy(db->rows[i].data, vec, db->dim * sizeof(float));
            return 0;
        }
        if (!db->rows[i].active && free_idx == db->capacity) {
            free_idx = i;
        }
    }
    if (free_idx == db->capacity) return -1;
    db->rows[free_idx].id = id;
    db->rows[free_idx].active = 1;
    memcpy(db->rows[free_idx].data, vec, db->dim * sizeof(float));
    return 0;
}

static float cosine_sim(const float *a, const float *b, size_t dim) {
    double dot = 0.0, na = 0.0, nb = 0.0;
    for (size_t i = 0; i < dim; i++) {
        dot += (double)a[i] * (double)b[i];
        na  += (double)a[i] * (double)a[i];
        nb  += (double)b[i] * (double)b[i];
    }
    if (na <= 0.0 || nb <= 0.0) return 0.0f;
    return (float)(dot / (sqrt(na) * sqrt(nb)));
}

size_t cj_vec_search_cosine(const cj_vec_db_t *db, const float *query,
                            cj_vec_hit_t *out_hits, size_t top_k) {
    if (!db || !query || !out_hits || top_k == 0) return 0;
    size_t found = 0;
    for (size_t i = 0; i < db->capacity; i++) {
        if (!db->rows[i].active) continue;
        float sc = cosine_sim(db->rows[i].data, query, db->dim);
        size_t pos = found;
        if (found < top_k) {
            found++;
        } else if (sc <= out_hits[top_k - 1].score) {
            continue;
        } else {
            pos = top_k - 1;
        }
        out_hits[pos].id = db->rows[i].id;
        out_hits[pos].score = sc;
        while (pos > 0 && out_hits[pos].score > out_hits[pos - 1].score) {
            cj_vec_hit_t tmp = out_hits[pos - 1];
            out_hits[pos - 1] = out_hits[pos];
            out_hits[pos] = tmp;
            pos--;
        }
    }
    return found;
}

int cj_vec_save(const cj_vec_db_t *db, const char *path) {
    if (!db || !path || path[0] == '\0' || db->dim == 0 || db->capacity == 0) return -1;
    if (db->dim > UINT32_MAX || db->capacity > UINT32_MAX) return -1;

    uint32_t active_count = 0;
    for (size_t i = 0; i < db->capacity; i++) {
        if (db->rows[i].active) {
            if (active_count == UINT32_MAX) return -1;
            active_count++;
        }
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;

    cj_vec_file_hdr_t hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic[0] = 'C';
    hdr.magic[1] = 'J';
    hdr.magic[2] = 'V';
    hdr.magic[3] = '1';
    hdr.dim = (uint32_t)db->dim;
    hdr.capacity = (uint32_t)db->capacity;
    hdr.active_count = active_count;

    if (fwrite(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    for (size_t i = 0; i < db->capacity; i++) {
        if (!db->rows[i].active) continue;
        uint64_t row_id = (uint64_t)db->rows[i].id;
        if (fwrite(&row_id, sizeof(row_id), 1, fp) != 1) {
            fclose(fp);
            return -1;
        }
        if (fwrite(db->rows[i].data, sizeof(float), db->dim, fp) != db->dim) {
            fclose(fp);
            return -1;
        }
    }

    if (fclose(fp) != 0) return -1;
    return 0;
}

int cj_vec_load(cj_vec_db_t *db, const char *path) {
    if (!db || !path || path[0] == '\0' || db->dim == 0 || db->capacity == 0) return -1;
    if (db->dim > UINT32_MAX || db->capacity > UINT32_MAX) return -1;

    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;

    cj_vec_file_hdr_t hdr;
    if (fread(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    if (hdr.magic[0] != 'C' || hdr.magic[1] != 'J' ||
        hdr.magic[2] != 'V' || hdr.magic[3] != '1') {
        fclose(fp);
        return -1;
    }
    if (hdr.dim != (uint32_t)db->dim || hdr.active_count > (uint32_t)db->capacity) {
        fclose(fp);
        return -1;
    }

    float *tmp_vec = calloc(db->dim, sizeof(float));
    if (!tmp_vec) {
        fclose(fp);
        return -1;
    }

    for (uint32_t idx = 0; idx < hdr.active_count; idx++) {
        uint64_t row_id = 0;
        if (fread(&row_id, sizeof(row_id), 1, fp) != 1 ||
            fread(tmp_vec, sizeof(float), db->dim, fp) != db->dim) {
            free(tmp_vec);
            fclose(fp);
            return -1;
        }
        db->rows[idx].id = (size_t)row_id;
        db->rows[idx].active = 1;
        memcpy(db->rows[idx].data, tmp_vec, db->dim * sizeof(float));
    }

    for (size_t idx = (size_t)hdr.active_count; idx < db->capacity; idx++) {
        db->rows[idx].id = 0;
        db->rows[idx].active = 0;
        memset(db->rows[idx].data, 0, db->dim * sizeof(float));
    }

    free(tmp_vec);
    fclose(fp);
    return 0;
}

#else
typedef int cj_vec_unit_empty;
#endif
