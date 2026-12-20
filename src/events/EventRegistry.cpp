#include "core/events/EventRegistry.hpp"

#include <algorithm>
#include <utility>

namespace core::events {

VoidResult EventRegistry::subscribe(EventType type, std::shared_ptr<IEventHandler> handler) {
  if (!handler) {
    return VoidResult::fail(
        make_error(ErrorCode::InvalidArgument, "event handler must not be null"));
  }
  if (handler->subscribed_type() != type) {
    return VoidResult::fail(make_error(ErrorCode::ValidationFailed,
                                      "event handler subscribed type does not match"));
  }

  const auto* const raw = handler.get();
  const auto already_registered = [raw](const auto& entry) {
    const auto& handlers = entry.second;
    return std::any_of(handlers.begin(), handlers.end(),
                       [raw](const auto& candidate) { return candidate.get() == raw; });
  };
  if (std::any_of(handlers_.begin(), handlers_.end(), already_registered)) {
    return VoidResult::fail(
        make_error(ErrorCode::AlreadyExists, "event handler already subscribed"));
  }

  handlers_[std::move(type)].push_back(std::move(handler));
  return VoidResult::ok({});
}

VoidResult EventRegistry::unsubscribe(const IEventHandler* handler) {
  if (handler == nullptr) {
    return VoidResult::fail(
        make_error(ErrorCode::InvalidArgument, "event handler must not be null"));
  }

  for (auto it = handlers_.begin(); it != handlers_.end(); ++it) {
    auto& handlers = it->second;
    const auto found = std::find_if(
        handlers.begin(), handlers.end(),
        [handler](const auto& candidate) { return candidate.get() == handler; });
    if (found != handlers.end()) {
      handlers.erase(found);
      if (handlers.empty()) {
        handlers_.erase(it);
      }
      return VoidResult::ok({});
    }
  }
  return VoidResult::fail(make_error(ErrorCode::NotFound, "event handler is not subscribed"));
}

std::vector<std::shared_ptr<IEventHandler>> EventRegistry::handlers_for(
    const EventType& type) const {
  const auto it = handlers_.find(type);
  if (it == handlers_.end()) {
    return {};
  }
  return it->second;
}

std::size_t EventRegistry::handler_count(const EventType& type) const noexcept {
  const auto it = handlers_.find(type);
  return it == handlers_.end() ? 0 : it->second.size();
}

void EventRegistry::clear() noexcept { handlers_.clear(); }

} // namespace core::events
