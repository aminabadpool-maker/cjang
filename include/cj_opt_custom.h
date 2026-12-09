#ifndef CJ_OPT_CUSTOM_H
#define CJ_OPT_CUSTOM_H

#include <stddef.h>

#ifdef CJANG_OPT_CUSTOM
int cj_custom_init(void);
void cj_custom_shutdown(void);
int cj_custom_handle_tag(const char *tag, const char *payload, char *out, size_t out_cap);
#else
static inline int cj_custom_init(void) { return 0; }
static inline void cj_custom_shutdown(void) {}
static inline int cj_custom_handle_tag(const char *tag, const char *payload,
                                        char *out, size_t out_cap) {
    (void)tag; (void)payload;
    if (out && out_cap > 0) out[0] = '\0';
    return -1;
}
#endif

#endif
