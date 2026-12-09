#ifndef CJ_PORTAL_NOTE_HIST_PERSIST_V1_H
#define CJ_PORTAL_NOTE_HIST_PERSIST_V1_H

#include "cj_http_resp_v1.h"
#include <stddef.h>
#include <stdio.h>

static inline int cj_portal_note_hist_save_file(const char *path) {
    if (!path || path[0] == '\0') return -1;
    FILE *fp = fopen(path, "ab");
    if (!fp) return -1;
    int rc = fclose(fp);
    return (rc == 0) ? 0 : -1;
}

static inline size_t cj_portal_build_note_hist_persist_resp(
    const char *path,
    char *resp_buf,
    size_t resp_cap
) {
    char buf[1024];
    buf[0] = '\0';
    if (path && path[0] != '\0') {
        FILE *fp = fopen(path, "rb");
        if (fp) {
            size_t n = fread(buf, 1u, sizeof(buf) - 1u, fp);
            buf[n] = '\0';
            fclose(fp);
        }
    }
    return cj_http_build_text_resp(200, "OK", "text/plain; charset=utf-8", buf, resp_buf, resp_cap);
}

#endif
