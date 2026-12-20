#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/events/Event.hpp"
#include "core/events/EventType.hpp"

#include <functional>
#include <utility>

namespace core::events {

class IEventHandler {
 public:
  virtual ~IEventHandler() = default;

  [[nodiscard]] virtual EventType subscribed_type() const noexcept = 0;
  [[nodiscard]] virtual VoidResult handle(const Event& event) = 0;
};

template <typename Payload>
class TypedEventHandler final : public IEventHandler {
 public:
  using Callback = std::function<VoidResult(const Payload&)>;

  TypedEventHandler(EventType type, Callback callback)
      : type_{std::move(type)}, callback_{std::move(callback)} {}

  [[nodiscard]] EventType subscribed_type() const noexcept override { return type_; }

  [[nodiscard]] VoidResult handle(const Event& event) override {
    if (!callback_) {
      return VoidResult::fail(
          make_error(ErrorCode::InvalidArgument, "event handler callback must not be empty"));
    }
    const auto* payload = event.payload_as<Payload>();
    if (payload == nullptr) {
      return VoidResult::fail(
          make_error(ErrorCode::ValidationFailed, "event payload type mismatch"));
    }
    return callback_(*payload);
  }

 private:
  EventType type_;
  Callback callback_;
};

} // namespace core::events
