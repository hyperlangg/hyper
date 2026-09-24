#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef HYPER_HAS_PYTHON
#include <Python.h>
#endif

enum {
    KIND_I64 = 0,
    KIND_F64 = 1,
    KIND_STR = 2,
    KIND_BOOL = 3,
    KIND_NONE = 4,
    KIND_LIST = 5,
    KIND_DICT = 6,
    KIND_PY = 11
};

extern char *hyper_rt_str_dup(const char *s);
extern int64_t hyper_rt_list_len(int64_t list_h);
extern int64_t hyper_rt_list_get(int64_t list_h, int64_t index, int64_t *out_kind);
extern int64_t hyper_rt_dict_len(int64_t dict_h);
extern int64_t hyper_rt_dict_key_at(int64_t dict_h, int64_t index);
extern int64_t hyper_rt_dict_val_at(int64_t dict_h, int64_t index, int64_t *out_kind);

static void rt_fatal(int64_t line, const char *msg) {
    fflush(stdout);
    fprintf(stderr, "RuntimeError: line %lld: %s\n", (long long)line, msg);
    exit(70);
}

void hyper_rt_py_incref(int64_t payload) {
#ifdef HYPER_HAS_PYTHON
    if (payload) {
        Py_INCREF((PyObject *)(intptr_t)payload);
    }
#else
    (void)payload;
#endif
}

void hyper_rt_py_decref(int64_t payload) {
#ifdef HYPER_HAS_PYTHON
    if (payload) {
        Py_DECREF((PyObject *)(intptr_t)payload);
    }
#else
    (void)payload;
#endif
}

#ifndef HYPER_HAS_PYTHON

static void py_disabled(int64_t line) {
    rt_fatal(
        line,
        "CPython host is not enabled in this build (rebuild with HYPER_HAS_PYTHON=1)"
    );
}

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
    int64_t kwargs,
    int64_t kwargs_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)fn;
    (void)fn_kind;
    (void)args;
    (void)args_kind;
    (void)kwargs;
    (void)kwargs_kind;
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

int64_t hyper_rt_py_eval(
    int64_t code,
    int64_t code_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)code;
    (void)code_kind;
    (void)line_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    py_disabled(line);
    return 0;
}

int64_t hyper_rt_py_call_attr(
    int64_t obj,
    int64_t obj_kind,
    int64_t name,
    int64_t name_kind,
    int64_t args,
    int64_t args_kind,
    int64_t kwargs,
    int64_t kwargs_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)obj;
    (void)obj_kind;
    (void)name;
    (void)name_kind;
    (void)args;
    (void)args_kind;
    (void)kwargs;
    (void)kwargs_kind;
    (void)line_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    py_disabled(line);
    return 0;
}

int64_t hyper_rt_py_getitem(
    int64_t obj,
    int64_t obj_kind,
    int64_t idx,
    int64_t idx_kind,
    int64_t *out_kind
) {
    (void)obj;
    (void)obj_kind;
    (void)idx;
    (void)idx_kind;
    if (out_kind) {
        *out_kind = KIND_NONE;
    }
    return 0;
}

void hyper_rt_py_write(int64_t payload) {
    (void)payload;
    fputs("<py>", stdout);
}

int64_t hyper_rt_py_len(int64_t payload) {
    (void)payload;
    return -1;
}

#else /* HYPER_HAS_PYTHON */

static void py_ensure(int64_t line) {
    if (!Py_IsInitialized()) {
        Py_Initialize();
        if (!Py_IsInitialized()) {
            rt_fatal(line, "failed to initialize CPython host");
        }
    }
}

static void py_fail(int64_t line, const char *fallback) {
    if (PyErr_Occurred()) {
        PyObject *type = NULL;
        PyObject *value = NULL;
        PyObject *tb = NULL;
        PyErr_Fetch(&type, &value, &tb);
        PyErr_NormalizeException(&type, &value, &tb);
        const char *msg = fallback;
        char buf[512];
        if (value) {
            PyObject *s = PyObject_Str(value);
            if (s) {
                const char *utf = PyUnicode_AsUTF8(s);
                if (utf) {
                    snprintf(buf, sizeof(buf), "%s", utf);
                    msg = buf;
                }
                Py_DECREF(s);
            }
        }
        Py_XDECREF(type);
        Py_XDECREF(value);
        Py_XDECREF(tb);
        rt_fatal(line, msg);
    }
    rt_fatal(line, fallback);
}

