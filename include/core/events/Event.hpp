#pragma once

#include "core/common/Clock.hpp"
#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Metadata.hpp"
#include "core/common/Result.hpp"
#include "core/events/EventType.hpp"

#include <any>
#include <exception>
#include <string>
#include <typeinfo>
#include <utility>

namespace core::events {

enum class EventSource { Internal, External };

struct EventOrigin {
  EventSource source{EventSource::External};
  std::string component{"core"};
};

class Event {
 public:
  [[nodiscard]] static Result<Event> create(EventId id, EventType type, Timestamp timestamp,
                                            Metadata metadata, EventOrigin origin,
                                            std::any payload) {
    if (!static_cast<bool>(id)) {
      return Result<Event>::fail(
          make_error(ErrorCode::ValidationFailed, "event id must not be zero"));
    }
    if (type.value().empty()) {
      return Result<Event>::fail(
          make_error(ErrorCode::ValidationFailed, "event type must not be empty"));
    }
    if (origin.component.empty()) {
      return Result<Event>::fail(
          make_error(ErrorCode::ValidationFailed, "event origin component must not be empty"));
    }
    return Result<Event>::ok(Event{id, std::move(type), timestamp, std::move(metadata),
                                   std::move(origin), std::move(payload)});
  }

  [[nodiscard]] EventId id() const noexcept { return id_; }
  [[nodiscard]] const EventType& type() const noexcept { return type_; }
  [[nodiscard]] Timestamp timestamp() const noexcept { return timestamp_; }
  [[nodiscard]] const Metadata& metadata() const noexcept { return metadata_; }
  [[nodiscard]] const EventOrigin& origin() const noexcept { return origin_; }

  template <typename T>
  [[nodiscard]] bool payload_is() const noexcept {
    return payload_.type() == typeid(T);
  }

  template <typename T>
  [[nodiscard]] const T* payload_as() const noexcept {
    return std::any_cast<T>(&payload_);
  }

 private:
  Event(EventId id, EventType type, Timestamp timestamp, Metadata metadata, EventOrigin origin,
        std::any payload)
      : id_{id},
        type_{std::move(type)},
        timestamp_{timestamp},
        metadata_{std::move(metadata)},
        origin_{std::move(origin)},
        payload_{std::move(payload)} {}

  EventId id_;
  EventType type_;
  Timestamp timestamp_;
  Metadata metadata_;
  EventOrigin origin_;
  std::any payload_;
};

template <typename Payload>
[[nodiscard]] Result<Event> make_event(EventType type, IClock& clock, IIdGenerator& ids,
                                       Payload payload, Metadata metadata = {},
                                       EventOrigin origin = {}) {
  try {
    Error error{};
    const auto id = make_id<EventTag>(ids, error);
    if (error.code != ErrorCode::None) {
      return Result<Event>::fail(error);
    }
    return Event::create(id, std::move(type), clock.now(), std::move(metadata), std::move(origin),
                         std::any{std::move(payload)});
  } catch (const std::exception& exception) {
    return Result<Event>::fail(
        make_error(ErrorCode::Internal, "event creation failed", exception.what()));
  } catch (...) {
    return Result<Event>::fail(
        make_error(ErrorCode::Internal, "event creation failed"));
  }
}

} // namespace core::events
