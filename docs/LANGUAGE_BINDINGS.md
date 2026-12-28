# CORE ENGINE — Using & importing the engine from other languages

[Français](#utiliser-et-importer-le-moteur-depuis-dautres-langages) · [English](#english) · [Quick start](QUICKSTART.md) · [C ABI guide](C_ABI_GUIDE.md) · [Interactive site](https://akaletekoffilevis.github.io/core-engine/#quickstart)

---

## English

CORE ENGINE is written in C++20, but its **versioned C ABI facade** (`core::engine_c`, header `interoperability/c/include/core_engine/core_engine.h`, ABI version 1) is a normal C shared/static library. Any language with a C FFI can load it directly — **no wrapper package, no code generation, no C++ header parsing required**.

This guide explains **how to build, locate, import and call** the library from Python, C#/.NET, Rust, Node.js/TypeScript, Go, Java, Dart/Flutter and PHP. For the full list of exported functions and status codes, see [C_ABI_GUIDE.md](C_ABI_GUIDE.md) or the [interactive ABI reference](https://akaletekoffilevis.github.io/core-engine/#abi).

### Step 0 — Build a shared library

Most FFI loaders need a **shared** library (`core_engine_c.dll` / `libcore_engine_c.so` / `libcore_engine_c.dylib`). Static builds work too, but require linking the C++ runtime in your final binary (see [C_ABI_GUIDE.md](C_ABI_GUIDE.md#calling-conventions--linking)).

```sh
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

Artifacts are placed under `build/shared/` (on multi-config generators such as Visual Studio, under `build/shared/Release/`):

| OS | File to load |
|---|---|
| Linux | `libcore_engine_c.so` |
| macOS | `libcore_engine_c.dylib` |
| Windows | `core_engine_c.dll` |

Copy that file next to your executable, or add its directory to the dynamic loader path:
- Linux: `LD_LIBRARY_PATH=/abs/path/to/build/shared`
- macOS: `DYLD_LIBRARY_PATH=/abs/path/to/build/shared`
- Windows: add the directory to `PATH`, or place `core_engine_c.dll` beside the `.exe`

> **Verify first:** `core_engine_abi_version()` must return `1`, and `core_engine_version_string()` returns `"0.2.0"`. If loading fails, check architecture (x64 vs x86), OS, and dependency path.

### FFI type mapping

| C ABI type | Python `ctypes` | C# P/Invoke | Rust | Node `koffi` | Go `cgo` | Java JNA | Dart `dart:ffi` | PHP `FFI` |
|---|---|---|---|---|---|---|---|---|
| `core_engine_status_t` (int) | `c_int` | `int` | `c_int` | `int` | `C.core_engine_status_t` | `int` | `Int32` | `int` |
| `uint32_t` | `c_uint32` | `uint` | `u32` | `uint32` | `C.uint32_t` | `int` | `Uint32` | `unsigned int` |
| `uint64_t` | `c_uint64` | `ulong` | `u64` | `uint64` | `C.uint64_t` | `long` | `Uint64` | `unsigned long long` |
| `int64_t` | `c_int64` | `long` | `i64` | `int64` | `C.int64_t` | `long` | `Int64` | `long long` |
| `size_t` | `c_size_t` | `nuint` | `usize` | `size_t` | `C.size_t` | `NativeLong` / `long` | `UintPtr` | `size_t` |
| `const char*` (in) | `c_char_p` | `string` (Ansi) | `*const c_char` | `str` | `*C.char` | `String` | `Pointer<Utf8>` | `string` |
| `const char*` (out, static) | `c_char_p` | `IntPtr` | `*const c_char` | `str` | `*C.char` | `String` | `Pointer<Utf8>` | `string` |
| opaque handle `T*` | `c_void_p` | `IntPtr` | `*mut c_void` | `void *` | `*C.T` | `Pointer` | `Pointer<Void>` | `FFI\CData` |
| `uint64_t*` (out) | `POINTER(c_uint64)` | `out ulong` | `*mut u64` | — | `*C.uint64_t` | `LongByReference` | `Pointer<Uint64>` | `FFI\CData` |

**Golden rules:** always set `restype`/`argtypes` (or equivalent) for **every** function — otherwise the runtime assumes `int` and 64-bit pointers get truncated. Pass UTF-8 NUL-terminated strings. `const char*` values returned by `core_engine_version_string()` and `core_engine_status_name()` are static: never free them. Never free opaque handles with the host allocator; always call `*_destroy()`.

The examples below all run the same workflow: check the version → create a state machine → register `idle` (1) and `running` (2) → set `idle` as initial → add transition `1 → 2` → transition to `2` → destroy. Every C status code is `0` (`CORE_ENGINE_OK`) on success; any other value is an error, and `core_engine_status_name(st)` gives its symbolic name.

---

### 1. Python — `ctypes` (stdlib, zero dependencies)

**Import = load the shared library with `ctypes.CDLL`.** No pip package needed.

```python
import ctypes
import os

HERE = os.path.dirname(os.path.abspath(__file__))
lib_path = {
    "nt": "core_engine_c.dll",
    "darwin": "libcore_engine_c.dylib",
}.get(os.name, "libcore_engine_c.so")
lib = ctypes.CDLL(os.path.join(HERE, lib_path))

# Declare signatures BEFORE calling (64-bit handles would be truncated otherwise)
lib.core_engine_version_string.restype = ctypes.c_char_p
lib.core_engine_abi_version.restype = ctypes.c_uint32
lib.core_engine_status_name.argtypes = [ctypes.c_int]
lib.core_engine_status_name.restype = ctypes.c_char_p

lib.core_engine_state_machine_create.restype = ctypes.c_void_p
lib.core_engine_state_machine_destroy.argtypes = [ctypes.c_void_p]
lib.core_engine_state_machine_add_state.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_char_p]
lib.core_engine_state_machine_add_state.restype = ctypes.c_int
lib.core_engine_state_machine_set_initial.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_set_initial.restype = ctypes.c_int
lib.core_engine_state_machine_add_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64]
lib.core_engine_state_machine_add_transition.restype = ctypes.c_int
lib.core_engine_state_machine_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_transition.restype = ctypes.c_int
lib.core_engine_state_machine_current.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
lib.core_engine_state_machine_current.restype = ctypes.c_int

print(lib.core_engine_version_string().decode(), "abi", lib.core_engine_abi_version())

sm = lib.core_engine_state_machine_create()
if not sm:
    raise RuntimeError("core_engine_state_machine_create returned NULL")
try:
    for fn, args in [
        (lib.core_engine_state_machine_add_state, (sm, 1, b"idle")),
        (lib.core_engine_state_machine_add_state, (sm, 2, b"running")),
        (lib.core_engine_state_machine_set_initial, (sm, 1)),
        (lib.core_engine_state_machine_add_transition, (sm, 1, 2)),
        (lib.core_engine_state_machine_transition, (sm, 2)),
    ]:
        st = fn(*args)
        if st != 0:
            raise RuntimeError(lib.core_engine_status_name(st).decode())
    current = ctypes.c_uint64()
    assert lib.core_engine_state_machine_current(sm, ctypes.byref(current)) == 0
    print("current state:", current.value)
finally:
    lib.core_engine_state_machine_destroy(sm)
```

**Buffer pattern (status messages / timestamps):**

```python
st = 5  # CORE_ENGINE_INVALID_TRANSITION
lib.core_engine_status_message_copy.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_size_t]
lib.core_engine_status_message_copy.restype = ctypes.c_size_t
needed = lib.core_engine_status_message_copy(st, None, 0)
buf = ctypes.create_string_buffer(needed + 1)
lib.core_engine_status_message_copy(st, buf, needed + 1)
print(buf.value.decode())
```

---

### 2. C# / .NET — `P/Invoke` (`DllImport` / `LibraryImport`)

**Import = declare `[DllImport]` static extern methods.** Place `core_engine_c.dll` (or `.so`/`.dylib`) next to the app binary, or set `LD_LIBRARY_PATH` / `DYLD_LIBRARY_PATH`.

```csharp
using System;
using System.Runtime.InteropServices;

