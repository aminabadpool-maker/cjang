#ifndef CJ_URL_DECODE_V1_H
#define CJ_URL_DECODE_V1_H

#include <stddef.h>

static inline int cj_url_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static inline size_t cj_url_decode(const char *src, char *dst, size_t dst_cap) {
    if (!dst || dst_cap == 0u) return 0u;
    dst[0] = '\0';
    if (!src) return 0u;

    size_t w = 0u;
    for (size_t r = 0u; src[r] != '\0' && w + 1u < dst_cap; r++) {
        char c = src[r];
        if (c == '+') {
            dst[w++] = ' ';
        } else if (c == '%' && src[r + 1u] != '\0' && src[r + 2u] != '\0') {
            int hi = cj_url_hex_val(src[r + 1u]);
            int lo = cj_url_hex_val(src[r + 2u]);
            if (hi >= 0 && lo >= 0) {
                dst[w++] = (char)((hi << 4) | lo);
                r += 2u;
            } else {
                dst[w++] = c;
            }
        } else {
            dst[w++] = c;
        }
    }
    dst[w] = '\0';
    return w;
}

#endif
