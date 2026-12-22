#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/events/Event.hpp"
#include "core/events/EventRegistry.hpp"
#include "core/events/EventResult.hpp"
#include "core/version.hpp"

namespace core::events {

class CORE_ENGINE_API EventDispatcher {
 public:
  explicit EventDispatcher(EventRegistry& registry) noexcept;

  [[nodiscard]] Result<EventResult> dispatch(const Event& event);

 private:
  EventRegistry& registry_;
  bool dispatching_{false};
};

} // namespace core::events