internal static class CoreEngine
{
    private const string Lib = "core_engine_c"; // resolves core_engine_c.dll / .so / .dylib

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint core_engine_abi_version();

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr core_engine_version_string();

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr core_engine_state_machine_create();

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void core_engine_state_machine_destroy(IntPtr sm);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int core_engine_state_machine_add_state(IntPtr sm, ulong id, string name);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_set_initial(IntPtr sm, ulong id);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_add_transition(IntPtr sm, ulong from, ulong to);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_transition(IntPtr sm, ulong to);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_current(IntPtr sm, out ulong id);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr core_engine_status_name(int status);
}

class Program
{
    static int Main()
    {
        Console.WriteLine($"abi {CoreEngine.core_engine_abi_version()}");
        IntPtr sm = CoreEngine.core_engine_state_machine_create();
        if (sm == IntPtr.Zero) return 1;
        try
        {
            int st = CoreEngine.core_engine_state_machine_add_state(sm, 1, "idle");
            st |= CoreEngine.core_engine_state_machine_add_state(sm, 2, "running");
            st |= CoreEngine.core_engine_state_machine_set_initial(sm, 1);
            st |= CoreEngine.core_engine_state_machine_add_transition(sm, 1, 2);
            st |= CoreEngine.core_engine_state_machine_transition(sm, 2);
            if (st != 0) return 1;
            CoreEngine.core_engine_state_machine_current(sm, out ulong current);
            Console.WriteLine($"current state: {current}");
            return 0;
        }
        finally { CoreEngine.core_engine_state_machine_destroy(sm); }
    }
}
```

> On .NET 7+ you can also use `[LibraryImport("core_engine_c", StringMarshalling = StringMarshalling.Utf8)]` with source generation. For native AOT or custom lookup paths, call `NativeLibrary.SetDllImportResolver(typeof(CoreEngine).Assembly, ...)`.

---

### 3. Rust — `libloading` (runtime load) or `extern "C"` (link time)

**Import option A (runtime):** add `libloading = "0.8"` to `Cargo.toml`, load the shared library and look up symbols.

```rust
use libloading::{Library, Symbol};
use std::ffi::{c_char, c_int, c_void, CStr, CString};

