#pragma once

#include "core/common/Clock.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Metadata.hpp"
#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/events/Event.hpp"
#include "core/events/EventDispatcher.hpp"
#include "core/events/EventRegistry.hpp"
#include "core/events/EventResult.hpp"
#include "core/version.hpp"

#include <cstddef>
#include <deque>
#include <exception>
#include <utility>
#include <vector>

namespace core::events {

class CORE_ENGINE_API EventBus {
 public:
  EventBus(IClock& clock, IIdGenerator& ids);

  [[nodiscard]] EventRegistry& registry() noexcept { return registry_; }
  [[nodiscard]] const EventRegistry& registry() const noexcept { return registry_; }

  template <typename T>
  [[nodiscard]] Result<EventId> enqueue(EventType type, T payload, Metadata metadata = {},
                                        EventOrigin origin = {}) {
    try {
      auto event = make_event<T>(std::move(type), clock_, ids_, std::move(payload),
                                 std::move(metadata), std::move(origin));
      if (!event.has_value()) {
        return Result<EventId>::fail(event.error());
      }
      const auto id = event.value().id();
      const auto added = enqueue(std::move(event.value()));
      if (!added.has_value()) {
        return Result<EventId>::fail(added.error());
      }
      return Result<EventId>::ok(id);
    } catch (const std::exception& exception) {
      return Result<EventId>::fail(
          make_error(ErrorCode::Internal, "event enqueue failed", exception.what()));
    } catch (...) {
      return Result<EventId>::fail(
          make_error(ErrorCode::Internal, "event enqueue failed"));
    }
  }

  [[nodiscard]] VoidResult enqueue(Event event);
  [[nodiscard]] std::size_t pending_count() const noexcept { return pending_.size(); }

  [[nodiscard]] Result<EventResult> dispatch_one();
  [[nodiscard]] Result<std::vector<EventResult>> flush();

 private:
  [[nodiscard]] Result<EventResult> dispatch_pending();

  IClock& clock_;
  IIdGenerator& ids_;
  EventRegistry registry_;
  EventDispatcher dispatcher_;
  std::deque<Event> pending_;
  bool busy_{false};
};

} // namespace core::events
