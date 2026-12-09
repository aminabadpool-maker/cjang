#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

LOG_DIR="${TMPDIR:-/tmp}"
export ASAN_OPTIONS="halt_on_error=1:log_path=${LOG_DIR}/cj_smoke_nc_asan.log"
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1:log_path=${LOG_DIR}/cj_smoke_nc_ubsan.log"
rm -f "${LOG_DIR}"/cj_smoke_nc_*san.log*

TMP_DIR="$(mktemp -d)"
SERVER_PID=""
cleanup() {
    if [ -n "${SERVER_PID}" ] && kill -0 "${SERVER_PID}" 2>/dev/null; then
        kill -TERM "${SERVER_PID}" 2>/dev/null || true
        wait "${SERVER_PID}" 2>/dev/null || true
    fi
    rm -rf "$TMP_DIR"
}
trap cleanup EXIT

cat << 'EOF_C' > "$TMP_DIR/smoke_nc_client.c"
#define _POSIX_C_SOURCE 200112L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int send_all(int fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        ssize_t n = send(fd, buf + off, len - off, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) return -1;
        off += (size_t)n;
    }
    return 0;
}

static int req_check(const char *ip, int port, const char *method, const char *path,
                     const char *body, const char *expect) {
    char req[4096];
    int rlen;
    if (strcmp(method, "GET") == 0) {
        rlen = snprintf(req, sizeof(req),
            "GET %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n\r\n",
            path, ip, port);
    } else {
        size_t blen = body ? strlen(body) : 0;
        rlen = snprintf(req, sizeof(req),
            "%s %s HTTP/1.1\r\nHost: %s:%d\r\n"
            "Content-Type: application/x-www-form-urlencoded\r\n"
            "Content-Length: %zu\r\nConnection: close\r\n\r\n%s",
            method, path, ip, port, blen, body ? body : "");
    }
    if (rlen <= 0 || (size_t)rlen >= sizeof(req)) return 1;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) return 1;

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return 1;
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        close(fd);
        return 1;
    }
    if (send_all(fd, req, (size_t)rlen) != 0) {
        close(fd);
        return 1;
    }

    char resp[8192];
    size_t got = 0;
    while (got < sizeof(resp) - 1) {
        ssize_t n = recv(fd, resp + got, sizeof(resp) - 1 - got, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        got += (size_t)n;
    }
    close(fd);
    resp[got] = '\0';

    int code = 0;
    if (strncmp(resp, "HTTP/", 5) == 0) {
        const char *sp = strchr(resp, ' ');
        if (sp) code = atoi(sp + 1);
    }
    int ok_code = (code >= 200 && code < 300);
    int ok_sub = (!expect || expect[0] == '\0' || strstr(resp, expect) != NULL);
    printf("[%-4s %-18s] status=%d match=%s\n",
           method, path, code, (ok_code && ok_sub) ? "OK" : "FAIL");
    return (ok_code && ok_sub) ? 0 : 1;
}

int main(void) {
    const char *ip = "127.0.0.1";
    int port = 8080;

    if (req_check(ip, port, "GET", "/health/", "", "200") != 0) return 1;

    /* ایجاد و بررسی نوت */
    if (req_check(ip, port, "POST", "/note", "title=smoke&body=alive", "\"ok\":true") != 0) return 1;
    if (req_check(ip, port, "GET", "/notes", "", "\"count\":1") != 0) return 1;

    /* ایجاد و بررسی کامنت */
    if (req_check(ip, port, "POST", "/comment", "note_id=1&author=amin&text=smoke-ok", "\"smoke-ok\"") != 0) return 1;
    if (req_check(ip, port, "GET", "/comments", "", "\"count\":1") != 0) return 1;

    /* حذف کامنت و بررسی شمارنده */
    if (req_check(ip, port, "POST", "/comment/delete", "id=1", "\"deleted_id\":1") != 0) return 1;
    if (req_check(ip, port, "GET", "/comments", "", "\"count\":0") != 0) return 1;

    /* حذف نوت و بررسی شمارنده */
    if (req_check(ip, port, "POST", "/note/delete", "id=1", "\"deleted_id\":1") != 0) return 1;
    if (req_check(ip, port, "GET", "/notes", "", "\"count\":0") != 0) return 1;

    return 0;
}
EOF_C

SAN_FLAGS="-std=c11 -Wall -Wextra -Werror -g -O1 -Iinclude -fsanitize=address,undefined -fno-omit-frame-pointer"
CLI_FLAGS="-std=c11 -O3 -Wall -Wextra -Werror"

cc $CLI_FLAGS "$TMP_DIR/smoke_nc_client.c" -o "$TMP_DIR/smoke_nc_client"

OBJS=()
for src in src/*.c; do
    base="$(basename "$src" .c)"
    obj="$TMP_DIR/${base}.o"
    if [ "$base" = "cjang_bridge_cli" ]; then
        cc $SAN_FLAGS -DCJANG_BRIDGE_CLI_NO_MAIN -c "$src" -o "$obj"
    else
        cc $SAN_FLAGS -c "$src" -o "$obj"
    fi
    OBJS+=("$obj")
done

BIN_SRV="$TMP_DIR/cjangd_smoke_nc"
cc $SAN_FLAGS "${OBJS[@]}" -lpthread -o "$BIN_SRV"

"$BIN_SRV" >"$TMP_DIR/srv.log" 2>&1 &
SERVER_PID=$!

ready=0
for _ in $(seq 1 30); do
    if "$TMP_DIR/smoke_nc_client" >/dev/null 2>&1; then
        ready=1
        break
    fi
    sleep 0.1
done

if [ "$ready" -ne 1 ]; then
    echo "SMOKE FAILED: server did not pass initial run"
    cat "$TMP_DIR/srv.log" || true
    exit 1
fi

kill -TERM "$SERVER_PID" 2>/dev/null || true
wait "$SERVER_PID" 2>/dev/null || true
"$BIN_SRV" >"$TMP_DIR/srv_clean.log" 2>&1 &
SERVER_PID=$!
sleep 0.2

"$TMP_DIR/smoke_nc_client"

kill -TERM "$SERVER_PID" 2>/dev/null || true
wait "$SERVER_PID" 2>/dev/null || true
SERVER_PID=""

if ls "${LOG_DIR}"/cj_smoke_nc_*san.log* >/dev/null 2>&1; then
    cat "${LOG_DIR}"/cj_smoke_nc_*san.log*
    exit 1
fi

echo "SMOKE NOTE & COMMENT PASSED"