type Create = unsafe extern "C" fn() -> *mut c_void;
type Destroy = unsafe extern "C" fn(*mut c_void);
type U64Op = unsafe extern "C" fn(*mut c_void, u64, u64) -> c_int;
type AddState = unsafe extern "C" fn(*mut c_void, u64, *const c_char) -> c_int;
type Transition = unsafe extern "C" fn(*mut c_void, u64) -> c_int;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    unsafe {
        #[cfg(target_os = "windows")]
        let lib = Library::new("core_engine_c.dll")?;
        #[cfg(target_os = "macos")]
        let lib = Library::new("libcore_engine_c.dylib")?;
        #[cfg(target_os = "linux")]
        let lib = Library::new("libcore_engine_c.so")?;

        let create: Symbol<Create> = lib.get(b"core_engine_state_machine_create\0")?;
        let destroy: Symbol<Destroy> = lib.get(b"core_engine_state_machine_destroy\0")?;
        let add_state: Symbol<AddState> = lib.get(b"core_engine_state_machine_add_state\0")?;
        let set_initial: Symbol<Transition> = lib.get(b"core_engine_state_machine_set_initial\0")?;
        let add_trans: Symbol<U64Op> = lib.get(b"core_engine_state_machine_add_transition\0")?;
        let transition: Symbol<Transition> = lib.get(b"core_engine_state_machine_transition\0")?;
        let version: Symbol<unsafe extern "C" fn() -> *const c_char> =
            lib.get(b"core_engine_version_string\0")?;

        println!("core {}", CStr::from_ptr(version()).to_str()?);
        let idle = CString::new("idle")?;
        let running = CString::new("running")?;
        let sm = create();
        assert!(!sm.is_null());
        assert_eq!(add_state(sm, 1, idle.as_ptr()), 0);
        assert_eq!(add_state(sm, 2, running.as_ptr()), 0);
        assert_eq!(set_initial(sm, 1), 0);
        assert_eq!(add_trans(sm, 1, 2), 0);
        assert_eq!(transition(sm, 2), 0);
        destroy(sm);
    }
    Ok(())
}
```

**Import option B (link time):** declare `unsafe extern "C" { ... }` in Rust and link via `build.rs`:

```rust
// build.rs
fn main() {
    println!("cargo:rustc-link-search=native=../build/shared");
    println!("cargo:rustc-link-lib=dylib=core_engine_c");
}
```

---

### 4. Node.js / TypeScript — `koffi` (recommended) or `ffi-napi`

**Import = `koffi.load(...)`.** Install with `npm install koffi` (prebuilt binaries, no compilation needed).

```js
import koffi from "koffi";

