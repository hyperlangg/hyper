# CPython host bridge (`import py`)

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

## Hyper API (builtin module `py`)

Same import shape as `json` — no new grammar:

```hyper
import py

print(py.available())

let math = py.load("math")
let pi = py.get(math, "pi")
print(py.str(pi))

let add = py.get(math, "fabs")
print(py.str(py.call(add, [-3.5])))
```

| Call | Meaning |
|------|---------|
| `py.available()` | `true` if this binary was linked with a CPython host |
| `py.load(name)` | `PyImport_ImportModule` — returns a host value |
| `py.get(obj, name)` | attribute / item lookup on a host value |
| `py.call(fn, args)` | call a host callable; `args` is a Hyper list |
| `py.str(obj)` | `str(obj)` on the host → Hyper string |

Later additions (not required for the first green path): `py.int`, `py.float`, `py.none`, `py.set`, exception mapping helpers.

## Runtime model

- New value kind: **`KIND_PY` (11)**. Payload is an opaque host pointer (`PyObject*` when the host is enabled).
- Ownership: Hyper retain/release map to host incref/decref when the host is enabled. The stub build no-ops.
- Printing: `print` shows `<py>` for host values until `py.str` is used.
- Errors: host failures become Hyper `RuntimeError` (exit **70**) with a short message.

## Build modes

| Mode | Macro | Behavior |
|------|--------|----------|
| **Default (stub)** | none | Always links. `available()` is `false`. Other calls raise a clear runtime error. CI stays green without a Python install. |
| **Host enabled** | `HYPER_HAS_PYTHON=1` at C compile time | Include `Python.h`, link `python3.x`. `available()` is `true`. Real import/call path. |

Enable locally (sketch — exact flags vary by OS):

```bash
# Example: Linux with python3-config
export HYPER_PYTHON_CFLAGS="$(python3-config --includes)"
export HYPER_PYTHON_LIBS="$(python3-config --ldflags --embed)"
# Toolchain passes these into clang/gcc when HYPER_HAS_PYTHON=1 (see codegen link step).
```

Windows and macOS need the matching include/lib paths from the official CPython install. Env vars are documented in [Building](../building.md). Ubuntu CI runs a host-enabled smoke job.

## Compiler wiring (mirror `json`)

1. `src/module.rs` — `builtin_module_members("py")`.
2. `compiler/lowering.rs` — `lower_py_call` for `py.*`.
3. `compiler/runtime/hyper_rt_py.c` — C entry points (`hyper_rt_py_*`), stub or `HYPER_HAS_PYTHON`.
4. `compiler/codegen.rs` + `compiler/llvm_emit.rs` — declare + link the `.c` file; pass `-DHYPER_HAS_PYTHON=1` and `HYPER_PYTHON_*` flags when enabled.
5. Optional Rust twin under `compiler/runtime/` only if unit tests need it; AOT truth is the C file.

## Milestones

1. **Stub + docs:** module exists, IR lowers, stub runtime, CI smoke that `available()` is false and `load` fails cleanly.
2. **Host link:** `HYPER_HAS_PYTHON` on Ubuntu CI; `load("math")` + `get` + `str` + scalar `call`.
3. **Richer calls:** nested Hyper lists/dicts as host args; more unbox kinds.
4. **Hardening:** exceptions, refcount audits, `@parallel` + GIL rules (host calls stay serial).

## Contributor checklist

- Prefer small PRs that match one milestone row.
- Do not rename the module to look like another language’s host API.
- Do not teach Hyper to silently rewrite `import numpy` as a Hyper module. Host loads go through `py.load`.
- Add or extend `ci/` when behavior is user-visible.
- Keep default builds free of a Python dependency.

## Related

- Builtin module pattern: [JSON module](../standard-library/json-module.md)
- Dual backend / linking: [Dual backends](../toolchain/dual-backend.md)
- Gaps list: [Known limitations](known-limitations.md)
