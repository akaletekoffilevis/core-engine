# Core concepts (Phase 1 foundation)

These types are shared by every later module. They live in `include/core/common/` and `include/core/configuration/`.

## Identifiers

Identifiers are strongly typed through an empty tag: `Identifier<TaskTag>` and `Identifier<EventTag>` are different types even though both hold a `std::uint64_t`. Zero means "invalid". `SequentialIdGenerator` produces non-zero, non-repeating values; `make_id<Tag>` records an `ErrorCode::Internal` if the generator is exhausted.

## Clocks and timestamps

`Timestamp` is `std::chrono::nanoseconds`. `IClock` allows modules to receive time instead of reading the wall clock. `SystemClock` uses `steady_clock`; `ManualClock` is deterministic and monotonic (`set` never moves backwards, negative `advance` is ignored). `format_timestamp` emits decimal nanoseconds to avoid time-zone dependencies.

## Configuration

`EngineConfiguration` defaults to synchronous mode with one worker, capacity 1024, info logging and metrics enabled. A `max_execution_time` of zero means no timeout; negative values are invalid. `validate` returns a precise `ConfigurationError` with a message/detail. `parse_log_level` is case-insensitive and used by future external configuration loaders.

## Metadata and constraints

`Metadata` is a case-sensitive string map with explicit validation: empty keys fail with `ValidationFailed`, duplicate keys with `AlreadyExists`. `ConstraintSet::satisfied_by` checks that all configured key/value pairs exist with exactly those values in the metadata.