const lib = koffi.load("./libcore_engine_c.so"); // .dylib on macOS, core_engine_c.dll on Windows

const statusName = lib.func("core_engine_status_name", "str", ["int"]);
const version = lib.func("core_engine_version_string", "str", []);
const abiVersion = lib.func("core_engine_abi_version", "uint32", []);
const create = lib.func("core_engine_state_machine_create", "void *", []);
const destroy = lib.func("core_engine_state_machine_destroy", "void", ["void *"]);
const addState = lib.func("core_engine_state_machine_add_state", "int", ["void *", "uint64", "str"]);
const setInitial = lib.func("core_engine_state_machine_set_initial", "int", ["void *", "uint64"]);
const addTransition = lib.func("core_engine_state_machine_add_transition", "int", ["void *", "uint64", "uint64"]);
const transition = lib.func("core_engine_state_machine_transition", "int", ["void *", "uint64"]);

console.log(`core ${version()} (abi ${abiVersion()})`);

const sm = create();
try {
  for (const st of [
    addState(sm, 1, "idle"),
    addState(sm, 2, "running"),
    setInitial(sm, 1),
    addTransition(sm, 1, 2),
    transition(sm, 2),
  ]) {
    if (st !== 0) throw new Error(statusName(st));
  }
  console.log("transition OK");
} finally {
  destroy(sm);
}
```

For cross-platform paths, use `import { platform } from "node:process"` and map `win32 → core_engine_c.dll`, `darwin → libcore_engine_c.dylib`, `linux → libcore_engine_c.so`.

---

### 5. Go — `cgo`

**Import = `#include "core_engine/core_engine.h"` in the cgo preamble + linker flags.** Go's `C` pseudo-package maps the C ABI directly.

```go
package main

/*
#cgo CFLAGS: -I${SRCDIR}/interoperability/c/include
#cgo LDFLAGS: -L${SRCDIR}/build/shared -lcore_engine_c
#include "core_engine/core_engine.h"
#include <stdlib.h>
*/
import "C"
import (
    "fmt"
    "unsafe"
)

func check(st C.core_engine_status_t) {
    if st != C.CORE_ENGINE_OK {
        panic(C.GoString(C.core_engine_status_name(st)))
    }
}

func main() {
    fmt.Printf("core %s (abi %d)\n",
        C.GoString(C.core_engine_version_string()), C.core_engine_abi_version())

    sm := C.core_engine_state_machine_create()
    if sm == nil { panic("create failed") }
    defer C.core_engine_state_machine_destroy(sm)

    idle := C.CString("idle")
    running := C.CString("running")
    defer C.free(unsafe.Pointer(idle))
    defer C.free(unsafe.Pointer(running))

    check(C.core_engine_state_machine_add_state(sm, 1, idle))
    check(C.core_engine_state_machine_add_state(sm, 2, running))
    check(C.core_engine_state_machine_set_initial(sm, 1))
    check(C.core_engine_state_machine_add_transition(sm, 1, 2))
    check(C.core_engine_state_machine_transition(sm, 2))

    var current C.uint64_t
    check(C.core_engine_state_machine_current(sm, &current))
    fmt.Println("current state:", current)
}
```

