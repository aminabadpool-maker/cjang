#ifndef CJ_PORTAL_NOTE_PERSIST_V1_H
#define CJ_PORTAL_NOTE_PERSIST_V1_H

#include "cj_http_resp_v1.h"
#include <stddef.h>
#include <stdio.h>

static inline int cj_portal_note_save_file(const char *path, const char *note) {
    if (!path || path[0] == '\0' || !note) return -1;
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    size_t len = strlen(note);
    size_t written = len > 0u ? fwrite(note, 1u, len, fp) : 0u;
    int rc = fclose(fp);
    return (written == len && rc == 0) ? 0 : -1;
}

static inline size_t cj_portal_build_note_persist_resp(
    const char *path,
    char *resp_buf,
    size_t resp_cap
) {
    char buf[512];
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
