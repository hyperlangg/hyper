# `py` module (CPython host)

`py` is a **builtin module**. It does not reimplement Python packages. When the host is enabled, it talks to the **installed CPython** on the machine through the C API. The default toolchain build ships a **stub**: `available()` is false and other calls raise a clear runtime error so CI needs no Python install.

Design and milestones: [CPython host bridge](../compiler/python-host.md).

## Import

```hyper
import py
```

## Functions (this landing)

| Function | Result |
|----------|--------|
| `py.available()` | `true` if this binary was linked with a CPython host |
| `py.load(name)` | Import a host module by name (host-enabled builds) |
| `py.get(obj, name)` | Attribute lookup on a host value |
| `py.call(fn, args)` | Call a host callable; `args` is a Hyper list |
| `py.str(obj)` | Host `str(obj)` → Hyper string |

Host loads go through `py.load` — Hyper does not silently rewrite `import numpy` as a Hyper module.

## Stub vs host

| Build | Behavior |
|-------|----------|
| Default | `available()` → `false`; `load` / `get` / `call` / `str` → **RuntimeError** (exit **70**) |
| `HYPER_HAS_PYTHON=1` | Real CPython import/call path (see [python-host.md](../compiler/python-host.md)) |

## Example (stub)

```hyper
import py

print(py.available())
```

## Related

- [CPython host bridge](../compiler/python-host.md)
- [JSON module](json-module.md) — same builtin-module wiring pattern
