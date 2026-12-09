#ifndef CJ_PORTAL_ROUTER_V6_H
#define CJ_PORTAL_ROUTER_V6_H

#include <stddef.h>

#if defined(__has_include)
#  if __has_include("cj_portal_router_v5.h")
#    include "cj_portal_router_v5.h"
static inline size_t cj_portal_route_v6(
    const char *root_dir,
    const char *req_buf,
    char *resp_buf,
    size_t resp_cap
) {
    return cj_portal_route_v5(root_dir, req_buf, resp_buf, resp_cap);
}
#  else
static inline size_t cj_portal_route_v6(
    const char *root_dir,
    const char *req_buf,
    char *resp_buf,
    size_t resp_cap
) {
    (void)root_dir;
    (void)req_buf;
    if (resp_buf && resp_cap > 0u) resp_buf[0] = '\0';
    return 0u;
}
#  endif
#else
static inline size_t cj_portal_route_v6(
    const char *root_dir,
    const char *req_buf,
    char *resp_buf,
    size_t resp_cap
) {
    (void)root_dir;
    (void)req_buf;
    if (resp_buf && resp_cap > 0u) resp_buf[0] = '\0';
    return 0u;
}
#endif

#endif
