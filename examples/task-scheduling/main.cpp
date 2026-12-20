#include "core/core.hpp"

#include <iostream>

int main() {
  using namespace core;
  using namespace core::states;

  SequentialIdGenerator ids;
  Error err{};
  const auto idle = make_id<StateTag>(ids, err);
  const auto running = make_id<StateTag>(ids, err);
  const auto done = make_id<StateTag>(ids, err);

  StateMachine sm;
  sm.add_state(idle, "idle");
  sm.add_state(running, "running");
  sm.add_state(done, "done");
  sm.set_initial(idle);
  sm.add_transition(idle, running, []() { return true; });
  sm.add_transition(running, done, []() { return true; });

  std::cout << "state: idle\n";
  sm.transition(running);
  std::cout << "state: running\n";
  sm.transition(done);
  std::cout << "state: done\n";
  sm.reset();
  std::cout << "reset to initial: " << (sm.current().value() == idle ? "idle" : "?") << '\n';
  return 0;
}
