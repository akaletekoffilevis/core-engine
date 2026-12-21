#include "core/core.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  using namespace core::execution;

  SequentialIdGenerator ids;
  ManualClock clock;
  Executor exec{clock, ids};

  auto a = exec.submit([]() { return Result<std::any>::ok(std::any{std::string{"a"}}); });
  auto b = exec.submit([]() { return Result<std::any>::ok(std::any{std::string{"b"}}); });
  assert(a.has_value() && b.has_value());
  assert(exec.pending_count() == 2);

  const auto all = exec.run_all();
  assert(all.has_value());
  assert(all.value().size() == 2);
  assert(exec.pending_count() == 0);
  assert(exec.completed_count() == 2);
  for (const auto& rec : all.value()) {
    assert(rec.status == ExecutionStatus::Completed);
  }

  return 0;
}
