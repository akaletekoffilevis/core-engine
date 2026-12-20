#include "core/events/Event.hpp"
#include "core/events/EventBus.hpp"
#include "core/events/EventHandler.hpp"
#include "core/events/EventType.hpp"

#include <cassert>
#include <memory>
#include <utility>
#include <vector>

namespace {

struct Pulse {
  int value;
};

} // namespace

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("pulse").value();
  ManualClock clock;
  SequentialIdGenerator ids;
  EventBus bus{clock, ids};

  const auto first = make_event<Pulse>(type, clock, ids, Pulse{1}).value();
  assert(bus.enqueue(first).has_value());
  const auto duplicate = bus.enqueue(first);
  assert(!duplicate.has_value());
  assert(duplicate.error().code == ErrorCode::AlreadyExists);
  assert(bus.pending_count() == 1);

  const auto one = bus.dispatch_one();
  assert(one.has_value());
  assert(one.value().event_id() == first.id());
  assert(bus.pending_count() == 0);
  assert(bus.dispatch_one().error().code == ErrorCode::NotFound);

  std::vector<int> order;
  auto handler = std::make_shared<TypedEventHandler<Pulse>>(type, [&](const Pulse& pulse) {
    order.push_back(pulse.value);
    return VoidResult::ok({});
  });
  assert(bus.registry().subscribe(type, handler).has_value());

  const auto id1 = bus.enqueue<Pulse>(type, Pulse{10});
  const auto id2 = bus.enqueue<Pulse>(type, Pulse{20});
  assert(id1.has_value());
  assert(id2.has_value());
  const auto flushed = bus.flush();
  assert(flushed.has_value());
  assert(flushed.value().size() == 2);
  assert(flushed.value()[0].event_id() == id1.value());
  assert(flushed.value()[1].event_id() == id2.value());
  assert((order == std::vector<int>{10, 20}));
  assert(bus.pending_count() == 0);
  assert(bus.flush().value().empty());

  EventBus bus2{clock, ids};
  auto enqueuer = std::make_shared<TypedEventHandler<Pulse>>(
      type, [&](const Pulse& pulse) {
        if (pulse.value == 1) {
          const auto added = bus2.enqueue<Pulse>(type, Pulse{2});
          assert(added.has_value());
        }
        return VoidResult::ok({});
      });
  assert(bus2.registry().subscribe(type, enqueuer).has_value());
  assert(bus2.enqueue<Pulse>(type, Pulse{1}).has_value());
  assert(bus2.flush().value().size() == 1);
  assert(bus2.pending_count() == 1);
  assert(bus2.flush().value().size() == 1);
  assert(bus2.pending_count() == 0);

  EventBus bus3{clock, ids};
  ErrorCode nested_one{ErrorCode::None};
  ErrorCode nested_flush{ErrorCode::None};
  auto nested = std::make_shared<TypedEventHandler<Pulse>>(
      type, [&](const Pulse&) {
        const auto attempted_one = bus3.dispatch_one();
        nested_one = attempted_one.has_value() ? ErrorCode::None : attempted_one.error().code;
        const auto attempted_flush = bus3.flush();
        nested_flush = attempted_flush.has_value() ? ErrorCode::None : attempted_flush.error().code;
        return VoidResult::ok({});
      });
  assert(bus3.registry().subscribe(type, nested).has_value());
  assert(bus3.enqueue<Pulse>(type, Pulse{7}).has_value());
  const auto nested_result = bus3.flush();
  assert(nested_result.has_value());
  assert(nested_result.value().size() == 1);
  assert(nested_one == ErrorCode::InvalidState);
  assert(nested_flush == ErrorCode::InvalidState);
  assert(bus3.pending_count() == 0);
}
