#include "core/core.hpp"

#include <iostream>
#include <memory>
#include <string>

namespace {

struct OrderCreated {
  std::string id;
};

} // namespace

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("order.created");
  if (!type.has_value()) {
    std::cerr << "invalid event type: " << to_string(type.error().code) << '\n';
    return 1;
  }

  ManualClock clock;
  SequentialIdGenerator ids;
  EventBus bus{clock, ids};

  auto handler = std::make_shared<TypedEventHandler<OrderCreated>>(
      type.value(), [](const OrderCreated& order) {
        std::cout << "handled order: " << order.id << '\n';
        return VoidResult::ok({});
      });
  const auto subscribed = bus.registry().subscribe(type.value(), handler);
  if (!subscribed.has_value()) {
    std::cerr << "subscribe failed: " << to_string(subscribed.error().code) << '\n';
    return 1;
  }

  const auto enqueued = bus.enqueue<OrderCreated>(type.value(), OrderCreated{"order-42"});
  if (!enqueued.has_value()) {
    std::cerr << "enqueue failed: " << to_string(enqueued.error().code) << '\n';
    return 1;
  }

  const auto results = bus.flush();
  if (!results.has_value() || results.value().empty() || !results.value().front().ok()) {
    std::cerr << "dispatch failed\n";
    return 1;
  }

  std::cout << "events handled: " << results.value().size() << '\n';
  return 0;
}
