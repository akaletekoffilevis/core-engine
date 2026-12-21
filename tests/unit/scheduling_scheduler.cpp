#include "core/scheduling/Scheduler.hpp"

#include <cassert>
#include <vector>

int main() {
  using namespace core;
  using namespace core::scheduling;

  Error err{};
  SequentialIdGenerator ids;
  auto id1 = make_id<TaskTag>(ids, err);
  auto id2 = make_id<TaskTag>(ids, err);
  auto id3 = make_id<TaskTag>(ids, err);
  auto id4 = make_id<TaskTag>(ids, err);
  assert(err.code == ErrorCode::None);

  // empty input
  {
    FifoScheduler s;
    const auto r = s.schedule({});
    assert(r.has_value());
    assert(r.value().empty());
  }

  // duplicate task id
  {
    FifoScheduler s;
    std::vector<ScheduledTask> tasks{{id1, 0, {}}, {id1, 1, {}}};
    const auto r = s.schedule(tasks);
    assert(!r.has_value());
    assert(r.error().code == ErrorCode::AlreadyExists);
  }

  // FIFO preserves input order
  {
    FifoScheduler s;
    std::vector<ScheduledTask> tasks{{id1, 0, {}}, {id2, 0, {}}, {id3, 0, {}}};
    const auto r = s.schedule(tasks);
    assert(r.has_value());
    assert((r.value() == std::vector<TaskId>{id1, id2, id3}));
  }

  // Priority sorts by priority desc then ID asc
  {
    PriorityScheduler s;
    std::vector<ScheduledTask> tasks{{id1, 1, {}}, {id2, 3, {}}, {id3, 2, {}}};
    const auto r = s.schedule(tasks);
    assert(r.has_value());
    assert(r.value()[0] == id2);
    assert(r.value()[1] == id3);
    assert(r.value()[2] == id1);
  }

  // Dependency: topological order
  {
    DependencyScheduler s;
    // id3 depends on id1; id2 depends on id1
    std::vector<ScheduledTask> tasks{
        {id1, 0, {}},
        {id2, 0, {id1}},
        {id3, 0, {id1}},
    };
    const auto r = s.schedule(tasks);
    assert(r.has_value());
    // id1 first; id2/id3 after
    assert(r.value()[0] == id1);
    assert(r.value().size() == 3);
  }

  // Dependency: unknown dependency -> NotFound
  {
    DependencyScheduler s;
    std::vector<ScheduledTask> tasks{{id1, 0, {TaskId{999}}}};
    const auto r = s.schedule(tasks);
    assert(!r.has_value());
    assert(r.error().code == ErrorCode::NotFound);
  }

  // Dependency: cycle detection
  {
    DependencyScheduler s;
    std::vector<ScheduledTask> tasks{
        {id1, 0, {id2}},
        {id2, 0, {id1}},
    };
    const auto r = s.schedule(tasks);
    assert(!r.has_value());
    assert(r.error().code == ErrorCode::InvalidState);
    assert(r.error().detail == "dependency cycle");
  }

  return 0;
}
