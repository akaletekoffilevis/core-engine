# Foundation (Phase 1) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Provide the reusable foundation types for every later module: error/result handling, typed identifiers, engine configuration with validation, an injectable clock, and common metadata/constraint types.

**Architecture:** Header-only public contracts live under `include/core/common/` and `include/core/configuration/` (`core::` namespace). Internal implementations live under `src/infrastructure/` and stay out of the public headers. No module depends on an application, UI, database, network, or external service.

**Tech Stack:** C++20, CMake, standard library only; MSVC/GCC/Clang; CTest smoke executable (GoogleTest integration deferred).

**Spec:** the initial CORE ENGINE cahier des charges provided by the user (summary: `README.md`, full text to be stored in `docs/REQUIREMENTS.md`).

## Global Constraints

- C++20, CMake, GCC / Clang / MSVC.
- Standard library preferred; no mandatory external dependency in the core.
- Core domain independent from UI, database, network and client applications.
- Public API separate from implementation; no internal details in public headers.
- Windows, Linux and macOS portability; no OS-specific code in the core.
- Deterministic mode must be available for tests.
- Errors must be identifiable and exploitable by client applications.
- No business-specific code (Elevator, Smart FIFO Vision, etc.) in the core.

## Review Focus

- Invalid configuration values (worker count 0, zero queue capacity, infinite max execution time, invalid logging level string) must fail validation with a precise error code instead of being silently accepted — pinned by `configuration_validation_returns_precise_errors`.
- Identifier collisions or invalid/empty identifiers must be detectable; the generator must not produce zero or duplicate IDs — pinned by `identifier_generator_never_reuses_ids`.
- Result<T> must not allow accessing a value after an error or success check must be explicit — pinned by `result_exposes_value_only_on_success`.
- A manual/injected clock must advance monotonically and be shared consistently; no hidden wall-clock dependency in deterministic tests — pinned by `manual_clock_deterministic_and_monotonic`.
- Metadata/constraints with duplicate keys or empty keys must not corrupt decision context — pinned by `metadata_rejects_empty_and_duplicate_keys`.

---

### Task 1: Error model and Result<T>

**Files:**
- Create: `include/core/common/Error.hpp`
- Create: `include/core/common/Result.hpp`
- Create: `tests/unit/foundation_errors.cpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `include/core/core.hpp`

**Interfaces:**
- Consumes: nothing.
- Produces:
  - `enum class core::ErrorCode : int { None, InvalidArgument, NotFound, AlreadyExists, InvalidState, InvalidTransition, ResourceUnavailable, ValidationFailed, ConfigurationError, Cancelled, Timeout, ExecutionFailed, ConcurrencyError, Internal }`
  - `struct core::Error { ErrorCode code; std::string message; std::string detail; }`
  - `constexpr bool core::is_error(ErrorCode) noexcept`
  - `core::Error core::make_error(ErrorCode, std::string message, std::string detail = {})`
  - `template <typename T> class core::Result` with `static Result ok(T)`, `static Result fail(Error)`, `bool has_value()`, `explicit operator bool()`, `const T& value() const`, `T& value()`, `const Error& error() const`; accessing `value()` on failure and `error()` on success terminates with a clear message.
  - `core::VoidResult` alias for `Result<std::monostate>`.

- [ ] **Step 1: Write failing tests**

```cpp
#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include <cassert>
#include <string>

