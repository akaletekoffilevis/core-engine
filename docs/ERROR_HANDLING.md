# Error handling

The core reports expected failures through values, not exceptions.

## Error and ErrorCode

`ErrorCode` is a stable enum covering validation, lookup, state, resource, configuration, cancellation, timeout, execution, concurrency and internal errors. `Error` carries the code, a message for humans and an optional detail (e.g. the offending key). `is_error` tells whether a code represents a failure.

## Result<T>

`Result<T>` holds either a `T` or an `Error`. Use `has_value()` / `operator bool()` before reading `value()`; reading the wrong side terminates with a clear message because it is a programming error. `VoidResult` is the alias for operations that return no value.

## Rule for future modules

- Invalid input, missing resources and rejected transitions return a `Result`.
- Unexpected C++ exceptions must be caught at module boundaries and translated to `ErrorCode::Internal` (or a more specific code) before crossing the public API.
- The future C ABI must never let C++ exceptions cross it; opaque handles and versioned status structs will carry these results.
