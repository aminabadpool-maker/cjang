#ifndef CJ_HTTP_BODY_V1_H
#define CJ_HTTP_BODY_V1_H

#include "cj_url_decode_v1.h"
#include <stddef.h>
#include <string.h>

static inline const char *cj_http_find_body(const char *req_buf, size_t *out_len) {
    if (out_len) *out_len = 0u;
    if (!req_buf) return NULL;

    const char *sep = strstr(req_buf, "\r\n\r\n");
    size_t sep_len = 4u;
    if (!sep) {
        sep = strstr(req_buf, "\n\n");
        sep_len = 2u;
    }
    if (!sep) return NULL;

    const char *body = sep + sep_len;
    if (out_len) *out_len = strlen(body);
    return body;
}

static inline int cj_http_get_form_field(
    const char *body,
    const char *key,
    char *out_val,
    size_t out_cap
) {
    if (!body || !key || key[0] == '\0' || !out_val || out_cap == 0u) return -1;
    out_val[0] = '\0';

    size_t klen = strlen(key);
    const char *p = body;

    while (*p != '\0') {
        const char *amp = strchr(p, '&');
        size_t pair_len = amp ? (size_t)(amp - p) : strlen(p);

        const char *eq = p;
        while (eq < p + pair_len && *eq != '=') eq++;

        if (eq < p + pair_len && (size_t)(eq - p) == klen && strncmp(p, key, klen) == 0) {
            size_t raw_len = (size_t)((p + pair_len) - (eq + 1));
            char raw[512];
            if (raw_len >= sizeof(raw)) raw_len = sizeof(raw) - 1u;
            if (raw_len > 0u) memcpy(raw, eq + 1, raw_len);
            raw[raw_len] = '\0';
            cj_url_decode(raw, out_val, out_cap);
            return 0;
        }

        if (!amp) break;
        p = amp + 1;
    }

    return -1;
}

#endif