static const char *require_cstr(int64_t payload, int64_t kind, int64_t line, const char *what) {
    if (kind != KIND_STR || !payload) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%s expects a string", what);
        rt_fatal(line, buf);
    }
    return (const char *)(intptr_t)payload;
}

static PyObject *require_py(int64_t payload, int64_t kind, int64_t line, const char *what) {
    if (kind != KIND_PY || !payload) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%s expects a host value", what);
        rt_fatal(line, buf);
    }
    return (PyObject *)(intptr_t)payload;
}

static int64_t bits_from_double(double d) {
    int64_t bits = 0;
    memcpy(&bits, &d, sizeof(bits));
    return bits;
}

static double bits_to_double(int64_t bits) {
    double d = 0.0;
    memcpy(&d, &bits, sizeof(d));
    return d;
}

/* Steal a reference: convert scalars to Hyper kinds, else wrap as KIND_PY. */
static int64_t py_steal_to_hyper(PyObject *obj, int64_t *out_kind, int64_t line) {
    if (!obj) {
        py_fail(line, "CPython host returned null");
    }
    if (obj == Py_None) {
        Py_DECREF(obj);
        if (out_kind) {
            *out_kind = KIND_NONE;
        }
        return 0;
    }
    if (PyBool_Check(obj)) {
        int64_t v = (obj == Py_True) ? 1 : 0;
        Py_DECREF(obj);
        if (out_kind) {
            *out_kind = KIND_BOOL;
        }
        return v;
    }
    if (PyLong_Check(obj)) {
        int overflow = 0;
        long long v = PyLong_AsLongLongAndOverflow(obj, &overflow);
        if (overflow || PyErr_Occurred()) {
            Py_DECREF(obj);
            py_fail(line, "host integer out of i64 range");
        }
        Py_DECREF(obj);
        if (out_kind) {
            *out_kind = KIND_I64;
        }
        return (int64_t)v;
    }
    if (PyFloat_Check(obj)) {
        double d = PyFloat_AsDouble(obj);
        if (PyErr_Occurred()) {
            Py_DECREF(obj);
            py_fail(line, "host float conversion failed");
        }
        Py_DECREF(obj);
        if (out_kind) {
            *out_kind = KIND_F64;
        }
        return bits_from_double(d);
    }
    if (PyUnicode_Check(obj)) {
        const char *utf = PyUnicode_AsUTF8(obj);
        if (!utf) {
            Py_DECREF(obj);
            py_fail(line, "host string conversion failed");
        }
        char *owned = hyper_rt_str_dup(utf);
        Py_DECREF(obj);
        if (out_kind) {
            *out_kind = KIND_STR;
        }
        return (int64_t)(intptr_t)owned;
    }
    if (out_kind) {
        *out_kind = KIND_PY;
    }
    return (int64_t)(intptr_t)obj;
}

static PyObject *hyper_to_py(int64_t payload, int64_t kind, int64_t line) {
    switch (kind) {
    case KIND_NONE:
        Py_RETURN_NONE;
    case KIND_BOOL:
        if (payload) {
            Py_RETURN_TRUE;
        }
        Py_RETURN_FALSE;
    case KIND_I64:
        return PyLong_FromLongLong((long long)payload);
    case KIND_F64:
        return PyFloat_FromDouble(bits_to_double(payload));
    case KIND_STR: {
        const char *s = payload ? (const char *)(intptr_t)payload : "";
        return PyUnicode_FromString(s);
    }
    case KIND_PY:
        if (!payload) {
            rt_fatal(line, "null host value");
        }
        {
            PyObject *o = (PyObject *)(intptr_t)payload;
            Py_INCREF(o);
            return o;
        }
    case KIND_LIST: {
        int64_t n = payload ? hyper_rt_list_len(payload) : 0;
        if (n < 0) {
            n = 0;
        }
        PyObject *list = PyList_New((Py_ssize_t)n);
        if (!list) {
            return NULL;
        }
        for (int64_t i = 0; i < n; i++) {
            int64_t ak = KIND_NONE;
            int64_t ap = hyper_rt_list_get(payload, i, &ak);
            PyObject *item = hyper_to_py(ap, ak, line);
            if (!item) {
                Py_DECREF(list);
                return NULL;
            }
            PyList_SET_ITEM(list, (Py_ssize_t)i, item);
        }
        return list;
    }
    case KIND_DICT: {
        int64_t n = payload ? hyper_rt_dict_len(payload) : 0;
        if (n < 0) {
            n = 0;
        }
        PyObject *dict = PyDict_New();
        if (!dict) {
            return NULL;
        }
        for (int64_t i = 0; i < n; i++) {
            int64_t key_p = hyper_rt_dict_key_at(payload, i);
            const char *key = key_p ? (const char *)(intptr_t)key_p : "";
            int64_t vk = KIND_NONE;
            int64_t vp = hyper_rt_dict_val_at(payload, i, &vk);
            PyObject *item = hyper_to_py(vp, vk, line);
            if (!item) {
                Py_DECREF(dict);
                return NULL;
            }
            if (PyDict_SetItemString(dict, key, item) != 0) {
                Py_DECREF(item);
                Py_DECREF(dict);
                return NULL;
            }
            Py_DECREF(item);
        }
        return dict;
    }
    default:
        rt_fatal(line, "host call argument kind is not supported yet");
        return NULL;
    }
}

