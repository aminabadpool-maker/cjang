#ifndef CJ_HTTP_CRUD_HELPERS_H
#define CJ_HTTP_CRUD_HELPERS_H

#include "cj_http_resp_v1.h"
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline bool cj_parse_u32_strict(const char *s, unsigned int *out_val) {
    if (s == NULL || *s == '\0' || out_val == NULL) {
        return false;
    }

    errno = 0;
    char *end = NULL;
    unsigned long raw = strtoul(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0') {
        return false;
    }
    if (raw > (unsigned long)UINT_MAX) {
        return false;
    }

    *out_val = (unsigned int)raw;
    return true;
}

static inline void cj_copy_str_safe(char *dst, size_t dst_cap, const char *src) {
    if (dst == NULL || dst_cap == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }

    size_t n = strlen(src);
    if (n >= dst_cap) {
        n = dst_cap - 1;
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static inline bool cj_build_ok_item_json(
    char *json_out,
    size_t json_cap,
    const char *entity_key,
    const char *item_json
) {
    if (json_out == NULL || json_cap == 0 || entity_key == NULL || item_json == NULL) {
        return false;
    }

    int n = snprintf(json_out, json_cap, "{\"ok\":true,\"%s\":%s}", entity_key, item_json);
    return (n > 0 && (size_t)n < json_cap);
}

static inline bool cj_build_list_json(
    char *json_out,
    size_t json_cap,
    size_t count,
    const char *array_key,
    const char *array_json
) {
    if (json_out == NULL || json_cap == 0 || array_key == NULL || array_json == NULL) {
        return false;
    }

    int n = snprintf(
        json_out,
        json_cap,
        "{\"count\":%zu,\"%s\":%s}",
        count,
        array_key,
        array_json
    );
    return (n > 0 && (size_t)n < json_cap);
}

static inline bool cj_build_deleted_json(
    char *json_out,
    size_t json_cap,
    unsigned int id,
    size_t remaining_count
) {
    if (json_out == NULL || json_cap == 0) {
        return false;
    }

    int n = snprintf(
        json_out,
        json_cap,
        "{\"ok\":true,\"deleted_id\":%u,\"count\":%zu}",
        id,
        remaining_count
    );
    return (n > 0 && (size_t)n < json_cap);
}

static inline size_t cj_send_json_200(
    const char *json_body,
    char *resp_buf,
    size_t resp_cap
) {
    return cj_http_build_text_resp(
        200,
        "OK",
        "application/json; charset=utf-8",
        json_body,
        resp_buf,
        resp_cap
    );
}

#endif /* CJ_HTTP_CRUD_HELPERS_H */
