/* CORE ENGINE documentation — structured reference content (accurate to 0.2.0 / C ABI v1) */
window.CE_CONTENT = {
  /* ---------------------------------------------------------------- Quickstarts */
  quickstart: [
    {
      id: "cpp", label: "C++20", badge: "native API", file: "main.cpp",
      code: `#include "core/core.hpp"
#include <iostream>
#include <memory>
#include <string>

struct OrderCreated { std::string id; };

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("order.created");
  if (!type.has_value()) return 1;

  ManualClock clock;              // {{code.cmt.deterministic}}
  SequentialIdGenerator ids;
  EventBus bus{clock, ids};

  auto handler = std::make_shared<TypedEventHandler<OrderCreated>>(
      type.value(), [](const OrderCreated& order) {
        std::cout << "handled order: " << order.id << '\\n';
        return VoidResult::ok({});
      });
  if (!bus.registry().subscribe(type.value(), handler).has_value()) return 1;

  const auto enqueued = bus.enqueue<OrderCreated>(
      type.value(), OrderCreated{"order-42"});
  if (!enqueued.has_value()) return 1;

  const auto results = bus.flush();
  if (!results.has_value() || results.value().empty()) return 1;
  std::cout << "events handled: " << results.value().size() << '\\n';
}`
    },
    {
      id: "c", label: "C", badge: "ABI v1", file: "main.c",
      code: `#include "core_engine/core_engine.h"
#include <stdio.h>

int main(void) {
  printf("core %s (abi %u)\\n",
         core_engine_version_string(), core_engine_abi_version());

  core_engine_state_machine_t* sm = core_engine_state_machine_create();
  if (!sm) return 1;

  core_engine_status_t st = core_engine_state_machine_add_state(sm, 1, "idle");
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_add_state(sm, 2, "running");
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_set_initial(sm, 1);
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_add_transition(sm, 1, 2);
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_transition(sm, 2);

  uint64_t current = 0;
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_current(sm, &current);
  printf("status=%s current=%llu\\n", core_engine_status_name(st),
         (unsigned long long)current);

  core_engine_state_machine_destroy(sm);
  return st == CORE_ENGINE_OK ? 0 : 1;
}`
    },
    {
      id: "python", label: "Python", badge: "ctypes", file: "quickstart.py",
      code: `import ctypes, os

# {{code.cmt.load}}
lib = ctypes.CDLL(os.path.abspath("libcore_engine_c.so"))  # .dylib / .dll

lib.core_engine_version_string.restype = ctypes.c_char_p
lib.core_engine_abi_version.restype = ctypes.c_uint32
lib.core_engine_state_machine_create.restype = ctypes.c_void_p
lib.core_engine_state_machine_destroy.argtypes = [ctypes.c_void_p]
lib.core_engine_state_machine_add_state.argtypes = [
    ctypes.c_void_p, ctypes.c_uint64, ctypes.c_char_p]
lib.core_engine_state_machine_add_state.restype = ctypes.c_int
lib.core_engine_state_machine_set_initial.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_set_initial.restype = ctypes.c_int
lib.core_engine_state_machine_add_transition.argtypes = [
    ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64]
lib.core_engine_state_machine_add_transition.restype = ctypes.c_int
lib.core_engine_state_machine_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_transition.restype = ctypes.c_int
lib.core_engine_state_machine_current.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
lib.core_engine_state_machine_current.restype = ctypes.c_int
lib.core_engine_status_name.argtypes = [ctypes.c_int]
lib.core_engine_status_name.restype = ctypes.c_char_p

print(lib.core_engine_version_string().decode(), "abi", lib.core_engine_abi_version())

sm = lib.core_engine_state_machine_create()
try:
    for fn, args in [
        (lib.core_engine_state_machine_add_state, (sm, 1, b"idle")),
        (lib.core_engine_state_machine_add_state, (sm, 2, b"running")),
        (lib.core_engine_state_machine_set_initial, (sm, 1)),
        (lib.core_engine_state_machine_add_transition, (sm, 1, 2)),
        (lib.core_engine_state_machine_transition, (sm, 2)),
    ]:
        st = fn(*args)
        assert st == 0, lib.core_engine_status_name(st).decode()
    current = ctypes.c_uint64()
    st = lib.core_engine_state_machine_current(sm, ctypes.byref(current))
    assert st == 0
    print("current state:", current.value)
finally:
    lib.core_engine_state_machine_destroy(sm)`
    },
    {
      id: "csharp", label: "C# / .NET", badge: "P/Invoke", file: "Program.cs",
      code: `using System;
using System.Runtime.InteropServices;

internal static class CoreEngine
{
    private const string Lib = "core_engine_c"; // core_engine_c.dll / .so / .dylib

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr core_engine_version_string();

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint core_engine_abi_version();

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
}

class Program
{
    static int Main()
    {
        Console.WriteLine($"abi {CoreEngine.core_engine_abi_version()}");
        IntPtr sm = CoreEngine.core_engine_state_machine_create();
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
}`
    },
    {
      id: "rust", label: "Rust", badge: "libloading", file: "src/main.rs",
      code: `use libloading::{Library, Symbol};
use std::ffi::{c_char, c_int, c_void, CStr, CString};

type Create = unsafe extern "C" fn() -> *mut c_void;
type Destroy = unsafe extern "C" fn(*mut c_void);
type Status = unsafe extern "C" fn() -> c_int;
type AddState = unsafe extern "C" fn(*mut c_void, u64, *const c_char) -> c_int;
type Transition = unsafe extern "C" fn(*mut c_void, u64, u64) -> c_int;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    unsafe {
        let lib = Library::new("libcore_engine_c.so")?; // .dylib / core_engine_c.dll
        let create: Symbol<Create> = lib.get(b"core_engine_state_machine_create\\0")?;
        let destroy: Symbol<Destroy> = lib.get(b"core_engine_state_machine_destroy\\0")?;
        let add_state: Symbol<AddState> = lib.get(b"core_engine_state_machine_add_state\\0")?;
        let set_initial: Symbol<Transition> = lib.get(b"core_engine_state_machine_set_initial\\0")?;
        let add_trans: Symbol<Transition> = lib.get(b"core_engine_state_machine_add_transition\\0")?;
        let transition: Symbol<Transition> = lib.get(b"core_engine_state_machine_transition\\0")?;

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

        let version: Symbol<unsafe extern "C" fn() -> *const c_char> =
            lib.get(b"core_engine_version_string\\0")?;
        println!("core {}", CStr::from_ptr(version()).to_str()?);
    }
    Ok(())
}`
    },
    {
      id: "node", label: "Node.js / TS", badge: "koffi", file: "quickstart.mjs",
      code: `import koffi from "koffi";

// {{code.cmt.load}}
const lib = koffi.load("./libcore_engine_c.so"); // .dylib / core_engine_c.dll

const status = lib.func("core_engine_status_name", "str", ["int"]);
const version = lib.func("core_engine_version_string", "str", []);
const abiVersion = lib.func("core_engine_abi_version", "uint32", []);
const create = lib.func("core_engine_state_machine_create", "void *", []);
const destroy = lib.func("core_engine_state_machine_destroy", "void", ["void *"]);
const addState = lib.func("core_engine_state_machine_add_state", "int",
                          ["void *", "uint64", "str"]);
const setInitial = lib.func("core_engine_state_machine_set_initial", "int",
                            ["void *", "uint64"]);
const addTransition = lib.func("core_engine_state_machine_add_transition", "int",
                               ["void *", "uint64", "uint64"]);
const transition = lib.func("core_engine_state_machine_transition", "int",
                            ["void *", "uint64"]);

console.log(\`core \${version()} (abi \${abiVersion()})\`);

const sm = create();
try {
  for (const st of [
    addState(sm, 1, "idle"),
    addState(sm, 2, "running"),
    setInitial(sm, 1),
    addTransition(sm, 1, 2),
    transition(sm, 2),
  ]) {
    if (st !== 0) throw new Error(status(st));
  }
  console.log("transition OK");
} finally {
  destroy(sm);
}`
    },
    {
      id: "go", label: "Go", badge: "cgo", file: "main.go",
      code: `package main

/*
#cgo CFLAGS: -I\${SRCDIR}/interoperability/c/include
#cgo LDFLAGS: -L\${SRCDIR}/build -lcore_engine_c -lstdc++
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
    fmt.Printf("core %s (abi %d)\\n",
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
}`
    },
    {
      id: "java", label: "Java", badge: "JNA", file: "Quickstart.java",
      code: `import com.sun.jna.Library;
import com.sun.jna.Native;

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
}`
    },
    {
      id: "dart", label: "Dart / Flutter", badge: "dart:ffi", file: "quickstart.dart",
      code: `import 'dart:ffi';
import 'dart:io' show Platform;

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

void main() {
  print('core \${versionString().toDartString()} (abi \${abiVersion()})');
  final sm = create();
  try {
    final idle = 'idle'.toNativeUtf8();
    addState(sm, 1, idle);
    calloc.free(idle);
  } finally {
    destroy(sm);
  }
}`
    },
    {
      id: "php", label: "PHP", badge: "FFI", file: "quickstart.php",
      code: `<?php
// Requires ext-ffi; CORE_ENGINE_BUILD_SHARED=ON
$ffi = FFI::cdef(<<<C
    unsigned int core_engine_abi_version(void);
    const char* core_engine_version_string(void);
    void* core_engine_state_machine_create(void);
    void core_engine_state_machine_destroy(void* sm);
    int core_engine_state_machine_add_state(void* sm, unsigned long long id, const char* name);
    int core_engine_state_machine_set_initial(void* sm, unsigned long long id);
    int core_engine_state_machine_add_transition(void* sm, unsigned long long from, unsigned long long to);
    int core_engine_state_machine_transition(void* sm, unsigned long long to);
    const char* core_engine_status_name(int status);
C, "./libcore_engine_c.so");

echo "core " . FFI::string($ffi->core_engine_version_string())
   . " (abi " . $ffi->core_engine_abi_version() . ")\\n";

$sm = $ffi->core_engine_state_machine_create();
try {
    foreach ([
        fn() => $ffi->core_engine_state_machine_add_state($sm, 1, "idle"),
        fn() => $ffi->core_engine_state_machine_add_state($sm, 2, "running"),
        fn() => $ffi->core_engine_state_machine_set_initial($sm, 1),
        fn() => $ffi->core_engine_state_machine_add_transition($sm, 1, 2),
        fn() => $ffi->core_engine_state_machine_transition($sm, 2),
    ] as $call) {
        if ($call() !== 0) {
            throw new RuntimeException(FFI::string($ffi->core_engine_status_name(1)));
        }
    }
    echo "transition OK\\n";
} finally {
    $ffi->core_engine_state_machine_destroy($sm);
}`
    }
  ],

  /* ---------------------------------------------------------------- Cookbook */
  cookbook: [
    {
      id: "build", group: "build", file: "terminal",
      code: `# {{code.cmt.preset}}
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure

# PowerShell (Windows): use ; instead of &&
# cmake --preset dev; cmake --build --preset dev; ctest --preset dev --output-on-failure`
    },
    {
      id: "shared", group: "build", file: "terminal",
      code: `# {{code.cmt.lib}}
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure`
    },
    {
      id: "cmake-consumer", group: "build", file: "CMakeLists.txt",
      code: `cmake_minimum_required(VERSION 3.20)
project(my_app LANGUAGES CXX)

find_package(core_engine CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE core::engine)

# For a pure C consumer of the ABI facade:
# add_executable(my_c_app main.c)
# set_target_properties(my_c_app PROPERTIES LINKER_LANGUAGE CXX)
# target_link_libraries(my_c_app PRIVATE core::engine_c)`
    },
    {
      id: "version", group: "foundation", file: "version.cpp",
      code: `#include "core/version.hpp"
#include "core/common/Result.hpp"
#include <iostream>

int main() {
  const auto v = core::version();
  std::cout << v.major << '.' << v.minor << '.' << v.patch << '\\n';              // "0.2.0"
  std::cout << CORE_ENGINE_VERSION_MAJOR << '.'
            << CORE_ENGINE_VERSION_MINOR << '.'
            << CORE_ENGINE_VERSION_PATCH << '\\n';
  static_assert(CORE_ENGINE_HAS_PUBLIC_API == 1);
}`
    },
    {
      id: "ids-clock", group: "foundation", file: "foundation.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;

  SequentialIdGenerator ids{100};
  Error err{};
  const auto task = make_id<TaskTag>(ids, err);
  const auto ev = make_id<EventTag>(ids, err);
  if (err.code != ErrorCode::None) return 1;
  std::cout << task.value << ' ' << ev.value << '\\n'; // strongly typed IDs

  ManualClock clock{};                 // {{code.cmt.deterministic}}
  clock.advance(std::chrono::milliseconds{250});
  std::cout << format_timestamp(clock.now()) << "\\n"; // decimal nanoseconds
}`
    },
    {
      id: "config", group: "foundation", file: "config.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;

  EngineConfiguration config{};
  config.execution_mode = ExecutionMode::Asynchronous;
  config.worker_count = 4;
  config.max_queue_capacity = 512;
  config.max_execution_time = std::chrono::milliseconds{2500}; // {{code.cmt.noTimeout}}
  config.log_level = LogLevel::Debug;

  if (const auto valid = validate(config); !valid.has_value()) {
    std::cerr << to_string(valid.error().code) << ": "
              << valid.error().message << '\\n';
    return 1;
  }
  LogLevel parsed{};
  if (parse_log_level("TRACE", parsed).has_value()) {
    std::cout << "level: " << to_string(parsed) << '\\n';
  }
}`
    },
    {
      id: "eventbus", group: "events", file: "eventbus.cpp",
      code: `#include "core/core.hpp"
#include <iostream>
#include <memory>
#include <string>

struct JobReady { std::string id; };

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("job.ready");
  if (!type.has_value()) return 1;

  ManualClock clock;
  SequentialIdGenerator ids;
  EventBus bus(clock, ids);

  auto handler = std::make_shared<TypedEventHandler<JobReady>>(
      type.value(), [](const JobReady& job) {
        std::cout << "start " << job.id << '\\n';
        return VoidResult::ok({});
      });
  if (!bus.registry().subscribe(type.value(), handler).has_value()) return 1;

  (void)bus.enqueue<JobReady>(type.value(), JobReady{"job-7"});
  const auto results = bus.flush();
  if (!results.has_value() || results.value().empty() || !results.value().front().ok()) {
    std::cerr << "dispatch failed\\n"; // {{code.cmt.fail}}
    return 1;
  }
}`
    },
    {
      id: "queues", group: "events", file: "queues.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core::queues;

  FifoQueue<int> fifo{4};   // {{code.cmt.capacity}}
  LifoQueue<int> lifo{};
  PriorityQueue<int> prio{};

  (void)fifo.enqueue(10); (void)fifo.enqueue(20);
  (void)lifo.enqueue(10); (void)lifo.enqueue(20);
  (void)prio.enqueue(10); (void)prio.enqueue(20);

  std::cout << "fifo " << fifo.dequeue().value() << '\\n'; // 10
  std::cout << "lifo " << lifo.dequeue().value() << '\\n'; // 20
  std::cout << "prio " << prio.dequeue().value() << '\\n';
}`
    },
    {
      id: "statemachine", group: "state", file: "state.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;
  using namespace core::states;

  SequentialIdGenerator ids;
  Error err{};
  const auto idle = make_id<StateTag>(ids, err);
  const auto running = make_id<StateTag>(ids, err);
  const auto done = make_id<StateTag>(ids, err);

  StateMachine sm;
  bool ready = false;
  sm.add_state(idle, "idle");
  sm.add_state(running, "running");
  sm.add_state(done, "done");
  sm.set_initial(idle);
  sm.add_transition(idle, running, [&] { return ready; }); // {{code.cmt.guard}}
  sm.add_transition(running, done, [] { return true; });

  if (!sm.transition(running).has_value()) {
    std::cout << "blocked by guard\\n";
  }
  ready = true;
  if (sm.transition(running).has_value() && sm.transition(done).has_value()) {
    std::cout << "current: " << sm.current().value().value << '\\n';
  }
  (void)sm.reset();
}`
    },
    {
      id: "resources", group: "state", file: "resources.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;
  using namespace core::resources;

  SequentialIdGenerator ids;
  Error err{};
  const auto gpu = make_id<ResourceTag>(ids, err);
  const auto cpu = make_id<ResourceTag>(ids, err);
  ResourceManager rm{ids};
  rm.add_resource(gpu, "gpu", 4);
  rm.add_resource(cpu, "cpu", 2);

  const auto r_gpu = rm.reserve(gpu, 2, "job-1"); // {{code.cmt.fail}}
  const auto r_cpu = rm.reserve(cpu, 1, "job-1");
  if (r_gpu.has_value() && r_cpu.has_value()) {
    std::cout << "gpu free: " << rm.available(gpu).value() << '\\n';
    std::cout << "cpu free: " << rm.available(cpu).value() << '\\n';
    (void)rm.release(r_gpu.value());
  }
  std::cout << "gpu after release: " << rm.available(gpu).value() << '\\n';
}`
    },
    {
      id: "decisions", group: "decide", file: "decisions.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;
  using namespace core::decisions;

  SequentialIdGenerator ids;
  Error err{};
  DecisionEngine engine{ids};

  engine.add_rule(Rule{
      make_id<DecisionTag>(ids, err), "vip", 100,
      [](const DecisionContext& ctx) {
        const auto val = ctx.facts.get("tier");
        return val.has_value() && *val == "vip";
      },
      "priority-lane", 90});
  engine.add_rule(Rule{
      make_id<DecisionTag>(ids, err), "default", 10,
      [](const DecisionContext&) { return true; },
      "standard-lane", 10});

  DecisionContext ctx;
  ctx.facts.set("tier", "vip");
  const auto decision = engine.decide(ctx, DecisionPolicy::HighestScore);
  if (decision.has_value()) {
    std::cout << decision.value().outcome << '\\n'; // priority-lane
  }
}`
    },
    {
      id: "scheduling", group: "decide", file: "scheduling.cpp",
      code: `#include "core/core.hpp"
#include <iostream>

int main() {
  using namespace core;
  using namespace core::scheduling;

  DependencyScheduler scheduler;
  const auto order = scheduler.schedule({
      ScheduledTask{TaskId{1}, 1, {}},
      ScheduledTask{TaskId{2}, 5, {TaskId{1}}},   // depends on task 1
      ScheduledTask{TaskId{3}, 2, {TaskId{1}}},
      ScheduledTask{TaskId{4}, 9, {TaskId{2}, TaskId{3}}},
  });
  if (!order.has_value()) {
    std::cerr << to_string(order.error().code) << '\\n';
    return 1;
  }
  for (const auto& id : order.value()) {
    std::cout << "run " << id.value << '\\n';
  }
}`
    },
    {
      id: "execution", group: "decide", file: "execution.cpp",
      code: `#include "core/core.hpp"
#include <any>
#include <iostream>

int main() {
  using namespace core;
  using namespace core::execution;

  ManualClock clock;
  SequentialIdGenerator ids;
  Executor executor(clock, ids);

  const auto submitted = executor.submit([]() -> Result<std::any> {
    return Result<std::any>::ok(std::any{42});
  });
  if (!submitted.has_value()) return 1;

  const auto record = executor.run_one(); // executes the lowest-id pending task
  if (record.has_value()) {
    std::cout << "status=" << static_cast<int>(record.value().status)
              << " result=" << std::any_cast<int>(record.value().result) << '\\n';
  }
}`
    },
    {
      id: "cabi-status", group: "cabi", file: "status.c",
      code: `#include "core_engine/core_engine.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  const core_engine_status_t st = CORE_ENGINE_INVALID_TRANSITION;
  printf("name: %s\\n", core_engine_status_name(st)); // {{code.cmt.status}}

  size_t needed = core_engine_status_message_copy(st, NULL, 0); // {{code.cmt.buffer}}
  char* msg = (char*)malloc(needed + 1);
  if (msg) {
    core_engine_status_message_copy(st, msg, needed + 1);
    printf("message: %s\\n", msg);
    free(msg);
  }

  char ts[32];
  size_t n = core_engine_format_timestamp_ns(1500000000LL, ts, sizeof ts);
  printf("timestamp (%zu chars): %s\\n", n, ts);
  return 0;
}`
    },
    {
      id: "cabi-clock-config", group: "cabi", file: "clock_config.c",
      code: `#include "core_engine/core_engine.h"
#include <stdio.h>

int main(void) {
  core_engine_manual_clock_t* clock = core_engine_manual_clock_create(0);
  core_engine_manual_clock_advance_ns(clock, 250000000LL); // +250 ms
  printf("now_ns: %lld\\n", (long long)core_engine_manual_clock_now_ns(clock));
  core_engine_manual_clock_destroy(clock);

  core_engine_config_t* cfg = core_engine_config_create();
  core_engine_config_set_execution_mode(cfg, CORE_ENGINE_EXEC_ASYNC);
  core_engine_config_set_worker_count(cfg, 4);
  core_engine_config_set_max_queue_capacity(cfg, 512);
  core_engine_config_set_log_level(cfg, CORE_ENGINE_LOG_DEBUG);
  core_engine_config_set_metrics_enabled(cfg, 1);
  core_engine_status_t st = core_engine_config_validate(cfg);
  printf("config: %s\\n", core_engine_status_name(st));
  core_engine_config_destroy(cfg);
  return st == CORE_ENGINE_OK ? 0 : 1;
}`
    }
  ],

  /* ---------------------------------------------------------------- C ABI status codes */
  statuses: [
    ["CORE_ENGINE_OK", 0, "Success", "Succès"],
    ["CORE_ENGINE_INVALID_ARGUMENT", 1, "Null pointer, invalid handle or out-of-range argument", "Pointeur nul, poignée invalide ou argument hors bornes"],
    ["CORE_ENGINE_NOT_FOUND", 2, "Requested entity does not exist", "L'entité demandée n'existe pas"],
    ["CORE_ENGINE_ALREADY_EXISTS", 3, "Entity with this identifier is already registered", "Une entité avec cet identifiant est déjà enregistrée"],
    ["CORE_ENGINE_INVALID_STATE", 4, "Operation not allowed in the current state", "Opération interdite dans l'état courant"],
    ["CORE_ENGINE_INVALID_TRANSITION", 5, "No transition, or guard rejected the transition", "Aucune transition, ou garde refusée"],
    ["CORE_ENGINE_RESOURCE_UNAVAILABLE", 6, "Capacity exhausted or queue full", "Capacité épuisée ou file pleine"],
    ["CORE_ENGINE_VALIDATION_FAILED", 7, "Input failed validation (e.g. empty name)", "Échec de validation (ex. nom vide)"],
    ["CORE_ENGINE_CONFIGURATION_ERROR", 8, "Invalid configuration combination", "Combinaison de configuration invalide"],
    ["CORE_ENGINE_CANCELLED", 9, "Operation was cancelled", "Opération annulée"],
    ["CORE_ENGINE_TIMEOUT", 10, "Deadline exceeded", "Délai dépassé"],
    ["CORE_ENGINE_EXECUTION_FAILED", 11, "Executable task failed", "Échec d'une tâche exécutée"],
    ["CORE_ENGINE_CONCURRENCY_ERROR", 12, "Synchronization or concurrency violation", "Violation de synchronisation ou de concurrence"],
    ["CORE_ENGINE_INTERNAL", 13, "Internal failure or allocation error", "Erreur interne ou d'allocation"]
  ],

  /* ---------------------------------------------------------------- C ABI functions */
  abiGroups: [
    {
      id: "version", en: "Version & ABI", fr: "Version & ABI",
      functions: [
        { sig: "uint32_t core_engine_abi_version(void)", en: "Returns CORE_ENGINE_C_ABI_VERSION (currently 1).", fr: "Retourne CORE_ENGINE_C_ABI_VERSION (actuellement 1)." },
        { sig: "uint32_t core_engine_version_major(void)", en: "Library major version.", fr: "Version majeure de la bibliothèque." },
        { sig: "uint32_t core_engine_version_minor(void)", en: "Library minor version.", fr: "Version mineure de la bibliothèque." },
        { sig: "uint32_t core_engine_version_patch(void)", en: "Library patch version.", fr: "Version de correctif de la bibliothèque." },
        { sig: "const char* core_engine_version_string(void)", en: "Static NUL-terminated version string, e.g. \"0.2.0\". Do not free.", fr: "Chaîne statique terminée par NUL, ex. « 0.2.0 ». Ne pas libérer." }
      ]
    },
    {
      id: "status", en: "Status helpers", fr: "Aides au statut",
      functions: [
        { sig: "const char* core_engine_status_name(core_engine_status_t status)", en: "Static symbolic name for a status code. Do not free.", fr: "Nom symbolique statique d'un code de statut. Ne pas libérer." },
        { sig: "size_t core_engine_status_message_copy(core_engine_status_t status, char* buf, size_t buf_size)", en: "Copies a human-readable message into buf; returns required length excluding NUL.", fr: "Copie un message lisible dans buf ; retourne la longueur requise hors NUL." }
      ]
    },
    {
      id: "ids", en: "Sequential ID generator", fr: "Générateur d'IDs séquentiels",
      functions: [
        { sig: "core_engine_ids_t* core_engine_ids_create(uint64_t start)", en: "Creates a generator starting after start; returns NULL on allocation failure.", fr: "Crée un générateur à partir de start ; NULL en cas d'échec d'allocation." },
        { sig: "core_engine_status_t core_engine_ids_next(core_engine_ids_t* ids, uint64_t* out_value)", en: "Writes the next non-zero ID into out_value.", fr: "Écrit l'ID non nul suivant dans out_value." },
        { sig: "void core_engine_ids_destroy(core_engine_ids_t* ids)", en: "Destroys the handle (NULL is allowed).", fr: "Détruit la poignée (NULL autorisé)." }
      ]
    },
    {
      id: "clock", en: "Manual clock (nanoseconds)", fr: "Horloge manuelle (nanosecondes)",
      functions: [
        { sig: "core_engine_manual_clock_t* core_engine_manual_clock_create(int64_t start_ns)", en: "Creates a deterministic clock at start_ns.", fr: "Crée une horloge déterministe à start_ns." },
        { sig: "int64_t core_engine_manual_clock_now_ns(core_engine_manual_clock_t* clock)", en: "Returns the current timestamp in nanoseconds.", fr: "Retourne l'horodatage courant en nanosecondes." },
        { sig: "core_engine_status_t core_engine_manual_clock_advance_ns(core_engine_manual_clock_t* clock, int64_t delta_ns)", en: "Advances time; negative deltas are ignored (INVALID_ARGUMENT or OK per implementation).", fr: "Fait avancer le temps ; les deltas négatifs sont ignorés." },
        { sig: "core_engine_status_t core_engine_manual_clock_set_ns(core_engine_manual_clock_t* clock, int64_t value_ns)", en: "Sets absolute time; never moves backwards.", fr: "Fixe le temps absolu ; ne recule jamais." },
        { sig: "void core_engine_manual_clock_destroy(core_engine_manual_clock_t* clock)", en: "Destroys the handle (NULL is allowed).", fr: "Détruit la poignée (NULL autorisé)." }
      ]
    },
    {
      id: "sm", en: "State machine", fr: "Machine à états",
      functions: [
        { sig: "core_engine_state_machine_t* core_engine_state_machine_create(void)", en: "Creates an empty state machine handle.", fr: "Crée une poignée de machine à états vide." },
        { sig: "core_engine_status_t core_engine_state_machine_add_state(core_engine_state_machine_t* sm, uint64_t state_id, const char* name)", en: "Registers a state; state_id must be non-zero and name non-empty.", fr: "Enregistre un état ; state_id non nul et nom non vide requis." },
        { sig: "core_engine_status_t core_engine_state_machine_set_initial(core_engine_state_machine_t* sm, uint64_t state_id)", en: "Sets the initial/current state to a registered state.", fr: "Définit l'état initial/courant parmi les états enregistrés." },
        { sig: "core_engine_status_t core_engine_state_machine_add_transition(core_engine_state_machine_t* sm, uint64_t from_state_id, uint64_t to_state_id)", en: "Adds a directed transition between registered states.", fr: "Ajoute une transition orientée entre états enregistrés." },
        { sig: "core_engine_status_t core_engine_state_machine_transition(core_engine_state_machine_t* sm, uint64_t to_state_id)", en: "Performs a legal transition; otherwise INVALID_TRANSITION.", fr: "Effectue une transition légale ; sinon INVALID_TRANSITION." },
        { sig: "core_engine_status_t core_engine_state_machine_current(const core_engine_state_machine_t* sm, uint64_t* out_state_id)", en: "Reads the current state ID.", fr: "Lit l'identifiant de l'état courant." },
        { sig: "core_engine_status_t core_engine_state_machine_reset(core_engine_state_machine_t* sm)", en: "Returns to the initial state.", fr: "Revient à l'état initial." },
        { sig: "void core_engine_state_machine_destroy(core_engine_state_machine_t* sm)", en: "Destroys the handle (NULL is allowed).", fr: "Détruit la poignée (NULL autorisé)." }
      ]
    },
    {
      id: "config", en: "Configuration & formatting", fr: "Configuration & formatage",
      functions: [
        { sig: "core_engine_config_t* core_engine_config_create(void)", en: "Creates a config with default values.", fr: "Crée une configuration avec valeurs par défaut." },
        { sig: "core_engine_status_t core_engine_config_set_execution_mode(core_engine_config_t*, core_engine_execution_mode_t)", en: "Sets synchronous or asynchronous execution mode.", fr: "Définit le mode d'exécution synchrone ou asynchrone." },
        { sig: "core_engine_status_t core_engine_config_set_worker_count(core_engine_config_t*, uint32_t)", en: "Sets worker count (must be non-zero).", fr: "Définit le nombre de travailleurs (non nul)." },
        { sig: "core_engine_status_t core_engine_config_set_max_queue_capacity(core_engine_config_t*, size_t)", en: "Sets maximum queue capacity.", fr: "Définit la capacité maximale de file." },
        { sig: "core_engine_status_t core_engine_config_set_max_execution_time_ms(core_engine_config_t*, int64_t)", en: "Sets timeout in ms (0 disables, negative is invalid).", fr: "Définit le délai en ms (0 = aucun, négatif invalide)." },
        { sig: "core_engine_status_t core_engine_config_set_log_level(core_engine_config_t*, core_engine_log_level_t)", en: "Sets the log level enum.", fr: "Définit le niveau de journalisation." },
        { sig: "core_engine_status_t core_engine_config_set_metrics_enabled(core_engine_config_t*, int)", en: "Enables (non-zero) or disables (0) metrics.", fr: "Active (non nul) ou désactive (0) les métriques." },
        { sig: "core_engine_status_t core_engine_config_validate(const core_engine_config_t*)", en: "Validates the full configuration via core::validate.", fr: "Valide la configuration complète via core::validate." },
        { sig: "void core_engine_config_destroy(core_engine_config_t*)", en: "Destroys the handle (NULL is allowed).", fr: "Détruit la poignée (NULL autorisé)." },
        { sig: "core_engine_status_t core_engine_log_level_parse(const char* text, core_engine_log_level_t* out_level)", en: "Case-insensitive parse of a log level name.", fr: "Analyse insensible à la casse d'un nom de niveau de log." },
        { sig: "size_t core_engine_format_timestamp_ns(int64_t ns, char* buf, size_t buf_size)", en: "Formats decimal nanoseconds into buf; returns length excluding NUL.", fr: "Formate les nanosecondes décimales dans buf ; retourne la longueur hors NUL." }
      ]
    }
  ],

  /* ---------------------------------------------------------------- CMake options */
  cmakeOptions: [
    ["CORE_ENGINE_BUILD_TESTS", "ON", "tests", "Unit, integration, concurrency, regression and C ABI tests"],
    ["CORE_ENGINE_BUILD_EXAMPLES", "ON", "examples", "Four small standalone usage samples"],
    ["CORE_ENGINE_BUILD_BENCHMARKS", "OFF", "benchmarks", "Reproducible performance scenarios"],
    ["CORE_ENGINE_BUILD_C_ABI", "ON", "interoperability/c", "Builds the stable C ABI facade core::engine_c"],
    ["CORE_ENGINE_BUILD_SHARED", "OFF", "static / shared", "OFF = static libraries (default); ON = shared libraries with CORE_ENGINE_API exports"]
  ],

  /* ---------------------------------------------------------------- Use cases (34) */
  useCases: [
    { en: "Elevator / lift dispatching", fr: "Dispatch d'ascenseurs", cat: "orchestration", modules: "States · Scheduling · Resources" },
    { en: "Smart queue / FIFO vision", fr: "File intelligente / vision FIFO", cat: "routing", modules: "Queues · Events" },
    { en: "Order processing pipeline", fr: "Chaîne de traitement de commandes", cat: "pipelines", modules: "States · Events · Resources" },
    { en: "Workflow / approval engine", fr: "Moteur de workflow / validation", cat: "orchestration", modules: "States · Decisions · Events" },
    { en: "Job scheduler", fr: "Ordonnanceur de tâches", cat: "orchestration", modules: "Scheduling · Execution · Queues" },
    { en: "Task orchestration (CI/build)", fr: "Orchestration de tâches (CI/build)", cat: "orchestration", modules: "Scheduling · Execution · Concurrency" },
    { en: "IoT device command routing", fr: "Routage de commandes IoT", cat: "routing", modules: "Events · States · Queues" },
    { en: "Telemetry ingestion pipeline", fr: "Ingestion de télémétrie", cat: "pipelines", modules: "Queues · Events · Monitoring" },
    { en: "Game loop action system", fr: "Système d'actions de boucle de jeu", cat: "simulation", modules: "Events · Clock · Resources" },
    { en: "Chat / message routing", fr: "Routage de messages / chat", cat: "routing", modules: "Queues · Events · Decisions" },
    { en: "Notification & alert fan-out", fr: "Diffusion de notifications et alertes", cat: "routing", modules: "Decisions · Queues · Execution" },
    { en: "Rate-limited request handling", fr: "Traitement de requêtes à débit limité", cat: "resources", modules: "Resources · Queues · Clock" },
    { en: "Resource booking", fr: "Réservation de ressources", cat: "resources", modules: "Resources · States" },
    { en: "Print / render farm dispatch", fr: "Dispatch de ferme d'impression / rendu", cat: "resources", modules: "Queues · Resources · Execution" },
    { en: "Media transcoding pipeline", fr: "Pipeline de transcodage média", cat: "pipelines", modules: "Scheduling · Execution · States" },
    { en: "ETL / data processing steps", fr: "Étapes ETL / traitement de données", cat: "pipelines", modules: "Scheduling · Execution · Monitoring" },
    { en: "Robotics command sequencing", fr: "Séquencement de commandes robotiques", cat: "simulation", modules: "States · Clock · Resources" },
    { en: "Traffic / light coordination", fr: "Coordination de feux / trafic", cat: "simulation", modules: "States · Clock · Scheduling" },
    { en: "Call-center / ticket routing", fr: "Routage d'appels / tickets", cat: "routing", modules: "Queues · Decisions" },
    { en: "Inventory reservation", fr: "Réservation de stock", cat: "resources", modules: "Resources · States" },
    { en: "Payment & retry workflows", fr: "Workflows de paiement et retry", cat: "orchestration", modules: "States · Clock · Decisions" },
    { en: "Simulation tick engine", fr: "Moteur de simulation à ticks", cat: "simulation", modules: "Clock · Events · Scheduling" },
    { en: "Rule-based recommendation service", fr: "Service de recommandation par règles", cat: "decisions", modules: "Decisions · Metadata" },
    { en: "Feature-flag / rollout decisioning", fr: "Décisions de feature flags / déploiement", cat: "decisions", modules: "Decisions · Constraints" },
    { en: "Document processing pipeline", fr: "Pipeline de traitement documentaire", cat: "pipelines", modules: "States · Queues · Events" },
    { en: "Backoffice batch processing", fr: "Traitement par lots backoffice", cat: "pipelines", modules: "Execution · Concurrency · Monitoring" },
    { en: "Booking & appointment system", fr: "Système de réservation / rendez-vous", cat: "resources", modules: "Resources · States · Clock" },
    { en: "Warehouse picking / dispatch", fr: "Préparation / expédition entrepôt", cat: "resources", modules: "Queues · Resources · Execution" },
    { en: "Smart home automation rules", fr: "Règles d'automatisation domotique", cat: "decisions", modules: "Events · Decisions · States" },
    { en: "Network packet / event lab", fr: "Laboratoire paquets / événements réseau", cat: "simulation", modules: "Events · Clock · Queues" },
    { en: "Fleet management assignment", fr: "Affectation de flotte", cat: "decisions", modules: "Decisions · Resources · Scheduling" },
    { en: "Customer-support triage & escalation", fr: "Triage et escalade support client", cat: "decisions", modules: "Decisions · Queues · States" },
    { en: "Access control / authorization", fr: "Contrôle d'accès / autorisation", cat: "decisions", modules: "Decisions · Constraints · Metadata" },
    { en: "Download / upload manager", fr: "Gestionnaire de téléchargements", cat: "orchestration", modules: "Queues · Execution · States" }
  ],

  /* ---------------------------------------------------------------- Documentation links */
  docs: [
    { en: "Public API & stability", fr: "API publique & stabilité", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/PUBLIC_API.md", text: "Public API surface, version macros, stability guarantees" },
    { en: "Architecture", fr: "Architecture", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/ARCHITECTURE.md", text: "Modules, data flow, concurrency, monitoring" },
    { en: "C ABI guide", fr: "Guide ABI C", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/C_ABI_GUIDE.md", text: "Opaque handles, status codes, buffers, linking" },
    { en: "Quick start", fr: "Démarrage rapide", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/QUICKSTART.md", text: "Multi-language quick start snippets" },
    { en: "Language bindings", fr: "Liaisons langages", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/LANGUAGE_BINDINGS.md", text: "Python, C#, Rust, Node, Go, Java, Dart, PHP" },
    { en: "Core concepts", fr: "Concepts fondamentaux", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/CORE_CONCEPTS.md", text: "Engine configuration, validation" },
    { en: "Event system", fr: "Système d'événements", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/EVENT_SYSTEM.md", text: "EventBus, dispatcher, registry, handlers" },
    { en: "Queue system", fr: "Système de files", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/QUEUE_SYSTEM.md", text: "FIFO, LIFO, priority queues" },
    { en: "State system", fr: "Système d'états", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/STATE_SYSTEM.md", text: "State machine, guarded transitions" },
    { en: "Resource system", fr: "Système de ressources", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/RESOURCE_SYSTEM.md", text: "Resource manager, reservations" },
    { en: "Decision engine", fr: "Moteur de décision", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/DECISION_ENGINE.md", text: "Rules, policies, arbitration" },
    { en: "Scheduling", fr: "Ordonnancement", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/SCHEDULING_SYSTEM.md", text: "FIFO, priority, dependency scheduling" },
    { en: "Execution engine", fr: "Moteur d'exécution", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/EXECUTION_ENGINE.md", text: "Executor, task lifecycle" },
    { en: "Concurrency", fr: "Concurrence", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/CONCURRENCY.md", text: "Thread pool, async executor" },
    { en: "Monitoring", fr: "Monitoring", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/MONITORING.md", text: "Logging, metrics, tracing" },
    { en: "Error handling", fr: "Gestion d'erreurs", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/ERROR_HANDLING.md", text: "Result, VoidResult, Error" },
    { en: "Benchmarks", fr: "Benchmarks", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/BENCHMARKS.md", text: "Micro-benchmark results and reproduction" },
    { en: "Support", fr: "Support", href: "https://github.com/akaletekoffilevis/core-engine/blob/main/docs/SUPPORT.md", text: "Support channels and policies" },
  ],

  /* ---------------------------------------------------------------- Changelog */
  changelog: [
    {
      version: "0.2.0", date: "2026-12-22",
      en: [
        "Extended the stable C ABI (v1): opaque handles for IDs, clock, state machine, config, status helpers, log-level parsing, timestamp formatting.",
        "Shared-library support (CORE_ENGINE_BUILD_SHARED=ON) with exported symbols and Windows runtime handling.",
        "GitHub Actions CI (Linux/macOS/Windows, static + shared), GitHub Pages docs deployment, release packaging workflow.",
        "Bilingual docs site: EN/FR, day/night theme, responsive Tailwind CDN, 10 quickstarts, cookbook, filterable ABI reference, 34 use cases, FAQ/glossary, search, copy buttons.",
        "Bilingual + multi-language docs: README.fr.md, QUICKSTART.md, C_ABI_GUIDE.md, LANGUAGE_BINDINGS.md, AGENTS.md.",
        "Pure-C static consumers now link the C++ runtime automatically via the installed CMake package config.",
      ],
      fr: [
        "Extension de l'ABI C stable (v1) : poignées opaques pour IDs, horloge, machine à états, config, aides de statut, analyse de niveau de log, formatage d'horodatage.",
        "Support des bibliothèques partagées (CORE_ENGINE_BUILD_SHARED=ON) avec symboles exportés et gestion du runtime Windows.",
        "CI GitHub Actions (Linux/macOS/Windows, statique + partagé), déploiement Pages, workflow de packaging.",
        "Site de docs bilingue : EN/FR, thème jour/nuit, responsive Tailwind CDN, 10 quickstarts, cookbook, référence ABI filtrable, 34 cas d'usage, FAQ/glossaire, recherche, copie.",
        "Docs bilingues et multi-langages : README.fr.md, QUICKSTART.md, C_ABI_GUIDE.md, LANGUAGE_BINDINGS.md, AGENTS.md.",
        "Les consommateurs C statiques lient désormais le runtime C++ automatiquement via le package CMake installé.",
      ],
    },
    {
      version: "0.1.0", date: "2026-12-22",
      en: [
        "C++20 core engine library with modular public headers.",
        "Foundation types, deterministic event system, FIFO/LIFO/priority queues, guarded state machine, resource manager, decision engine, scheduling, execution, concurrency, monitoring.",
        "Public API stabilization: version/feature macros, visibility macro, CMake package install/export, smoke tests.",
        "Stable C ABI facade (core::engine_c) with versioned ABI; no language bridges.",
      ],
      fr: [
        "Bibliothèque moteur C++20 avec en-têtes publics modulaires.",
        "Types fondamentaux, système d'événements déterministe, files FIFO/LIFO/priorité, machine à états gardée, gestionnaire de ressources, moteur de décision, ordonnancement, exécution, concurrence, monitoring.",
        "Stabilisation de l'API publique : macros de version/fonctionnalités, macro de visibilité, installation/export CMake, smoke tests.",
        "Façade ABI C stable (core::engine_c) avec ABI versionnée ; aucune passerelle de langage.",
      ],
    },
  ],
};
