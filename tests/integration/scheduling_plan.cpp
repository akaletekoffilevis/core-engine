#include "core/core.hpp"

#include <cassert>
#include <vector>

int main() {
  using namespace core;
  using namespace core::scheduling;

  Error err{};
  SequentialIdGenerator ids;
  auto a = make_id<TaskTag>(ids, err);
  auto b = make_id<TaskTag>(ids, err);
  auto c = make_id<TaskTag>(ids, err);
  auto d = make_id<TaskTag>(ids, err);
  assert(err.code == ErrorCode::None);

  std::vector<ScheduledTask> tasks{
      {a, 0, {}},
      {b, 0, {a}},
      {c, 0, {a}},
      {d, 0, {b, c}},
  };

  DependencyScheduler scheduler;
  const auto plan = scheduler.schedule(tasks);
  assert(plan.has_value());
  assert(plan.value().size() == 4);
  // a must come first; d must come last
  assert(plan.value().front() == a);
  assert(plan.value().back() == d);

  // Priority scheduler on same tasks
  PriorityScheduler prio;
  const auto prio_plan = prio.schedule(tasks);
  assert(prio_plan.has_value());
  assert(prio_plan.value().size() == 4);

  // FIFO preserves input order
  FifoScheduler fifo;
  const auto fifo_plan = fifo.schedule(tasks);
  assert(fifo_plan.has_value());
  assert((fifo_plan.value() == std::vector<TaskId>{a, b, c, d}));

  return 0;
}