int64_t hyper_rt_py_available(void) {
    return 1;
}

int64_t hyper_rt_py_load(
    int64_t name,
    int64_t name_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)line_kind;
    py_ensure(line);
    const char *mod = require_cstr(name, name_kind, line, "Python.import_module");
    PyObject *obj = PyImport_ImportModule(mod);
    if (!obj) {
        py_fail(line, "Python.import_module failed");
    }
    if (out_kind) {
        *out_kind = KIND_PY;
    }
    return (int64_t)(intptr_t)obj;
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
    (void)line_kind;
    py_ensure(line);
    PyObject *o = require_py(obj, obj_kind, line, "py.get");
    const char *attr = require_cstr(name, name_kind, line, "py.get");
    PyObject *got = PyObject_GetAttrString(o, attr);
    if (!got) {
        py_fail(line, "py.get failed");
    }
    return py_steal_to_hyper(got, out_kind, line);
}

int64_t hyper_rt_py_call(
    int64_t fn,
    int64_t fn_kind,
    int64_t args,
    int64_t args_kind,
    int64_t kwargs,
    int64_t kwargs_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)line_kind;
    py_ensure(line);
    PyObject *callable = require_py(fn, fn_kind, line, "py.call");
    if (args_kind != KIND_LIST) {
        rt_fatal(line, "py.call expects a list of arguments");
    }
    int64_t n = hyper_rt_list_len(args);
    if (n < 0) {
        n = 0;
    }
    PyObject *tuple = PyTuple_New((Py_ssize_t)n);
    if (!tuple) {
        py_fail(line, "py.call failed to allocate args");
    }
    for (int64_t i = 0; i < n; i++) {
        int64_t ak = KIND_NONE;
        int64_t ap = hyper_rt_list_get(args, i, &ak);
        PyObject *arg = hyper_to_py(ap, ak, line);
        if (!arg) {
            Py_DECREF(tuple);
            py_fail(line, "py.call argument conversion failed");
        }
        PyTuple_SET_ITEM(tuple, (Py_ssize_t)i, arg);
    }
    PyObject *kw = NULL;
    if (kwargs_kind == KIND_DICT && kwargs) {
        kw = hyper_to_py(kwargs, kwargs_kind, line);
        if (!kw) {
            Py_DECREF(tuple);
            py_fail(line, "host keyword conversion failed");
        }
    }
    PyObject *result = PyObject_Call(callable, tuple, kw);
    Py_XDECREF(kw);
    Py_DECREF(tuple);
    if (!result) {
        py_fail(line, "py.call failed");
    }
    return py_steal_to_hyper(result, out_kind, line);
}

int64_t hyper_rt_py_str(
    int64_t obj,
    int64_t obj_kind,
    int64_t line,
    int64_t line_kind
) {
    (void)line_kind;
    py_ensure(line);
    PyObject *o = NULL;
    int owned = 0;
    if (obj_kind == KIND_PY) {
        o = require_py(obj, obj_kind, line, "py.str");
    } else {
        o = hyper_to_py(obj, obj_kind, line);
        owned = 1;
        if (!o) {
            py_fail(line, "py.str conversion failed");
        }
    }
    PyObject *s = PyObject_Str(o);
    if (owned) {
        Py_DECREF(o);
    }
    if (!s) {
        py_fail(line, "py.str failed");
    }
    const char *utf = PyUnicode_AsUTF8(s);
    if (!utf) {
        Py_DECREF(s);
        py_fail(line, "py.str encoding failed");
    }
    char *owned_s = hyper_rt_str_dup(utf);
    Py_DECREF(s);
    return (int64_t)(intptr_t)owned_s;
}

