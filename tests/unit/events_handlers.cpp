#include "core/events/Event.hpp"
#include "core/events/EventHandler.hpp"
#include "core/events/EventResult.hpp"

#include <cassert>
#include <string>

struct Ping {
  int value;
};

int main() {
  using namespace core;
  using namespace core::events;

  auto type = EventType::make("ping").value();
  ManualClock clock;
  SequentialIdGenerator ids;
  auto event = make_event<Ping>(type, clock, ids, Ping{42}).value();

  bool called = false;
  TypedEventHandler<Ping> handler{type, [&](const Ping& p) {
    called = (p.value == 42);
    return VoidResult::ok({});
  }};
  assert(handler.subscribed_type() == type);
  assert(handler.handle(event).has_value());
  assert(called);

  TypedEventHandler<int> wrong{type, [](int) { return VoidResult::ok({}); }};
  auto mismatch = wrong.handle(event);
  assert(!mismatch.has_value());
  assert(mismatch.error().code == ErrorCode::ValidationFailed);

  TypedEventHandler<Ping> empty_handler{type, {}};
  const auto empty_result = empty_handler.handle(event);
  assert(!empty_result.has_value());
  assert(empty_result.error().code == ErrorCode::InvalidArgument);

  auto ok_result = EventResult::make(EventId{9}, 1);
  assert(ok_result.ok());
  assert(ok_result.handled_count() == 1);
  assert(ok_result.failed_count() == 0);

  auto failed = EventResult::make(EventId{9}, 1,
                                  {make_error(ErrorCode::ExecutionFailed, "boom")});
  assert(!failed.ok());
  assert(failed.failed_count() == 1);
  assert(failed.failures().front().code == ErrorCode::ExecutionFailed);
}
