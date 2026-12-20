# Event System (Phase 2)

The event module lives in `include/core/events/` with implementations in `src/events/`. It has no dependency on UI, database, network, client applications or business domains.

## Public types

- `EventType`: a non-empty string value with `EventType::make(std::string) -> Result<EventType>` and `EventType::Hash`. Applications define their own types; the core defines none.
- `EventOrigin`: `{EventSource::Internal | External, component}`; the component is non-empty and defaults to `"core"`.
- `Event`: ID, type, `Timestamp`, `Metadata`, origin and a type-erased payload. `payload_as<T>()` returns `nullptr` on a type mismatch; `payload_is<T>()` checks the type.
- `make_event<T>(type, clock, ids, payload, metadata, origin)`: builds an event with the injected clock and ID generator. Exhaustion of the generator is reported as `ErrorCode::Internal`.
- `IEventHandler`: `subscribed_type()` and `handle(const Event&) -> VoidResult`.
- `TypedEventHandler<T>`: checks the payload type and invokes a `std::function<VoidResult(const T&)>` callback. A mismatch is a handler failure with `ErrorCode::ValidationFailed`.
- `EventResult`: event ID, handled count, failure list and `ok()`. A dispatch with no failures is `ok` even when no handler was subscribed.
- `EventRegistry`: owns handlers as `std::shared_ptr<IEventHandler>`; identity is the raw pointer address. `subscribe` rejects null, type mismatch and duplicates; `unsubscribe` removes by pointer; subscription order is preserved.
- `EventDispatcher`: calls a snapshot of the handlers of the event type. Failures never stop later handlers; a handler exception becomes an `ErrorCode::Internal` failure. Nested dispatch returns `InvalidState`.
- `EventBus`: owns the registry, dispatcher and a pending FIFO. `enqueue` rejects duplicate IDs, `dispatch_one` pops one event, `flush` dispatches the count present at entry. Events enqueued by a handler during a flush stay pending for the next flush. Nested `dispatch_one`/`flush` returns `InvalidState`.

## Determinism and scope

All time and IDs are injected through `IClock` and `IIdGenerator`; `ManualClock` and `SequentialIdGenerator` give repeatable runs. Dispatch is synchronous and single-threaded. Async execution is Phase 9; queue policies are Phase 3; monitoring is Phase 10.

## Example

See `examples/basic-events/main.cpp` and `tests/integration/event_flow.cpp`.
