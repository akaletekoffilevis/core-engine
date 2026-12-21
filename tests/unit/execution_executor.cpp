#include "core/common/Clock.hpp"
#include "core/execution/Execution.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

int main() {
  using namespace core;
  using namespace core::execution;

  SequentialIdGenerator ids;
  ManualClock clock;
  Executor exec{clock, ids};

  // empty callable rejected
  auto empty = exec.submit({});
  assert(!empty.has_value());
  assert(empty.error().code == ErrorCode::InvalidArgument);

  // submit creates pending
  auto id1 = exec.submit([]() { return Result<std::any>::ok(std::any{42}); });
  assert(id1.has_value());
  assert(exec.pending_count() == 1);
  assert(exec.status(id1.value()).value() == ExecutionStatus::Pending);

  // run_one success
  const auto rec1 = exec.run_one();
  assert(rec1.has_value());
  assert(rec1.value().id == id1.value());
  assert(rec1.value().status == ExecutionStatus::Completed);
  assert(rec1.value().result.type() == typeid(int));
  assert(std::any_cast<int>(rec1.value().result) == 42);
  assert(exec.pending_count() == 0);
  assert(exec.completed_count() == 1);

  // run_one no pending -> NotFound
  const auto none = exec.run_one();
  assert(!none.has_value());
  assert(none.error().code == ErrorCode::NotFound);

  // run_one failure (Result::fail)
  auto id2 = exec.submit([]() {
    return Result<std::any>::fail(make_error(ErrorCode::ExecutionFailed, "boom"));
  });
  assert(id2.has_value());
  const auto rec2 = exec.run_one();
  assert(rec2.has_value());
  assert(rec2.value().status == ExecutionStatus::Failed);
  assert(rec2.value().error.code == ErrorCode::ExecutionFailed);

  // throwing executable -> Failed + Internal
  auto id3 = exec.submit([]() -> Result<std::any> { throw std::runtime_error{"exploded"}; });
  assert(id3.has_value());
  const auto rec3 = exec.run_one();
  assert(rec3.has_value());
  assert(rec3.value().status == ExecutionStatus::Failed);
  assert(rec3.value().error.code == ErrorCode::Internal);

  // cancel pending
  auto id4 = exec.submit([]() { return Result<std::any>::ok(std::any{}); });
  assert(id4.has_value());
  assert(exec.cancel(id4.value()).has_value());
  assert(exec.status(id4.value()).value() == ExecutionStatus::Cancelled);
  // cancelled task not run by run_all
  const auto rec4 = exec.record(id4.value());
  assert(rec4.has_value());
  assert(rec4.value().status == ExecutionStatus::Cancelled);

  // cancel non-pending -> InvalidState
  auto id5 = exec.submit([]() { return Result<std::any>::ok(std::any{}); });
  assert(id5.has_value());
  exec.run_one();
  auto cancel_done = exec.cancel(id5.value());
  assert(!cancel_done.has_value());
  assert(cancel_done.error().code == ErrorCode::InvalidState);

  // cancel unknown -> NotFound
  auto cancel_unknown = exec.cancel(ExecutionId{999});
  assert(!cancel_unknown.has_value());
  assert(cancel_unknown.error().code == ErrorCode::NotFound);

  // status/record unknown -> NotFound
  assert(!exec.status(ExecutionId{999}).has_value());
  assert(exec.status(ExecutionId{999}).error().code == ErrorCode::NotFound);
  assert(!exec.record(ExecutionId{999}).has_value());

  // run_all
  Executor exec2{clock, ids};
  auto a = exec2.submit([]() { return Result<std::any>::ok(std::any{1}); });
  auto b = exec2.submit([]() { return Result<std::any>::ok(std::any{2}); });
  assert(a.has_value() && b.has_value());
  const auto all = exec2.run_all();
  assert(all.has_value());
  assert(all.value().size() == 2);
  assert(exec2.pending_count() == 0);

  // clear
  exec.clear();
  assert(exec.pending_count() == 0);
  assert(exec.completed_count() == 0);

  return 0;
}
