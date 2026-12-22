#pragma once

#include "core/common/Result.hpp"
#include "core/events/EventType.hpp"
#include "core/events/EventHandler.hpp"
#include "core/version.hpp"

#include <cstddef>
#include <memory>
#include <unordered_map>
#include <vector>

namespace core::events {

class CORE_ENGINE_API EventRegistry {
 public:
  [[nodiscard]] VoidResult subscribe(EventType type, std::shared_ptr<IEventHandler> handler);
  [[nodiscard]] VoidResult unsubscribe(const IEventHandler* handler);

  [[nodiscard]] std::vector<std::shared_ptr<IEventHandler>> handlers_for(
      const EventType& type) const;
  [[nodiscard]] std::size_t handler_count(const EventType& type) const noexcept;

  void clear() noexcept;

 private:
  std::unordered_map<EventType, std::vector<std::shared_ptr<IEventHandler>>, EventType::Hash>
      handlers_;
};

} // namespace core::events
