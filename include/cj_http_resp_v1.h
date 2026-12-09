#ifndef CJ_HTTP_RESP_V1_H
#define CJ_HTTP_RESP_V1_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static inline size_t cj_http_build_text_resp(
    int status_code,
    const char *reason,
    const char *content_type,
    const char *body,
    char *out_buf,
    size_t out_cap
) {
    if (!out_buf || out_cap == 0u) return 0u;
    const char *rsn = reason ? reason : "OK";
    const char *ct = content_type ? content_type : "text/plain; charset=utf-8";
    const char *bd = body ? body : "";
    size_t blen = strlen(bd);

    int n = snprintf(
        out_buf,
        out_cap,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status_code,
        rsn,
        ct,
        blen,
        bd
    );
    if (n < 0) {
        out_buf[0] = '\0';
        return 0u;
    }
    return ((size_t)n < out_cap) ? (size_t)n : (out_cap - 1u);
}

#endif