> For a static build, append `-lstdc++` (Linux) / `-lc++` (macOS) to `#cgo LDFLAGS`. On Windows with MinGW, link against the matching `libstdc++`. Do not pass Go pointers to C functions that retain them beyond the call.

---

### 6. Java — `JNA`

**Import = a `Library` interface loaded with `Native.load`.** Add JNA (`com.sun.jna:jna:5.14.0`) to Maven/Gradle, put the shared library on the JNA search path (`-Djna.library.path=/abs/path/to/build/shared`; JNA does not consult `java.library.path`).

```java
import com.sun.jna.Library;
import com.sun.jna.Native;
import com.sun.jna.Pointer;
import com.sun.jna.ptr.LongByReference;

public class Quickstart {
    public interface CoreEngine extends Library {
        CoreEngine INSTANCE = Native.load("core_engine_c", CoreEngine.class);
        String core_engine_version_string();
        int core_engine_abi_version();
        Pointer core_engine_state_machine_create();
        void core_engine_state_machine_destroy(Pointer sm);
        int core_engine_state_machine_add_state(Pointer sm, long id, String name);
        int core_engine_state_machine_set_initial(Pointer sm, long id);
        int core_engine_state_machine_add_transition(Pointer sm, long from, long to);
        int core_engine_state_machine_transition(Pointer sm, long to);
        int core_engine_state_machine_current(Pointer sm, LongByReference out);
        String core_engine_status_name(int status);
    }

    public static void main(String[] args) {
        CoreEngine ce = CoreEngine.INSTANCE;
        System.out.printf("core %s (abi %d)%n",
            ce.core_engine_version_string(), ce.core_engine_abi_version());
        Pointer sm = ce.core_engine_state_machine_create();
        if (sm == Pointer.NULL) throw new IllegalStateException("create failed");
        try {
            check(ce, ce.core_engine_state_machine_add_state(sm, 1, "idle"));
            check(ce, ce.core_engine_state_machine_add_state(sm, 2, "running"));
            check(ce, ce.core_engine_state_machine_set_initial(sm, 1));
            check(ce, ce.core_engine_state_machine_add_transition(sm, 1, 2));
            check(ce, ce.core_engine_state_machine_transition(sm, 2));
            LongByReference current = new LongByReference();
            check(ce, ce.core_engine_state_machine_current(sm, current));
            System.out.println("current state: " + current.getValue());
        } finally {
            ce.core_engine_state_machine_destroy(sm);
        }
    }

    private static void check(CoreEngine ce, int status) {
        if (status != 0) throw new IllegalStateException(ce.core_engine_status_name(status));
    }
}
```

> JNA defaults to the platform's C calling convention and UTF-8/ANSI string mapping. For absolute paths, pass the full path to `Native.load("/abs/path/libcore_engine_c.so", CoreEngine.class)`.

---

### 7. Dart / Flutter — `dart:ffi`

**Import = `DynamicLibrary.open(...)` + `lookupFunction`.** Bundle the shared library with the app (`android/app/src/main/jniLibs/<abi>/`, `ios/`, `macos/Contents/Frameworks/`, or next to a desktop executable).

