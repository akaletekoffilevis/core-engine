#include "core/common/Identifier.hpp"

#include <cassert>
#include <limits>
#include <unordered_set>

namespace {

class ZeroIdGenerator final : public core::IIdGenerator {
 public:
  [[nodiscard]] std::uint64_t next() override { return 0; }
};

class ExhaustingIdGenerator final : public core::IIdGenerator {
 public:
  explicit ExhaustingIdGenerator(std::uint64_t start) : next_{start} {}

  [[nodiscard]] std::uint64_t next() override {
    if (next_ == 0) {
      return 0;
    }
    const auto value = next_;
    next_ = (next_ == std::numeric_limits<std::uint64_t>::max()) ? 0 : next_ + 1;
    return value;
  }

 private:
  std::uint64_t next_;
};

} // namespace

int main() {
  using namespace core;

  SequentialIdGenerator gen(1);
  std::unordered_set<std::uint64_t> seen;
  Error err{};
  for (int i = 0; i < 1000; ++i) {
    auto id = make_id<TaskTag>(gen, err);
    assert(static_cast<bool>(id));
    assert(seen.insert(id.value).second);
  }
  assert(err.code == ErrorCode::None);

  Identifier<TaskTag> zero{};
  assert(!static_cast<bool>(zero));
  assert(to_string(zero) == "0");

  ZeroIdGenerator zero_gen;
  err = make_error(ErrorCode::Internal, "stale");
  auto failed = make_id<TaskTag>(zero_gen, err);
  assert(!static_cast<bool>(failed));
  assert(err.code == ErrorCode::Internal);

  ExhaustingIdGenerator almost_exhausted{
      std::numeric_limits<std::uint64_t>::max() - 1};
  err = {};
  auto penultimate = make_id<TaskTag>(almost_exhausted, err);
  assert(penultimate.value == std::numeric_limits<std::uint64_t>::max() - 1);
  assert(err.code == ErrorCode::None);

  auto last = make_id<TaskTag>(almost_exhausted, err);
  assert(last.value == std::numeric_limits<std::uint64_t>::max());
  assert(err.code == ErrorCode::None);

  err = make_error(ErrorCode::InvalidArgument, "stale");
  for (int i = 0; i < 3; ++i) {
    auto exhausted = make_id<TaskTag>(almost_exhausted, err);
    assert(!static_cast<bool>(exhausted));
    assert(err.code == ErrorCode::Internal);
  }

  SequentialIdGenerator real_gen{
      std::numeric_limits<std::uint64_t>::max()};
  err = {};
  auto real_last = make_id<TaskTag>(real_gen, err);
  assert(real_last.value == std::numeric_limits<std::uint64_t>::max());
  assert(err.code == ErrorCode::None);
  for (int i = 0; i < 3; ++i) {
    auto real_exhausted = make_id<TaskTag>(real_gen, err);
    assert(!static_cast<bool>(real_exhausted));
    assert(err.code == ErrorCode::Internal);
  }
}
