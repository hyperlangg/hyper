# `python` module (CPython host)

Hyper does not reimplement Python packages. `from python import Python` embeds the **installed CPython** and loads its modules through the C API. Hyper itself stays AOT: the bridge is linked into the executable.

The default toolchain **links the real host when `python3-config` is available, or when a Windows CPython install exposes headers and `pythonXY.lib`**. Otherwise it ships a stub: `Python.available()` is false and `module` / `evaluate` raise **RuntimeError** (exit **70**). Force the stub with `HYPER_HAS_PYTHON=0`, or require the host with `HYPER_HAS_PYTHON=1`. See [Building](../building.md) and [CPython host bridge](../compiler/python-host.md).

## Import

```hyper
from python import Python
```

## Namespace

| Call | Result |
|------|--------|
| `Python.available()` | `true` when this binary was linked with a CPython host |
| `Python.module(name)` | Load an installed module (`"math"`, `"json"`, `"numpy"`, …) |
| `Python.evaluate(expr)` | Evaluate one Python expression |
| `Python.str(obj)` | Host `str(obj)` → Hyper string |

On a host value:

- `mod.name` reads an attribute
- `mod.name(args)` and `mod.name(arg, key=value)` call it; Hyper lists and dicts become Python lists and dicts
- `fn(args)` calls a host callable stored in a variable
- `obj[index]` indexes a host container
- `len(obj)` uses the host length when the value is still a host object
- `print(obj)` prints the host `str(obj)`

Scalars (int, float, bool, str, `None`) unbox to Hyper values. Modules, callables, and containers stay host values.

`import numpy` is not a Hyper module. Load it with `Python.module("numpy")`.

## Example

```hyper
from python import Python

let math = Python.module("math")
print(math.pi)
print(math.fabs(-3.5))

let np = Python.module("numpy")
let array = np.array([1, 2, 3, 4, 5])
print(array)
```

`numpy` must be installed in the same CPython that Hyper links against.

## Related

- [CPython host bridge](../compiler/python-host.md)
- [JSON module](json-module.md)