int main() {
  using namespace core;
  auto bad = make_error(ErrorCode::InvalidArgument, "capacity must be > 0", "queue=orders");
  assert(is_error(bad.code));
  assert(bad.code == ErrorCode::InvalidArgument);
  assert(bad.message == "capacity must be > 0");
  assert(bad.detail == "queue=orders");

  auto ok = Result<int>::ok(42);
  assert(ok.has_value());
  assert(static_cast<bool>(ok));
  assert(ok.value() == 42);

  auto fail = Result<int>::fail(bad);
  assert(!fail.has_value());
  assert(!static_cast<bool>(fail));
  assert(fail.error().code == ErrorCode::InvalidArgument);
}
```

- [ ] **Step 2: Verify the tests cannot compile yet**

Run: `cmake --build --preset dev --target core_engine_unit_foundation_errors`
Expected: FAIL (missing headers / target).

- [ ] **Step 3: Implement the error model in `include/core/common/Error.hpp`**

Define `ErrorCode`, `Error`, `is_error`, and `make_error`. Keep helpers `inline`/`constexpr` since no .cpp is required.

- [ ] **Step 4: Implement `Result<T>` in `include/core/common/Result.hpp`**

Use `std::variant<T, Error>` (or equivalent storage without dynamic allocation when possible). Include `core/common/Error.hpp`. Define `VoidResult = Result<std::monostate>`.

- [ ] **Step 5: Wire the test target and umbrella header**

Add to `tests/CMakeLists.txt` a `core_engine_unit_foundation_errors` executable linked to `core::engine`; register with CTest. Add both headers to `include/core/core.hpp` (umbrella only; no using-directives).

- [ ] **Step 6: Verify**

Run: `cmake --preset dev && cmake --build --preset dev && ctest --preset dev --output-on-failure`
Expected: all tests pass including `foundation_errors`.

- [ ] **Step 7: Commit**

```sh
git add include/core/common/Error.hpp include/core/common/Result.hpp include/core/core.hpp tests/CMakeLists.txt tests/unit/foundation_errors.cpp
git commit -m "feat(foundation): add error model and Result"
```

---

### Task 2: Typed identifiers and ID generator

**Files:**
- Create: `include/core/common/Identifier.hpp`
- Create: `src/infrastructure/IdentifierGenerator.cpp`
- Create: `tests/unit/foundation_identifier.cpp`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `core::Error`, `core::Result<T>` from Task 1.
- Produces:
  - `template <typename Tag> struct core::Identifier { using value_type = std::uint64_t; value_type value{}; friend bool operator==(Identifier, Identifier) = default; explicit operator bool() const noexcept; }`
  - `template <typename Tag> struct core::IdentifierHash`
  - `struct core::EventTag; struct core::TaskTag; struct core::ResourceTag; struct core::DecisionTag;` (tag-only forward declarations)
  - `using core::EventId = Identifier<EventTag>;` etc.
  - `class core::IIdGenerator { public: virtual ~IIdGenerator() = default; virtual std::uint64_t next() = 0; };`
  - `class core::SequentialIdGenerator final : public IIdGenerator` with `explicit SequentialIdGenerator(std::uint64_t start = 1)`, `std::uint64_t next() override`; never returns 0, wraps at `std::numeric_limits<std::uint64_t>::max()` by returning an error through a separate `Result` adapter (see below).
  - `template <typename Tag> core::Identifier<Tag> make_id(IIdGenerator&, core::Error&)` helper that records `ErrorCode::Internal` if the generator returns 0.
  - Free function `std::string core::to_string(Identifier auto)` for logging (non-throwing formatting).

- [ ] **Step 1: Write failing tests**

```cpp
#include "core/common/Identifier.hpp"
#include <cassert>
#include <unordered_set>

int main() {
  using namespace core;
  SequentialIdGenerator gen(1);
  std::unordered_set<std::uint64_t> seen;
  Error err{};
  for (int i = 0; i < 1000; ++i) {
    auto id = make_id<TaskTag>(gen, err);
    assert(static_cast<bool>(id));
    assert(seen.insert(id.value).second);
  }
  assert(err.code == ErrorCode::None);

  Identifier<TaskTag> zero{};
  assert(!static_cast<bool>(zero));
  assert(to_string(zero) == "0");
}
```

- [ ] **Step 2: Verify the test target fails to build**

- [ ] **Step 3: Implement `Identifier.hpp` and `SequentialIdGenerator.cpp`**

`SequentialIdGenerator::next()` starts at `start` (default 1), increments before next call, and returns 0 on overflow only; `make_id<Tag>` maps that to `ErrorCode::Internal`.

- [ ] **Step 4: Wire target; build and run tests**

- [ ] **Step 5: Commit**

---

### Task 3: Injectable clock and timestamps

**Files:**
- Create: `include/core/common/Clock.hpp`
- Create: `src/infrastructure/Clock.cpp`
- Create: `tests/unit/foundation_clock.cpp`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: nothing beyond the standard library.
- Produces:
  - `using core::Timestamp = std::chrono::nanoseconds;`
  - `class core::IClock { public: virtual ~IClock() = default; virtual Timestamp now() = 0; };`
  - `class core::SystemClock final : public IClock` (uses `std::chrono::steady_clock`).
  - `class core::ManualClock final : public IClock` with `explicit ManualClock(Timestamp start = Timestamp{0})`, `Timestamp now() override`, `void advance(Timestamp delta)`, `void set(Timestamp value)`; `now()` never decreases; `advance` with negative delta is a no-op.
  - `std::string core::format_timestamp(Timestamp)` producing an ISO-like UTC string only if implemented with `std::chrono` civil calendar; otherwise a decimal nanoseconds string. Document the choice in a header comment.

- [ ] **Step 1:** Write tests for monotonic `ManualClock`, negative-advance no-op, and exact equality after `set`.
- [ ] **Step 2:** Verify failure.
- [ ] **Step 3:** Implement header + `Clock.cpp`.
- [ ] **Step 4:** Wire target, build, run CTest.
- [ ] **Step 5:** Commit.

---

### Task 4: Configuration with validation

**Files:**
- Create: `include/core/configuration/EngineConfiguration.hpp`
- Create: `src/configuration/EngineConfiguration.cpp` (create `src/configuration/` directory)
- Create: `tests/unit/foundation_configuration.cpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `include/core/core.hpp`

