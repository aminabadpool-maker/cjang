#include "cj_note_vec_hook_v1.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t g_vec_mu = PTHREAD_MUTEX_INITIALIZER;
static cj_note_vec_index_t g_vec_idx;
static int g_vec_ready = 0;
static char g_snap_path[512];

static void resolve_default_snapshot(char *buf, size_t cap) {
    const char *base = getenv("TMPDIR");
    if (!base || !base[0]) base = getenv("PREFIX");
    if (base && base[0]) {
        if (strstr(base, "/tmp") != NULL) {
            snprintf(buf, cap, "%s/cj_note_vec_v1.bin", base);
        } else {
            snprintf(buf, cap, "%s/tmp/cj_note_vec_v1.bin", base);
        }
    } else {
        snprintf(buf, cap, "/tmp/cj_note_vec_v1.bin");
    }
}

static void json_escape_copy(const char *src, char *dst, size_t cap) {
    size_t j = 0;
    if (!src) src = "";
    for (size_t i = 0; src[i] && j + 2 < cap; ++i) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') {
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\n') {
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c == '\r') {
            dst[j++] = '\\';
            dst[j++] = 'r';
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

int cj_note_vec_hook_init(const char *snapshot_path) {
    pthread_mutex_lock(&g_vec_mu);
    cj_note_vec_init(&g_vec_idx);

    if (snapshot_path && snapshot_path[0]) {
        snprintf(g_snap_path, sizeof(g_snap_path), "%s", snapshot_path);
    } else {
        resolve_default_snapshot(g_snap_path, sizeof(g_snap_path));
    }

    /* Best-effort load if an existing snapshot is present. */
    (void)cj_note_vec_load(&g_vec_idx, g_snap_path);
    g_vec_ready = 1;
    pthread_mutex_unlock(&g_vec_mu);
    return 0;
}

void cj_note_vec_hook_shutdown(void) {
    pthread_mutex_lock(&g_vec_mu);
    if (g_vec_ready && g_snap_path[0]) {
        (void)cj_note_vec_save(&g_vec_idx, g_snap_path);
    }
    g_vec_ready = 0;
    pthread_mutex_unlock(&g_vec_mu);
}

int cj_note_vec_hook_on_upsert(uint64_t note_id, const char *text) {
    if (note_id == 0 || !text) return -1;
    pthread_mutex_lock(&g_vec_mu);
    if (!g_vec_ready) {
        cj_note_vec_init(&g_vec_idx);
        resolve_default_snapshot(g_snap_path, sizeof(g_snap_path));
        g_vec_ready = 1;
    }
    int rc = cj_note_vec_upsert(&g_vec_idx, note_id, text);
    if (rc == 0 && g_snap_path[0]) {
        (void)cj_note_vec_save(&g_vec_idx, g_snap_path);
    }
    pthread_mutex_unlock(&g_vec_mu);
    return rc;
}

int cj_note_vec_hook_on_delete(uint64_t note_id) {
    if (note_id == 0) return -1;
    pthread_mutex_lock(&g_vec_mu);
    if (!g_vec_ready) {
        pthread_mutex_unlock(&g_vec_mu);
        return 1;
    }
    int rc = cj_note_vec_remove(&g_vec_idx, note_id);
    if (rc == 0 && g_snap_path[0]) {
        (void)cj_note_vec_save(&g_vec_idx, g_snap_path);
    }
    pthread_mutex_unlock(&g_vec_mu);
    return rc;
}

int cj_note_vec_hook_search_json(const char *query,
                                   size_t top_k,
                                   char *out_json,
                                   size_t out_cap) {
    if (!query || !out_json || out_cap < 32) return -1;
    if (top_k == 0) top_k = 5;
    if (top_k > 32) top_k = 32;

    cj_note_vec_hit_t hits[32];
    size_t n = 0;

    pthread_mutex_lock(&g_vec_mu);
    if (g_vec_ready) {
        n = cj_note_vec_search(&g_vec_idx, query, hits, top_k);
    }
    pthread_mutex_unlock(&g_vec_mu);

    char esc_q[256];
    json_escape_copy(query, esc_q, sizeof(esc_q));

    size_t pos = 0;
    int w = snprintf(out_json + pos, out_cap - pos,
                     "{\"query\":\"%s\",\"hits\":[", esc_q);
    if (w < 0 || (size_t)w >= out_cap - pos) return -1;
    pos += (size_t)w;

    for (size_t i = 0; i < n; ++i) {
        w = snprintf(out_json + pos, out_cap - pos,
                     "%s{\"note_id\":%llu,\"score\":%.6f}",
                     (i == 0 ? "" : ","),
                     (unsigned long long)hits[i].note_id,
                     (double)hits[i].score);
        if (w < 0 || (size_t)w >= out_cap - pos) return -1;
        pos += (size_t)w;
    }

    w = snprintf(out_json + pos, out_cap - pos, "]}");
    if (w < 0 || (size_t)w >= out_cap - pos) return -1;
    pos += (size_t)w;
    return (int)pos;
}
