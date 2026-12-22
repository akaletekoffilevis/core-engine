#pragma once

#include "core/common/Error.hpp"
#include "core/version.hpp"

#include <cstdint>
#include <functional>
#include <limits>
#include <string>

namespace core {

template <typename Tag>
struct Identifier {
  using value_type = std::uint64_t;
  using tag_type = Tag;

  value_type value{};

  friend bool operator==(Identifier, Identifier) = default;

  [[nodiscard]] explicit operator bool() const noexcept {
    return value != 0;
  }
};

template <typename Tag>
struct IdentifierHash {
  [[nodiscard]] std::size_t operator()(Identifier<Tag> id) const noexcept {
    return std::hash<typename Identifier<Tag>::value_type>{}(id.value);
  }
};

struct EventTag;
struct TaskTag;
struct ResourceTag;
struct DecisionTag;
struct StateTag;
struct ReservationTag;
struct ExecutionTag;

using EventId = Identifier<EventTag>;
using TaskId = Identifier<TaskTag>;
using ResourceId = Identifier<ResourceTag>;
using DecisionId = Identifier<DecisionTag>;
using StateId = Identifier<StateTag>;
using ReservationId = Identifier<ReservationTag>;
using ExecutionId = Identifier<ExecutionTag>;

class CORE_ENGINE_API IIdGenerator {
 public:
  virtual ~IIdGenerator() = default;
  [[nodiscard]] virtual std::uint64_t next() = 0;
};

class CORE_ENGINE_API SequentialIdGenerator final : public IIdGenerator {
 public:
  explicit SequentialIdGenerator(std::uint64_t start = 1) noexcept;

  [[nodiscard]] std::uint64_t next() override;

 private:
  std::uint64_t next_;
};

template <typename Tag>
[[nodiscard]] Identifier<Tag> make_id(IIdGenerator& generator, Error& error) {
  const auto value = generator.next();
  if (value == 0) {
    error = make_error(ErrorCode::Internal, "identifier generator exhausted");
    return Identifier<Tag>{};
  }
  error = Error{};
  return Identifier<Tag>{value};
}

template <typename Tag>
[[nodiscard]] std::string to_string(Identifier<Tag> id) {
  return std::to_string(id.value);
}

} // namespace core