```dart
import 'dart:ffi';
import 'dart:io' show Platform;
import 'package:ffi/ffi.dart';

final DynamicLibrary lib = DynamicLibrary.open(
  Platform.isWindows ? 'core_engine_c.dll'
  : Platform.isMacOS ? 'libcore_engine_c.dylib'
  : 'libcore_engine_c.so',
);

final int Function() abiVersion = lib.lookupFunction<Uint32 Function(), int Function()>(
    'core_engine_abi_version');
final Pointer<Utf8> Function() versionString = lib.lookupFunction<
    Pointer<Utf8> Function(), Pointer<Utf8> Function()>('core_engine_version_string');
final Pointer<Void> Function() create = lib.lookupFunction<
    Pointer<Void> Function(), Pointer<Void> Function()>(
    'core_engine_state_machine_create');
final void Function(Pointer<Void>) destroy = lib.lookupFunction<
    Void Function(Pointer<Void>), void Function(Pointer<Void>)>(
    'core_engine_state_machine_destroy');
final int Function(Pointer<Void>, Uint64, Pointer<Utf8>) addState = lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64, Pointer<Utf8>),
    int Function(Pointer<Void>, int, Pointer<Utf8>)>('core_engine_state_machine_add_state');
final int Function(Pointer<Void>, Uint64) setInitial = lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64),
    int Function(Pointer<Void>, int)>('core_engine_state_machine_set_initial');
final int Function(Pointer<Void>, Uint64, Uint64) addTransition = lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64, Uint64),
    int Function(Pointer<Void>, int, int)>('core_engine_state_machine_add_transition');
final int Function(Pointer<Void>, Uint64) transition = lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64),
    int Function(Pointer<Void>, int)>('core_engine_state_machine_transition');

void main() {
  print('core ${versionString().toDartString()} (abi ${abiVersion()})');
  final sm = create();
  try {
    final idle = 'idle'.toNativeUtf8();
    final running = 'running'.toNativeUtf8();
    if (addState(sm, 1, idle) != 0 || addState(sm, 2, running) != 0 ||
        setInitial(sm, 1) != 0 || addTransition(sm, 1, 2) != 0 ||
        transition(sm, 2) != 0) {
      throw StateError('core_engine state machine failed');
    }
    calloc.free(idle);
    calloc.free(running);
    print('transition OK');
  } finally {
    destroy(sm);
  }
}
```

---

### 8. PHP — `FFI` (`ext-ffi`)

**Import = `FFI::cdef(declarations, libraryPath)`.** Enable `extension=ffi` in `php.ini`, build with `-DCORE_ENGINE_BUILD_SHARED=ON`.

```php
<?php
$lib = PHP_OS_FAMILY === 'Windows' ? 'core_engine_c.dll'
     : (PHP_OS_FAMILY === 'Darwin' ? 'libcore_engine_c.dylib' : 'libcore_engine_c.so');

$ffi = FFI::cdef(<<<C
    unsigned int core_engine_abi_version(void);
    const char* core_engine_version_string(void);
    const char* core_engine_status_name(int status);
    void* core_engine_state_machine_create(void);
    void core_engine_state_machine_destroy(void* sm);
    int core_engine_state_machine_add_state(void* sm, unsigned long long id, const char* name);
    int core_engine_state_machine_set_initial(void* sm, unsigned long long id);
    int core_engine_state_machine_add_transition(void* sm, unsigned long long from, unsigned long long to);
    int core_engine_state_machine_transition(void* sm, unsigned long long to);
C, __DIR__ . '/' . $lib);

echo "core " . FFI::string($ffi->core_engine_version_string())
   . " (abi " . $ffi->core_engine_abi_version() . ")\n";

$sm = $ffi->core_engine_state_machine_create();
try {
    $calls = [
        fn() => $ffi->core_engine_state_machine_add_state($sm, 1, "idle"),
        fn() => $ffi->core_engine_state_machine_add_state($sm, 2, "running"),
        fn() => $ffi->core_engine_state_machine_set_initial($sm, 1),
        fn() => $ffi->core_engine_state_machine_add_transition($sm, 1, 2),
        fn() => $ffi->core_engine_state_machine_transition($sm, 2),
    ];
    foreach ($calls as $call) {
        $st = $call();
        if ($st !== 0) {
            throw new RuntimeException(FFI::string($ffi->core_engine_status_name($st)));
        }
    }
    echo "transition OK\n";
} finally {
    $ffi->core_engine_state_machine_destroy($sm);
}
```

---

### Troubleshooting foreign-language imports

