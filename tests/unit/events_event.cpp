#include "core/events/Event.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

struct UserCreated {
  std::string name;
};

struct ThrowingPayload {
  ThrowingPayload() = default;
  ThrowingPayload(const ThrowingPayload&) = default;
  ThrowingPayload(ThrowingPayload&&) { throw std::runtime_error{"payload move failed"}; }
};

int main() {
  using namespace core;
  using namespace core::events;

  auto empty_type = EventType::make("");
  assert(!empty_type.has_value());
  assert(empty_type.error().code == ErrorCode::ValidationFailed);

  auto type = EventType::make("user.created");
  assert(type.has_value());

  ManualClock clock{Timestamp{100}};
  SequentialIdGenerator ids{7};
  Metadata metadata;
  assert(metadata.set("source", "test").has_value());

  auto event = make_event<UserCreated>(type.value(), clock, ids,
                                       UserCreated{"Ada"}, metadata,
                                       EventOrigin{EventSource::External, "cli"});
  assert(event.has_value());
  assert(event.value().id().value == 7);
  assert(event.value().timestamp() == Timestamp{100});
  assert(event.value().type() == type.value());
  assert(event.value().origin().source == EventSource::External);
  assert(event.value().origin().component == "cli");
  assert(event.value().metadata().get("source") == "test");

  auto* payload = event.value().payload_as<UserCreated>();
  assert(payload != nullptr);
  assert(payload->name == "Ada");
  assert(event.value().payload_as<int>() == nullptr);

  auto bad_origin = make_event<int>(type.value(), clock, ids, 1, {},
                                    EventOrigin{EventSource::Internal, ""});
  assert(!bad_origin.has_value());
  assert(bad_origin.error().code == ErrorCode::ValidationFailed);

  ThrowingPayload throwing_payload;
  auto creation_failed =
      make_event<ThrowingPayload>(type.value(), clock, ids, throwing_payload);
  assert(!creation_failed.has_value());
  assert(creation_failed.error().code == ErrorCode::Internal);
}
