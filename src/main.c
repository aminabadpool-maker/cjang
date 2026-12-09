#include "cjang.h"
#include "cj_portal_router_v36.h"
#include <stdio.h>
#include <string.h>

static char g_user_body[256];
static char g_echo_body[CJANG_MAX_BODY_LEN + 128];
static char g_submit_body[256];
static char g_greet_body[512];
static char g_portal_body[16384];

static int is_note_or_comment_path(const char *path) {
    if (!path) return 0;
    if (strcmp(path, "/note") == 0 || strncmp(path, "/note/", 6) == 0 || strcmp(path, "/notes") == 0) {
        return 1;
    }
    if (strcmp(path, "/comment") == 0 || strncmp(path, "/comment/", 9) == 0 || strcmp(path, "/comments") == 0) {
        return 1;
    }
    return 0;
}

static const char *extract_raw_body_from_raw_http(const char *raw_resp, size_t *out_len) {
    if (!raw_resp) {
        if (out_len) *out_len = 0;
        return "";
    }
    const char *sep = strstr(raw_resp, "\r\n\r\n");
    size_t sep_sz = 4;
    if (!sep) {
        sep = strstr(raw_resp, "\n\n");
        sep_sz = 2;
    }
    if (!sep) {
        if (out_len) *out_len = strlen(raw_resp);
        return raw_resp;
    }
    const char *b = sep + sep_sz;
    if (out_len) *out_len = strlen(b);
    return b;
}

static int parse_status_from_raw_http(const char *raw_resp) {
    int code = 200;
    if (!raw_resp) return code;
    if (strncmp(raw_resp, "HTTP/", 5) == 0) {
        const char *sp = strchr(raw_resp, ' ');
        if (sp && sscanf(sp + 1, "%d", &code) == 1) {
            return code;
        }
    }
    return code;
}

static cjang_response_t portal_v36_view(const cjang_request_t *req) {
    char raw_req[CJANG_MAX_BODY_LEN + 1024];
    char raw_resp[16384];

    const char *method = (req && req->method) ? req->method : "GET";
    const char *path = (req && req->path) ? req->path : "/";
    const char *body = req ? req->body : "";
    size_t body_len = req ? req->body_len : strlen(body);

    int req_len = snprintf(
        raw_req,
        sizeof(raw_req),
        "%s %s HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "Content-Length: %zu\r\n\r\n"
        "%s",
        method,
        path,
        body_len,
        body
    );

    if (req_len <= 0 || (size_t)req_len >= sizeof(raw_req)) {
        cjang_response_t err = {400, "text/plain; charset=utf-8", "Request too large\n"};
        return err;
    }

    memset(raw_resp, 0, sizeof(raw_resp));
    size_t rlen = cj_portal_route_v36("public", raw_req, raw_resp, sizeof(raw_resp));
    if (rlen == 0) {
        cjang_response_t nf = {404, "application/json; charset=utf-8", "{\"error\":\"not_found\"}\n"};
        return nf;
    }

    int status = parse_status_from_raw_http(raw_resp);
    size_t b_len = 0;
    const char *b_ptr = extract_raw_body_from_raw_http(raw_resp, &b_len);
    if (b_len >= sizeof(g_portal_body)) {
        b_len = sizeof(g_portal_body) - 1;
    }
    memcpy(g_portal_body, b_ptr, b_len);
    g_portal_body[b_len] = '\0';

    cjang_response_t res = {status, "application/json; charset=utf-8", g_portal_body};
    return res;
}

static int log_middleware(const cjang_request_t *req) {
    printf("[middleware] %s %s\n", req->method, req->path);
    fflush(stdout);
    return 0;
}

static cjang_response_t index_view(const cjang_request_t *req) {
    (void)req;
    cjang_response_t res = {200, "text/plain; charset=utf-8", "Welcome to cjang (C11)\n"};
    return res;
}

static cjang_response_t health_view(const cjang_request_t *req) {
    (void)req;
    cjang_response_t res = {200, "text/plain; charset=utf-8", "OK\n"};
    return res;
}

