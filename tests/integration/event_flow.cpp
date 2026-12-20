#include "core/core.hpp"

#include <cassert>
#include <memory>
#include <string>
#include <vector>

namespace {

struct OrderCreated {
  std::string id;
};

} // namespace

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("order.created").value();
  ManualClock clock{Timestamp{1000}};
  SequentialIdGenerator ids{100};
  EventBus bus{clock, ids};

  std::vector<std::string> seen;
  auto handler = std::make_shared<TypedEventHandler<OrderCreated>>(
      type, [&](const OrderCreated& order) {
        seen.push_back(order.id);
        return VoidResult::ok({});
      });
  assert(bus.registry().subscribe(type, handler).has_value());

  const auto first = bus.enqueue<OrderCreated>(type, OrderCreated{"A"});
  const auto second = bus.enqueue<OrderCreated>(type, OrderCreated{"B"});
  assert(first.has_value());
  assert(second.has_value());
  assert(bus.pending_count() == 2);

  const auto results = bus.flush();
  assert(results.has_value());
  assert(results.value().size() == 2);
  assert(results.value()[0].event_id() == first.value());
  assert(results.value()[1].event_id() == second.value());
  assert(results.value()[0].ok());
  assert(results.value()[1].ok());
  assert(results.value()[0].handled_count() == 1);
  assert((seen == std::vector<std::string>{"A", "B"}));
  assert(bus.pending_count() == 0);
}
