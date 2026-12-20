#include "core/events/EventHandler.hpp"
#include "core/events/EventRegistry.hpp"
#include "core/events/EventType.hpp"

#include <cassert>
#include <memory>
#include <string>

namespace {

struct Note {
  std::string text;
};

core::VoidResult accept(const Note&) {
  return core::VoidResult::ok({});
}

} // namespace

int main() {
  using namespace core;
  using namespace core::events;

  const auto ping = EventType::make("ping").value();
  const auto pong = EventType::make("pong").value();

  auto first = std::make_shared<TypedEventHandler<Note>>(ping, accept);
  auto second = std::make_shared<TypedEventHandler<Note>>(ping, accept);
  auto mismatched = std::make_shared<TypedEventHandler<Note>>(pong, accept);

  EventRegistry registry;
  assert(registry.handler_count(ping) == 0);
  assert(registry.subscribe(ping, nullptr).error().code == ErrorCode::InvalidArgument);
  assert(registry.subscribe(ping, mismatched).error().code == ErrorCode::ValidationFailed);

  assert(registry.subscribe(ping, first).has_value());
  assert(registry.subscribe(ping, second).has_value());
  assert(registry.handler_count(ping) == 2);

  const auto handlers = registry.handlers_for(ping);
  assert(handlers.size() == 2);
  assert(handlers[0].get() == first.get());
  assert(handlers[1].get() == second.get());

  assert(registry.subscribe(ping, first).error().code == ErrorCode::AlreadyExists);
  assert(registry.handler_count(ping) == 2);

  assert(registry.unsubscribe(first.get()).has_value());
  assert(registry.handler_count(ping) == 1);
  assert(registry.handlers_for(ping)[0].get() == second.get());
  assert(registry.unsubscribe(first.get()).error().code == ErrorCode::NotFound);

  registry.clear();
  assert(registry.handler_count(ping) == 0);
}