static cjang_response_t user_detail_view(const cjang_request_t *req) {
    const char *id = cjang_param_get(req, "id");
    if (!id) {
        cjang_response_t bad = {400, "text/plain; charset=utf-8", "Missing id param\n"};
        return bad;
    }

    const char *page = cjang_query_get(req, "page");
    if (page) {
        snprintf(g_user_body, sizeof(g_user_body), "User ID: %s (page=%s)\n", id, page);
    } else {
        snprintf(g_user_body, sizeof(g_user_body), "User ID: %s\n", id);
    }

    cjang_response_t res = {200, "text/plain; charset=utf-8", g_user_body};
    return res;
}

static cjang_response_t echo_post_view(const cjang_request_t *req) {
    const char *ctype = cjang_header_get(req, "Content-Type");
    snprintf(
        g_echo_body,
        sizeof(g_echo_body),
        "Content-Type: %s\nBytes: %zu\nBody: %s\n",
        ctype ? ctype : "none",
        req->body_len,
        req->body
    );
    cjang_response_t res = {200, "text/plain; charset=utf-8", g_echo_body};
    return res;
}

static cjang_response_t submit_view(const cjang_request_t *req) {
    char name[64];
    char role[64];
    const char *ctype = cjang_header_get(req, "Content-Type");

    int ok_name = 0;
    int ok_role = 0;

    if (ctype && strstr(ctype, "application/json") != NULL) {
        ok_name = cjang_json_get_str(req, "name", name, sizeof(name));
        ok_role = cjang_json_get_str(req, "role", role, sizeof(role));
    } else {
        ok_name = cjang_form_get(req, "name", name, sizeof(name));
        ok_role = cjang_form_get(req, "role", role, sizeof(role));
    }

    snprintf(
        g_submit_body,
        sizeof(g_submit_body),
        "name=%s, role=%s\n",
        ok_name ? name : "missing",
        ok_role ? role : "missing"
    );

    cjang_response_t res = {200, "text/plain; charset=utf-8", g_submit_body};
    return res;
}

static cjang_response_t greet_view(const cjang_request_t *req) {
    const char *name = cjang_param_get(req, "name");
    const char *lang = cjang_query_get(req, "lang");

    cjang_ctx_t ctx;
    cjang_ctx_init(&ctx);
    cjang_ctx_set(&ctx, "name", name ? name : "guest");
    cjang_ctx_set(&ctx, "lang", lang ? lang : "C11");

    static const char tmpl[] = "Hello, {{name}}! Running on {{lang}}.\n";
    cjang_render_template(tmpl, &ctx, g_greet_body, sizeof(g_greet_body));

    cjang_response_t res = {200, "text/plain; charset=utf-8", g_greet_body};
    return res;
}

static cjang_response_t route_fallback_view(const cjang_request_t *req) {
    if (req && is_note_or_comment_path(req->path)) {
        return portal_v36_view(req);
    }
    cjang_response_t nf = {404, "text/plain; charset=utf-8", "Not Found\n"};
    return nf;
}

int main(void) {
    static const cjang_middleware_fn middlewares[] = {
        log_middleware
    };

    static const cjang_route_t routes[] = {
        {"GET", "/", index_view},
        {"GET", "/health/", health_view},
        {"GET", "/users/<id>/", user_detail_view},
        {"GET", "/greet/<name>/", greet_view},
        {"POST", "/echo/", echo_post_view},
        {"POST", "/submit/", submit_view},
        {"GET", "/notes", portal_v36_view},
        {"POST", "/note", portal_v36_view},
        {"POST", "/note/update", portal_v36_view},
        {"POST", "/note/delete", portal_v36_view},
        {"GET", "/comments", portal_v36_view},
        {"POST", "/comment", portal_v36_view},
        {"POST", "/comment/moderate", portal_v36_view},
        {"POST", "/comment/delete", portal_v36_view},
        {"GET", "/<a1>", route_fallback_view},
        {"POST", "/<a1>", route_fallback_view},
        {"GET", "/<a1>/<a2>", route_fallback_view},
        {"POST", "/<a1>/<a2>", route_fallback_view}
    };

    cjang_app_t app = {
        .routes = routes,
        .route_count = sizeof(routes) / sizeof(routes[0]),
        .middlewares = middlewares,
        .middleware_count = sizeof(middlewares) / sizeof(middlewares[0])
    };

    return cjang_serve(&app, "127.0.0.1", 8080);
}
