#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

TMP_DIR="${TMPDIR:-${PREFIX:-/tmp}/tmp}"
mkdir -p "$TMP_DIR" build

HARNESS_SRC="$TMP_DIR/smoke_notes_search_harness.c"
BIN_OFF="build/smoke_notes_search_off"
BIN_ON="build/smoke_notes_search_on"
SNAP_PATH="$TMP_DIR/cj_smoke_vec_v1.bin"
RUN_DIR="$TMP_DIR/cj_smoke_notes_cwd"
rm -rf "$SNAP_PATH" "$RUN_DIR"
mkdir -p "$RUN_DIR"

cat <<'C_CODE' > "$HARNESS_SRC"
#include "cj_note_vec_hook_v1.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern size_t cj_portal_route_v36(const char *root_dir,
                                  const char *req_buf,
                                  char *resp_buf,
                                  size_t resp_cap);

static int has_status(const char *resp, const char *code) {
    return strstr(resp, code) != NULL;
}

int main(void) {
    char resp[4096];

#if !defined(CJANG_OPT_VEC) || !CJANG_OPT_VEC
    const char *req_search =
        "POST /notes/search?query=vector%20note&top_k=3 HTTP/1.1\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 35\r\n\r\n"
        "{\"query\":\"vector note\",\"top_k\":3}";
    size_t n = cj_portal_route_v36(".", req_search, resp, sizeof(resp));
    assert(n > 0);
    resp[n < sizeof(resp) ? n : sizeof(resp) - 1] = '\0';
    if (!has_status(resp, "501") || strstr(resp, "vec_disabled") == NULL) {
        fprintf(stderr, "VEC=OFF unexpected resp:\n%s\n", resp);
        return 1;
    }
    printf("[POST /notes/search (VEC=OFF)] status=501 match=OK\n");
#else
    const char *snap = getenv("CJ_SMOKE_VEC_SNAP");
    assert(cj_note_vec_hook_init(snap) == 0);

    const char *req_create =
        "POST /note?title=vec&body=c11%20cosine%20vector%20search HTTP/1.1\r\n"
        "Host: 127.0.0.1\r\n\r\n";
    size_t n = cj_portal_route_v36(".", req_create, resp, sizeof(resp));
    assert(n > 0);
    resp[n < sizeof(resp) ? n : sizeof(resp) - 1] = '\0';
    if (!has_status(resp, "200")) {
        fprintf(stderr, "VEC=ON POST /note unexpected resp (len=%zu):\n%s\n", n, resp);
        return 1;
    }
    printf("[POST /note (VEC=ON)] status=200 match=OK\n");

    /* Ensure note_id=1 is indexed in the hook for deterministic search check. */
    assert(cj_note_vec_hook_on_upsert(1, "c11 cosine vector search embeddings") == 0);

    const char *body_search = "{\"query\":\"vector search\",\"top_k\":3}";
    char req_search[512];
    int req_len = snprintf(
        req_search,
        sizeof(req_search),
        "POST /notes/search?query=vector%%20search&top_k=3 HTTP/1.1\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n\r\n"
        "%s",
        strlen(body_search),
        body_search
    );
    assert(req_len > 0 && (size_t)req_len < sizeof(req_search));

    n = cj_portal_route_v36(".", req_search, resp, sizeof(resp));
    assert(n > 0);
    resp[n < sizeof(resp) ? n : sizeof(resp) - 1] = '\0';
    if (!has_status(resp, "200") || strstr(resp, "\"hits\"") == NULL || strstr(resp, "\"note_id\":1") == NULL) {
        fprintf(stderr, "VEC=ON POST /notes/search unexpected resp:\n%s\n", resp);
        return 1;
    }
    printf("[POST /notes/search (VEC=ON)] status=200 match=OK\n");

    assert(cj_note_vec_hook_on_delete(1) == 0);
    const char *req_bad_method = "GET /notes/search HTTP/1.1\r\n\r\n";
    n = cj_portal_route_v36(".", req_bad_method, resp, sizeof(resp));
    assert(n > 0);
    resp[n < sizeof(resp) ? n : sizeof(resp) - 1] = '\0';
    if (!has_status(resp, "405")) {
        fprintf(stderr, "VEC=ON GET /notes/search unexpected resp:\n%s\n", resp);
        return 1;
    }
    printf("[GET /notes/search (VEC=ON)] status=405 match=OK\n");

    cj_note_vec_hook_shutdown();
#endif
    return 0;
}
C_CODE

ROUTER_CHAIN_OBJS=""
for f in src/cj_portal_router_v*.c; do
    base="$(basename "$f" .c)"
    if [ "$base" != "cj_portal_router_v36" ]; then
        ROUTER_CHAIN_OBJS="$ROUTER_CHAIN_OBJS build/${base}.o"
    fi
done

HELPER_OBJS="build/cj_note_db_v1.o build/cj_http_req_v1.o build/cj_http_query_v1.o build/cj_http_status_v1.o build/cj_http_json_v1.o"
make -j"$(nproc)" $HELPER_OBJS $ROUTER_CHAIN_OBJS

EXTRA_OBJS=""
for obj in build/*.o; do
    base="$(basename "$obj")"
    case "$base" in
        main.o|cjang_bridge_cli.o|cj_note_http_v1.o|cj_portal_router_v36.o|cj_note_vec_v1.o|cj_note_vec_hook_v1.o)
            ;;
        *)
            EXTRA_OBJS="$EXTRA_OBJS $obj"
            ;;
    esac
done

COMMON_INCS="-Iinclude -DCJANG_BRIDGE_CLI_NO_MAIN"

cc -std=c11 -Wall -Wextra -Werror -O2 $COMMON_INCS \
   "$HARNESS_SRC" src/cj_note_http_v1.c src/cj_portal_router_v36.c \
   src/cj_note_vec_v1.c src/cj_note_vec_hook_v1.c \
   $EXTRA_OBJS -lpthread -lm -o "$BIN_OFF"
(cd "$RUN_DIR" && TMPDIR="$TMP_DIR" "$ROOT_DIR/$BIN_OFF")

cc -std=c11 -Wall -Wextra -Werror -O2 -DCJANG_OPT_VEC=1 $COMMON_INCS \
   "$HARNESS_SRC" src/cj_note_http_v1.c src/cj_portal_router_v36.c \
   src/cj_note_vec_v1.c src/cj_note_vec_hook_v1.c \
   $EXTRA_OBJS -lpthread -lm -o "$BIN_ON"
(cd "$RUN_DIR" && TMPDIR="$TMP_DIR" CJ_SMOKE_VEC_SNAP="$SNAP_PATH" "$ROOT_DIR/$BIN_ON")

rm -rf "$HARNESS_SRC" "$SNAP_PATH" "$RUN_DIR"
echo "SMOKE NOTES SEARCH PASSED"
