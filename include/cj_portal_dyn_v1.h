#ifndef CJ_PORTAL_DYN_V1_H
#define CJ_PORTAL_DYN_V1_H

#include <stddef.h>

size_t cj_portal_handle_dynamic(
    const char *req_buf,
    char *resp_buf,
    size_t resp_cap
);

#endif