**Interfaces:**
- Consumes: `core::Error`, `core::ErrorCode`, `core::Result<T>`.
- Produces:
  - `enum class core::ExecutionMode { Synchronous, Asynchronous };`
  - `enum class core::LogLevel { Off, Error, Warning, Info, Debug, Trace };`
  - `struct core::EngineConfiguration { ExecutionMode execution_mode = ExecutionMode::Synchronous; std::uint32_t worker_count = 1; std::size_t max_queue_capacity = 1024; std::chrono::milliseconds max_execution_time{0}; LogLevel log_level = LogLevel::Info; bool metrics_enabled = true; };`
  - `core::Result<EngineConfiguration> core::validate(const EngineConfiguration&)`; rules: `worker_count == 0` → `ConfigurationError`; `max_queue_capacity == 0` → `ConfigurationError`; `max_execution_time < 0` → `ConfigurationError`; in `Synchronous` mode, `worker_count != 1` → `ConfigurationError` with detail `"synchronous mode requires exactly one worker"`.
  - `core::Result<void>`-equivalent `VoidResult core::parse_log_level(std::string_view, LogLevel&)` accepting case-insensitive `off|error|warning|info|debug|trace` (used by future external config).
  - Free function `std::string_view core::to_string(LogLevel)`.

- [ ] **Step 1:** Write tests for all validation failure codes and one valid config round-trip, plus case-insensitive log-level parsing and rejection of an unknown level.
- [ ] **Step 2:** Verify failure.
- [ ] **Step 3:** Implement configuration struct and validation functions.
- [ ] **Step 4:** Wire target, build, run CTest.
- [ ] **Step 5:** Commit.

---

### Task 5: Metadata and constraints

**Files:**
- Create: `include/core/common/Metadata.hpp`
- Create: `include/core/common/Constraint.hpp`
- Create: `tests/unit/foundation_metadata.cpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `include/core/core.hpp`

**Interfaces:**
- Consumes: `core::Error`, `core::ErrorCode`, `core::Result<T>`.
- Produces:
  - `class core::Metadata` with `VoidResult set(std::string key, std::string value)`, `std::optional<std::string_view> get(std::string_view key) const noexcept`, `bool contains(std::string_view key) const noexcept`, `std::size_t size() const noexcept`, `void clear() noexcept`; `set` rejects empty keys with `ErrorCode::ValidationFailed` and duplicate keys with `ErrorCode::AlreadyExists` (case-sensitive).
  - `struct core::Constraint { std::string key; std::string value; };` and `class core::ConstraintSet` with `VoidResult add(Constraint)`, `bool satisfied_by(const Metadata&) const noexcept`; a constraint is satisfied when the metadata has the same key and value.
  - Comparison helpers are `noexcept` where possible.

- [ ] **Step 1:** Write tests covering empty key, duplicate key, missing key lookup, and one satisfied + one unsatisfied constraint.
- [ ] **Step 2:** Verify failure.
- [ ] **Step 3:** Implement both headers (header-only is fine).
- [ ] **Step 4:** Wire target, build, run CTest.
- [ ] **Step 5:** Commit.

---

### Task 6: Documentation and final verification

**Files:**
- Create: `docs/CORE_CONCEPTS.md`
- Create: `docs/ERROR_HANDLING.md`
- Modify: `docs/ROADMAP.md`

**Interfaces:** Consumes all previous tasks.

- [ ] **Step 1:** Write short docs describing Error/Result, ID tags, clock injection, configuration rules and metadata semantics; mark Phase 1 complete in the roadmap.
- [ ] **Step 2:** Run full verification: `cmake --preset dev && cmake --build --preset dev && ctest --preset dev --output-on-failure`.
- [ ] **Step 3:** Run examples to ensure independent executables still start: `./build/dev/examples/Debug/example_basic_events.exe` (adapt path per platform).
- [ ] **Step 4:** Commit docs and roadmap update.

## Self-review notes

- Spec coverage: FR-001..FR-016 are not all in Phase 1; foundation directly supports FR-015 (documented native API), FR-010 (errors), FR-011 (metrics flag in config), FR-013 (extension points via interfaces) and FR-016 (ABI planning via opaque IDs / no C++ exceptions crossing future C boundary).
- Determinism: manual clock and synchronous default address the spec's deterministic test requirement.
- Dependencies: none added.
- Portability: only standard C++20; MSVC build already verified for the scaffold.
- The plan intentionally avoids plugin loading, parallelism and external config files; those belong to later phases.