int64_t hyper_rt_py_eval(
    int64_t code,
    int64_t code_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)line_kind;
    py_ensure(line);
    const char *src = require_cstr(code, code_kind, line, "Python.evaluate");
    PyObject *main = PyImport_AddModule("__main__");
    if (!main) {
        py_fail(line, "Python.evaluate failed");
    }
    PyObject *globals = PyModule_GetDict(main);
    PyObject *result = PyRun_String(src, Py_eval_input, globals, globals);
    if (!result) {
        py_fail(line, "Python.evaluate failed");
    }
    return py_steal_to_hyper(result, out_kind, line);
}

int64_t hyper_rt_py_call_attr(
    int64_t obj,
    int64_t obj_kind,
    int64_t name,
    int64_t name_kind,
    int64_t args,
    int64_t args_kind,
    int64_t kwargs,
    int64_t kwargs_kind,
    int64_t line,
    int64_t line_kind,
    int64_t *out_kind
) {
    (void)line_kind;
    py_ensure(line);
    PyObject *owner = require_py(obj, obj_kind, line, "host attribute call");
    const char *attr = require_cstr(name, name_kind, line, "host attribute call");
    PyObject *callable = PyObject_GetAttrString(owner, attr);
    if (!callable) {
        py_fail(line, "host attribute lookup failed");
    }
    if (args_kind != KIND_LIST) {
        Py_DECREF(callable);
        rt_fatal(line, "host call expects a list of arguments");
    }
    int64_t n = hyper_rt_list_len(args);
    if (n < 0) {
        n = 0;
    }
    PyObject *tuple = PyTuple_New((Py_ssize_t)n);
    if (!tuple) {
        Py_DECREF(callable);
        py_fail(line, "host call failed to allocate args");
    }
    for (int64_t i = 0; i < n; i++) {
        int64_t ak = KIND_NONE;
        int64_t ap = hyper_rt_list_get(args, i, &ak);
        PyObject *arg = hyper_to_py(ap, ak, line);
        if (!arg) {
            Py_DECREF(tuple);
            Py_DECREF(callable);
            py_fail(line, "host call argument conversion failed");
        }
        PyTuple_SET_ITEM(tuple, (Py_ssize_t)i, arg);
    }
    PyObject *kw = NULL;
    if (kwargs_kind == KIND_DICT && kwargs) {
        kw = hyper_to_py(kwargs, kwargs_kind, line);
        if (!kw) {
            Py_DECREF(tuple);
            Py_DECREF(callable);
            py_fail(line, "host keyword conversion failed");
        }
    }
    PyObject *result = PyObject_Call(callable, tuple, kw);
    Py_XDECREF(kw);
    Py_DECREF(tuple);
    Py_DECREF(callable);
    if (!result) {
        py_fail(line, "host call failed");
    }
    return py_steal_to_hyper(result, out_kind, line);
}

int64_t hyper_rt_py_getitem(
    int64_t obj,
    int64_t obj_kind,
    int64_t idx,
    int64_t idx_kind,
    int64_t *out_kind
) {
    py_ensure(0);
    PyObject *o = require_py(obj, obj_kind, 0, "index");
    PyObject *key = hyper_to_py(idx, idx_kind, 0);
    if (!key) {
        py_fail(0, "index key conversion failed");
    }
    PyObject *got = PyObject_GetItem(o, key);
    Py_DECREF(key);
    if (!got) {
        py_fail(0, "host index failed");
    }
    return py_steal_to_hyper(got, out_kind, 0);
}

void hyper_rt_py_write(int64_t payload) {
    if (!payload) {
        fputs("<py>", stdout);
        return;
    }
    PyObject *s = PyObject_Str((PyObject *)(intptr_t)payload);
    if (!s) {
        PyErr_Clear();
        fputs("<py>", stdout);
        return;
    }
    const char *utf = PyUnicode_AsUTF8(s);
    fputs(utf ? utf : "<py>", stdout);
    Py_DECREF(s);
}

int64_t hyper_rt_py_len(int64_t payload) {
    if (!payload) {
        return -1;
    }
    Py_ssize_t n = PyObject_Length((PyObject *)(intptr_t)payload);
    if (n < 0) {
        PyErr_Clear();
        return -1;
    }
    return (int64_t)n;
}

#endif /* HYPER_HAS_PYTHON */
