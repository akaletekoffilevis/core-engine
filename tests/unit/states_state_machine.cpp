#include "core/common/Identifier.hpp"
#include "core/states/State.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

int main() {
  using namespace core;
  using namespace core::states;

  StateMachine sm;

  // zero ID rejected
  auto zero_id = sm.add_state(StateId{0}, "zero");
  assert(!zero_id.has_value());
  assert(zero_id.error().code == ErrorCode::InvalidArgument);

  // empty name rejected
  SequentialIdGenerator ids;
  Error err{};
  auto id1 = make_id<StateTag>(ids, err);
  assert(err.code == ErrorCode::None);
  auto empty_name = sm.add_state(id1, "");
  assert(!empty_name.has_value());
  assert(empty_name.error().code == ErrorCode::ValidationFailed);

  // successful registration
  auto id2 = make_id<StateTag>(ids, err);
  auto id3 = make_id<StateTag>(ids, err);
  assert(sm.add_state(id1, "idle").has_value());
  assert(sm.add_state(id2, "running").has_value());
  assert(sm.add_state(id3, "done").has_value());
  assert(sm.state_count() == 3);

  // duplicate state rejected
  auto dup = sm.add_state(id1, "idle2");
  assert(!dup.has_value());
  assert(dup.error().code == ErrorCode::AlreadyExists);

  // state lookup
  const auto idle = sm.state(id1);
  assert(idle.has_value());
  assert(idle.value().name == "idle");
  assert(!sm.state(StateId{999}).has_value());

  // unknown transition endpoints
  auto bad_tr = sm.add_transition(id1, StateId{999});
  assert(!bad_tr.has_value());
  assert(bad_tr.error().code == ErrorCode::NotFound);

  // duplicate transition
  assert(sm.add_transition(id3, id1).has_value());
  auto dup_tr = sm.add_transition(id3, id1);
  assert(!dup_tr.has_value());
  assert(dup_tr.error().code == ErrorCode::AlreadyExists);
  assert(sm.transition_count() == 1);

  // set_initial unknown
  auto bad_init = sm.set_initial(StateId{999});
  assert(!bad_init.has_value());
  assert(bad_init.error().code == ErrorCode::NotFound);
  assert(sm.set_initial(id1).has_value());

  // current
  const auto cur = sm.current();
  assert(cur.has_value());
  assert(cur.value() == id1);

  // transition to unregistered target
  auto unreg = sm.transition(StateId{999});
  assert(!unreg.has_value());
  assert(unreg.error().code == ErrorCode::InvalidTransition);
  assert(sm.current().value() == id1);

  // can_transition reflects guard
  bool action_ran = false;
  assert(sm.add_transition(id1, id2, []() { return true; }, [&]() { action_ran = true; }).has_value());
  assert(sm.can_transition(id2));
  assert(!sm.can_transition(id3));

  // successful transition
  auto tr = sm.transition(id2);
  assert(tr.has_value());
  assert(action_ran);
  assert(sm.current().value() == id2);

  // failing guard does not mutate
  bool action2_ran = false;
  auto id4 = make_id<StateTag>(ids, err);
  assert(sm.add_state(id4, "blocked").has_value());
  assert(sm.add_transition(id2, id4, []() { return false; }, [&]() { action2_ran = true; }).has_value());
  auto blocked = sm.transition(id4);
  assert(!blocked.has_value());
  assert(blocked.error().code == ErrorCode::InvalidTransition);
  assert(!action2_ran);
  assert(sm.current().value() == id2);
  assert(!sm.can_transition(id4));

  // guard throwing -> Internal, state unchanged
  auto id5 = make_id<StateTag>(ids, err);
  assert(sm.add_state(id5, "thrown").has_value());
  assert(sm.add_transition(id2, id5, []() -> bool { throw std::runtime_error{"boom"}; }, []() {}).has_value());

  // action throwing -> Internal, state unchanged
  auto id6 = make_id<StateTag>(ids, err);
  assert(sm.add_state(id6, "actionthrown").has_value());
  assert(sm.add_transition(id2, id6, []() { return true; },
                          []() { throw std::runtime_error{"action boom"}; }).has_value());
  auto action_thrown = sm.transition(id6);
  assert(!action_thrown.has_value());
  assert(action_thrown.error().code == ErrorCode::Internal);
  assert(sm.current().value() == id2);
  auto thrown = sm.transition(id5);
  assert(!thrown.has_value());
  assert(thrown.error().code == ErrorCode::Internal);
  assert(sm.current().value() == id2);

  // reset
  assert(sm.add_transition(id2, id3, []() { return true; }, []() {}).has_value());
  assert(sm.transition(id3).has_value());
  assert(sm.current().value() == id3);
  assert(sm.reset().has_value());
  assert(sm.current().value() == id1);

  // reset without initial
  StateMachine empty_sm;
  auto no_init = empty_sm.reset();
  assert(!no_init.has_value());
  assert(no_init.error().code == ErrorCode::InvalidState);

  // clear
  sm.clear();
  assert(sm.state_count() == 0);
  assert(sm.transition_count() == 0);
}
