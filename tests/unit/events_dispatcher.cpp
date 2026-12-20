#include "core/events/Event.hpp"
#include "core/events/EventDispatcher.hpp"
#include "core/events/EventHandler.hpp"
#include "core/events/EventRegistry.hpp"

#include <cassert>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {

struct Pulse {
  int value;
};

class NestedHandler final : public core::events::IEventHandler {
 public:
  NestedHandler(core::events::EventType type, core::events::EventDispatcher& dispatcher)
      : type_{std::move(type)}, dispatcher_{dispatcher} {}

  [[nodiscard]] core::events::EventType subscribed_type() const noexcept override {
    return type_;
  }

  [[nodiscard]] core::VoidResult handle(const core::events::Event& event) override {
    const auto nested = dispatcher_.dispatch(event);
    if (!nested.has_value()) {
      nested_code = nested.error().code;
    }
    return core::VoidResult::fail(
        core::make_error(core::ErrorCode::ExecutionFailed, "outer handler failed"));
  }

  core::ErrorCode nested_code{core::ErrorCode::None};

 private:
  core::events::EventType type_;
  core::events::EventDispatcher& dispatcher_;
};

} // namespace

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("pulse").value();
  ManualClock clock;
  SequentialIdGenerator ids;
  const auto event = make_event<Pulse>(type, clock, ids, Pulse{1}).value();

  EventRegistry empty_registry;
  EventDispatcher empty_dispatcher{empty_registry};
  const auto no_handlers = empty_dispatcher.dispatch(event);
  assert(no_handlers.has_value());
  assert(no_handlers.value().ok());
  assert(no_handlers.value().handled_count() == 0);
  assert(no_handlers.value().failed_count() == 0);

  EventRegistry registry;
  bool second_called = false;
  auto failing = std::make_shared<TypedEventHandler<Pulse>>(
      type, [](const Pulse&) {
        return VoidResult::fail(make_error(ErrorCode::ExecutionFailed, "boom"));
      });
  auto succeeding = std::make_shared<TypedEventHandler<Pulse>>(
      type, [&](const Pulse&) {
        second_called = true;
        return VoidResult::ok({});
      });
  assert(registry.subscribe(type, failing).has_value());
  assert(registry.subscribe(type, succeeding).has_value());

  EventDispatcher dispatcher{registry};
  const auto result = dispatcher.dispatch(event);
  assert(result.has_value());
  assert(!result.value().ok());
  assert(result.value().handled_count() == 1);
  assert(result.value().failed_count() == 1);
  assert(result.value().failures().front().code == ErrorCode::ExecutionFailed);
  assert(second_called);

  EventRegistry nested_registry;
  EventDispatcher nested_dispatcher{nested_registry};
  auto nested_handler = std::make_shared<NestedHandler>(type, nested_dispatcher);
  assert(nested_registry.subscribe(type, nested_handler).has_value());
  const auto nested_result = nested_dispatcher.dispatch(event);
  assert(nested_result.has_value());
  assert(nested_result.value().failed_count() == 1);
  assert(nested_handler->nested_code == ErrorCode::InvalidState);
  assert(nested_dispatcher.dispatch(event).has_value());

  EventRegistry throwing_registry;
  bool survivor_called = false;
  auto throwing_std = std::make_shared<TypedEventHandler<Pulse>>(
      type, [](const Pulse&) -> VoidResult { throw std::runtime_error{"handler exploded"}; });
  auto throwing_unknown = std::make_shared<TypedEventHandler<Pulse>>(
      type, [](const Pulse&) -> VoidResult { throw 7; });
  auto survivor = std::make_shared<TypedEventHandler<Pulse>>(
      type, [&](const Pulse&) {
        survivor_called = true;
        return VoidResult::ok({});
      });
  assert(throwing_registry.subscribe(type, throwing_std).has_value());
  assert(throwing_registry.subscribe(type, throwing_unknown).has_value());
  assert(throwing_registry.subscribe(type, survivor).has_value());

  EventDispatcher throwing_dispatcher{throwing_registry};
  const auto thrown_result = throwing_dispatcher.dispatch(event);
  assert(thrown_result.has_value());
  assert(thrown_result.value().handled_count() == 1);
  assert(thrown_result.value().failed_count() == 2);
  assert(thrown_result.value().failures()[0].code == ErrorCode::Internal);
  assert(thrown_result.value().failures()[0].detail == "handler exploded");
  assert(thrown_result.value().failures()[1].code == ErrorCode::Internal);
  assert(survivor_called);
  assert(throwing_dispatcher.dispatch(event).has_value());
}