| Symptom | Likely cause | Fix |
|---|---|---|
| `cannot open shared object file` / `DllNotFoundException` | Library not on loader path or wrong filename | Put `libcore_engine_c.so` / `.dylib` / `core_engine_c.dll` next to the host executable or set `LD_LIBRARY_PATH`, `DYLD_LIBRARY_PATH`, or `PATH` |
| `%1 is not a valid Win32 application` / `bad CPU type` | Architecture mismatch (x86 host vs x64 library, or ARM vs x64) | Build the library for the host's architecture |
| Truncated handles / crashes on 64-bit | Missing `restype`/`argtypes` or wrong `int` declaration | Declare every opaque handle as pointer-sized (`c_void_p`, `IntPtr`, `void*`, `Pointer`) |
| `undefined symbol: __cxa_begin_catch` / `operator new` | Static C++ library linked without C++ runtime | Use a shared build, or link C++ runtime (`-lstdc++` / `-lc++` / `LINKER_LANGUAGE CXX`) |
| `unresolved symbol core_engine_*` | `CORE_ENGINE_BUILD_C_ABI=OFF` or wrong target | Configure with `-DCORE_ENGINE_BUILD_C_ABI=ON` (default ON) and link `core::engine_c` |
| Garbled error messages | Static char pointers freed by the host | Never free `core_engine_version_string()` or `core_engine_status_name()`; they are static |
| Crash when calling from multiple threads on one handle | Handle is not internally synchronized | Serialize calls per handle or create one handle per thread |

---

## Utiliser et importer le moteur depuis d'autres langages

**CORE ENGINE** est écrit en C++20, mais sa **façade ABI C versionnée** (`core::engine_c`, en-tête `interoperability/c/include/core_engine/core_engine.h`, ABI version 1) est une bibliothèque C partagée ou statique ordinaire. Tout langage disposant d'une FFI C peut la charger directement — **aucun paquet wrapper, aucune génération de code, aucun parsing d'en-têtes C++ requis**.

Ce guide explique **comment compiler, localiser, importer et appeler** la bibliothèque depuis Python, C#/.NET, Rust, Node.js/TypeScript, Go, Java, Dart/Flutter et PHP. Pour la liste complète des fonctions et des codes de statut, consultez [C_ABI_GUIDE.md](C_ABI_GUIDE.md) ou la [référence ABI interactive](https://akaletekoffilevis.github.io/core-engine/#abi).

### Étape 0 — Compiler une bibliothèque partagée

La plupart des chargeurs FFI ont besoin d'une bibliothèque **partagée** (`core_engine_c.dll` / `libcore_engine_c.so` / `libcore_engine_c.dylib`). Les compilations statiques fonctionnent aussi, mais nécessitent de lier le runtime C++ dans le binaire final.

