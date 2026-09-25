# CPython host bridge (`from python import Python`)

Hyper does **not** reimplement the Python package ecosystem. Rebuilding NumPy, Pandas, and similar stacks in Hyper would not scale. Instead Hyper embeds the **installed CPython** on the machine and talks to it through the **CPython C API**.

This document is the contributor contract for that bridge. Syntax stays Hyper’s own. Do not invent a second language surface for host imports.

## Goals

- Load an installed CPython module by name (`numpy`, `math`, …).
- Hold a host object as a Hyper value (payload + kind).
- Call callables, read attributes, and convert a small set of scalars both ways.
- Keep Hyper AOT: the bridge lives in the C runtime and links with `run` / `compile` / `--emit-exe`.

## Non-goals (this milestone and near term)

- Replacing Hyper’s native list/dict/string with host types.
- Transparent `from numpy import array` that invents Hyper AST for every attribute.
- Zero-copy NumPy / buffer protocol (later).
- Async / Python generators as Hyper iterators (later).
- Shipping a private CPython build inside Hyper (use the system install).

## Hyper API

No new grammar. The builtin module is `python`, and the namespace you import is `Python`:

```hyper
from python import Python

print(Python.available())

let math = Python.module("math")
print(math.pi)
print(math.fabs(-3.5))

let np = Python.module("numpy")
let array = np.array([1, 2, 3, 4, 5])
print(array)
```

| Call | Meaning |
|------|---------|
| `Python.available()` | `true` if this binary was linked with a CPython host |
| `Python.module(name)` | `PyImport_ImportModule` — returns a host module |
| `Python.evaluate(expr)` | Evaluate one Python expression |
| `Python.str(obj)` | `str(obj)` on the host → Hyper string |
| `obj.attr` / `obj.attr(args)` / `fn(args)` / `obj[i]` | Attribute, call, and index on a host value |

On a host value, call with positional arguments and `name=value` keywords (`json.dumps(data, indent=2)`). Hyper lists and dicts become Python lists and dicts.

## Runtime model

- New value kind: **`KIND_PY` (11)**. Payload is an opaque host pointer (`PyObject*` when the host is enabled).
- Ownership: Hyper retain/release map to host incref/decref when the host is enabled. The stub build no-ops.
- Printing: `print` uses host `str` when the host is enabled. The stub prints `<py>`.
- Errors: host failures become Hyper `RuntimeError` (exit **70**) with a short message.

## Build modes

| Mode | Macro | Behavior |
|------|--------|----------|
| **Default** | unset or `auto` | Links the real host when `python3-config` works, or when Windows `py -3` / `python` has `Python.h` and `pythonXY.lib`. Otherwise the stub. |
| **Stub** | `HYPER_HAS_PYTHON=0` | `available()` is false. Other calls raise. CI uses this. |
| **Host** | `HYPER_HAS_PYTHON=1` | Require CPython headers and libs. `module`, attribute calls, `name=value` keywords, indexing, and `len`. |

Enable locally (sketch — exact flags vary by OS):

```bash
# Example: Linux with python3-config
export HYPER_PYTHON_CFLAGS="$(python3-config --includes)"
export HYPER_PYTHON_LIBS="$(python3-config --ldflags --embed)"
# Toolchain passes these into clang/gcc when HYPER_HAS_PYTHON=1 (see codegen link step).
```

Windows and macOS need the matching include/lib paths from the official CPython install. Env vars are documented in [Building](../building.md). Ubuntu CI runs a host-enabled smoke job.

## Compiler wiring (mirror `json`)

1. `src/module.rs` — `builtin_module_members("python")` is `Python`.
2. `compiler/lowering.rs` — `from python import Python`, then `module` / attribute / call.
3. `compiler/runtime/hyper_rt_py.c` — C entry points (`hyper_rt_py_*`), stub or `HYPER_HAS_PYTHON`.
4. `compiler/codegen.rs` + `compiler/llvm_emit.rs` — declare + link the `.c` file; pass `-DHYPER_HAS_PYTHON=1` and `HYPER_PYTHON_*` flags when enabled.
5. Optional Rust twin under `compiler/runtime/` only if unit tests need it; AOT truth is the C file.

## Milestones

1. **Stub:** `from python import Python` lowers; `available()` is false; `module` fails cleanly without a Python install.
2. **Host:** `HYPER_HAS_PYTHON` on Ubuntu CI. `module("math")`, attribute calls, `evaluate`, indexing, `len`, and list arguments (`json.dumps`).
3. **Hardening:** exception objects as Hyper errors, refcount audits, `@parallel` + GIL (host calls stay serial).

## Contributor checklist

- Prefer small PRs that match one milestone row.
- Keep the public import as `from python import Python` and `Python.module`.
- Do not teach Hyper to silently rewrite `import numpy` as a Hyper module. Host loads go through `Python.module`.
- Add or extend `ci/` when behavior is user-visible.
- Keep default builds free of a Python dependency.

## Related

- Builtin module pattern: [JSON module](../standard-library/json-module.md)
- Dual backend / linking: [Dual backends](../toolchain/dual-backend.md)
- Gaps list: [Known limitations](known-limitations.md)
