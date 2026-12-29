# core-engine (Python bindings)

Typed Python wrapper around the CORE ENGINE C ABI (v1). Uses `ctypes` (stdlib only).

## Install (development)

```sh
cd interoperability/python
pip install -e .
```

The shared library `core_engine_c.dll` / `libcore_engine_c.so` / `libcore_engine_c.dylib` must be
loadable. Either place it next to your script, set `CORE_ENGINE_LIB=/abs/path/to/core_engine_c.dll`,
or build the repo with `-DCORE_ENGINE_BUILD_SHARED=ON`.

## Usage

```python
from core_engine import load, StateMachine

lib = load()
print(lib.version(), lib.abi_version())

with StateMachine() as sm:
    sm.add_state(1, "idle").add_state(2, "running")
    sm.set_initial(1).add_transition(1, 2).transition(2)
    print("current:", sm.current())  # 2
```

## Tests

```sh
python -m pytest tests/ -q
```