```powershell
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

| Système | Fichier à charger |
|---|---|
| Linux | `libcore_engine_c.so` |
| macOS | `libcore_engine_c.dylib` |
| Windows | `core_engine_c.dll` |

Copiez ce fichier à côté de votre exécutable, ou ajoutez son dossier au chemin du chargeur dynamique :
- Linux : `LD_LIBRARY_PATH=/chemin/absolu/vers/build/shared`
- macOS : `DYLD_LIBRARY_PATH=/chemin/absolu/vers/build/shared`
- Windows : ajoutez le dossier à `PATH`, ou placez `core_engine_c.dll` à côté du `.exe`

> **Vérification rapide :** `core_engine_abi_version()` doit retourner `1`, et `core_engine_version_string()` retourne `"0.2.0"`.

### Correspondance des types FFI

Le tableau de correspondance des types (section anglaise) s'applique identiquement en français : `uint64_t` → `c_uint64` / `ulong` / `u64` / `uint64` / `C.uint64_t` / `long` / `Uint64` / `unsigned long long`, les poignées opaques → pointeur de taille machine (`c_void_p`, `IntPtr`, `*mut c_void`, `void*`, `Pointer`), les statuts → `int` signé.

**Règles d'or :** déclarez explicitement le type de retour et les arguments de **chaque** fonction (sinon le runtime suppose `int` et tronque les pointeurs 64 bits). Les chaînes passées en entrée doivent être UTF-8 terminées par NUL. Les `const char*` retournés par `core_engine_version_string()` et `core_engine_status_name()` sont statiques : **ne jamais les libérer**. Les poignées opaques se libèrent uniquement avec `*_destroy()`.

### Exemples d'importation complets

Tous les extraits de la section anglaise ci-dessus sont directement copiables et utilisent le même scénario réel : requête de version → création d'une machine à états → ajout des états `idle` (1) et `running` (2) → état initial → transition `1 → 2` → destruction. Ils couvrent :

1. **Python** — `ctypes` (bibliothèque standard, zéro dépendance) : `ctypes.CDLL`, déclaration de `restype`/`argtypes`, lecture d'un message via tampon `create_string_buffer`.
2. **C# / .NET** — `P/Invoke` (`[DllImport]`, `CallingConvention.Cdecl`, `CharSet.Ansi`), ou `[LibraryImport]` sur .NET 7+.
3. **Rust** — `libloading::Library::new` + `Symbol` (chargement à l'exécution), ou `extern "C"` + `build.rs` (liaison à l'édition).
4. **Node.js / TypeScript** — `koffi.load(...)` + `lib.func(...)` (`npm install koffi`).
5. **Go** — `cgo` avec `#cgo CFLAGS` / `#cgo LDFLAGS` et `#include "core_engine/core_engine.h"`.
6. **Java** — `JNA` : interface `extends Library` + `Native.load("core_engine_c", ...)`, `-Djna.library.path=...`.
7. **Dart / Flutter** — `dart:ffi` : `DynamicLibrary.open(...)` + `lookupFunction`, embarquement de la bibliothèque selon la plateforme.
8. **PHP** — `ext-ffi` : `FFI::cdef(déclarations, chemin)`, `FFI::string(...)` pour lire les chaînes C.

Le [site de documentation](https://akaletekoffilevis.github.io/core-engine/#quickstart) propose également les 10 quickstarts (C++20, C, Python, C#, Rust, Node.js/TS, Go, Java, Dart/Flutter, PHP) avec onglets, coloration syntaxique, bouton « Copier » et bascule **EN/FR + jour/nuit**.

### Dépannage des imports multi-langages

| Symptôme | Cause probable | Solution |
|---|---|---|
| `cannot open shared object file` / `DllNotFoundException` | Bibliothèque absente du chemin de chargement | Placer `libcore_engine_c.so` / `.dylib` / `core_engine_c.dll` à côté de l'exécutable ou configurer `LD_LIBRARY_PATH` / `DYLD_LIBRARY_PATH` / `PATH` |
| « n'est pas une application Win32 valide » / `bad CPU type` | Architecture incompatible (x86 vs x64, ARM vs x64) | Compiler la bibliothèque pour l'architecture de l'hôte |
| Poignées tronquées / plantages en 64 bits | `restype`/`argtypes` manquants ou `int` au lieu de pointeur | Déclarer toutes les poignées comme pointeurs taille machine |
| `undefined symbol: __cxa_begin_catch` / `operator new` | Bibliothèque statique C++ liée sans runtime C++ | Utiliser le build partagé, ou lier `-lstdc++` / `-lc++` / `LINKER_LANGUAGE CXX` |
| `unresolved symbol core_engine_*` | `CORE_ENGINE_BUILD_C_ABI=OFF` ou mauvaise cible | Configurer avec `-DCORE_ENGINE_BUILD_C_ABI=ON` (ON par défaut) et lier `core::engine_c` |
| Messages de statut corrompus | Pointeur statique libéré par l'hôte | Ne jamais libérer `core_engine_version_string()` ni `core_engine_status_name()` |
| Plantage avec plusieurs threads sur une même poignée | Poignée non synchronisée en interne | Sérialiser les appels par poignée ou créer une poignée par thread |
