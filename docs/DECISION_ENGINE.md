# Decision Engine (Phase 6)

The decision module lives in `include/core/decisions/`. It is header-only and has no dependency on events, queues, states, resources, scheduling, execution, monitoring, UI, database or transport.

## Public types

- `DecisionId`: typed identifier (`Identifier<DecisionTag>`).
- `DecisionContext`: `{ Metadata facts; }`.
- `Decision`: `{ DecisionId id; std::string outcome; int score; std::string reason; DecisionId matched_rule; }`.
- `Rule`: `{ DecisionId id; std::string name; int priority; std::function<bool(const DecisionContext&)> condition; std::string outcome; int score; }`.
- `DecisionPolicy`: `FirstMatch` or `HighestScore`.
- `DecisionEngine`: owns rules and arbitrates.

## Semantics

- `add_rule` rejects zero ID (`InvalidArgument`), empty name (`ValidationFailed`) and duplicate ID (`AlreadyExists`).
- `remove_rule` returns `NotFound` for unknown ID.
- `decide(ctx, policy)` returns `NotFound` when no rule matches. `FirstMatch` picks the highest priority (then registration order); `HighestScore` picks the highest score (tie-break by priority then registration order). A throwing condition is treated as non-match.
- `Decision::reason` is set to the matched rule's name. A null condition is treated as always-true.
- `decide_all(ctx)` returns all matching decisions in priority/registration order.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API.

## Example

See `tests/integration/decision_policy.cpp`.
