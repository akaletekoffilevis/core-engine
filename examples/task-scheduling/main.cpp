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
  if (err.code != ErrorCode::None) {
    std::cerr << "id generation failed\n";
    return 1;
  }

  StateMachine sm;
  if (!sm.add_state(idle, "idle").has_value() ||
      !sm.add_state(running, "running").has_value() ||
      !sm.add_state(done, "done").has_value() ||
      !sm.set_initial(idle).has_value() ||
      !sm.add_transition(idle, running, []() { return true; }).has_value() ||
      !sm.add_transition(running, done, []() { return true; }).has_value()) {
    std::cerr << "state setup failed\n";
    return 1;
  }

  std::cout << "state: idle\n";
  if (!sm.transition(running).has_value()) {
    std::cerr << "transition to running failed\n";
    return 1;
  }
  std::cout << "state: running\n";
  if (!sm.transition(done).has_value()) {
    std::cerr << "transition to done failed\n";
    return 1;
  }
  std::cout << "state: done\n";
  if (!sm.reset().has_value()) {
    std::cerr << "reset failed\n";
    return 1;
  }
  std::cout << "reset to initial: "
            << (sm.current().value() == idle ? "idle" : "?") << '\n';
  return 0;
}
