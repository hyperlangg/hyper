#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { KIND_I64 = 0, KIND_STR = 2, KIND_BOOL = 3, KIND_NONE = 4, KIND_PY = 11 };

static void rt_fatal(int64_t line, const char *msg) {
    fflush(stdout);
    fprintf(stderr, "RuntimeError: line %lld: %s\n", (long long)line, msg);
    exit(70);
}

static void py_disabled(int64_t line) {
    rt_fatal(
        line,
        "CPython host is not enabled in this build (rebuild with HYPER_HAS_PYTHON=1)"
    );
}

/* Stub build: always reports unavailable. Real host path is gated on HYPER_HAS_PYTHON. */
int64_t hyper_rt_py_available(void) {
    return 0;
}

int64_t hyper_rt_py_load(
    int64_t name,
    int64_t name_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)name;
    (void)name_kind;
    (void)line_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    py_disabled(line);
    return 0;
}

int64_t hyper_rt_py_get(
    int64_t obj,
    int64_t obj_kind,
    int64_t name,
    int64_t name_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)obj;
    (void)obj_kind;
    (void)name;
    (void)name_kind;
    (void)line_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    py_disabled(line);
    return 0;
}

int64_t hyper_rt_py_call(
    int64_t fn,
    int64_t fn_kind,
    int64_t args,
    int64_t args_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)fn;
    (void)fn_kind;
    (void)args;
    (void)args_kind;
    (void)line_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    py_disabled(line);
    return 0;
}

int64_t hyper_rt_py_str(
    int64_t obj,
    int64_t obj_kind,
    int64_t line,
    int64_t line_kind
) {
    (void)obj;
    (void)obj_kind;
    (void)line_kind;
    py_disabled(line);
    return 0;
}
