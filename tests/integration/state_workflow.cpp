#include "core/core.hpp"

#include <cassert>
#include <memory>
#include <string>

int main() {
  using namespace core;
  using namespace core::states;

  SequentialIdGenerator ids;
  Error err{};
  const auto idle_id = make_id<StateTag>(ids, err);
  const auto running_id = make_id<StateTag>(ids, err);
  const auto done_id = make_id<StateTag>(ids, err);
  assert(err.code == ErrorCode::None);

  StateMachine sm;
  assert(sm.add_state(idle_id, "idle").has_value());
  assert(sm.add_state(running_id, "running").has_value());
  assert(sm.add_state(done_id, "done").has_value());
  assert(sm.set_initial(idle_id).has_value());

  int run_count = 0;
  int finish_count = 0;
  assert(sm.add_transition(idle_id, running_id, []() { return true; },
                          [&]() { ++run_count; }).has_value());
  assert(sm.add_transition(running_id, done_id, []() { return true; },
                          [&]() { ++finish_count; }).has_value());

  assert(sm.current().value() == idle_id);
  assert(sm.transition(running_id).has_value());
  assert(run_count == 1);
  assert(sm.current().value() == running_id);

  assert(sm.transition(done_id).has_value());
  assert(finish_count == 1);
  assert(sm.current().value() == done_id);

  // no path back to idle
  const auto back = sm.transition(idle_id);
  assert(!back.has_value());
  assert(back.error().code == ErrorCode::InvalidTransition);
  assert(sm.current().value() == done_id);

  // reset
  assert(sm.reset().has_value());
  assert(sm.current().value() == idle_id);

  return 0;
}
