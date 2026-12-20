#include "core/common/Identifier.hpp"

#include <cassert>
#include <unordered_set>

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
}
