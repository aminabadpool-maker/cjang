#ifdef CJANG_OPT_CUSTOM

#include "cj_opt_custom.h"
#include <stdio.h>

/* ماژول خالی آماده برای اینکه هر چی خودت یا کاربر دوست داشت اضافه کنی */

int cj_custom_init(void) {
    return 0;
}

void cj_custom_shutdown(void) {
}

int cj_custom_handle_tag(const char *tag, const char *payload, char *out, size_t out_cap) {
    (void)tag;
    (void)payload;
    if (out && out_cap > 0) {
        snprintf(out, out_cap, "");
    }
    return 0;
}

#else
typedef int cj_custom_unit_empty;
#endif
