#include "core/decisions/Decision.hpp"
#include "core/common/Identifier.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

int main() {
  using namespace core;
  using namespace core::decisions;

  SequentialIdGenerator ids;
  DecisionEngine engine{ids};

  // zero ID rejected
  Rule zero_rule{};
  zero_rule.id = DecisionId{0};
  zero_rule.name = "zero";
  zero_rule.condition = [](const DecisionContext&) { return true; };
  zero_rule.outcome = "x";
  auto zr = engine.add_rule(zero_rule);
  assert(!zr.has_value());
  assert(zr.error().code == ErrorCode::InvalidArgument);

  // empty name rejected
  Error err{};
  auto rid1 = make_id<DecisionTag>(ids, err);
  assert(err.code == ErrorCode::None);
  Rule empty_name{};
  empty_name.id = rid1;
  empty_name.name = "";
  empty_name.condition = [](const DecisionContext&) { return true; };
  empty_name.outcome = "x";
  auto en = engine.add_rule(empty_name);
  assert(!en.has_value());
  assert(en.error().code == ErrorCode::ValidationFailed);

  // successful registration
  auto rid2 = make_id<DecisionTag>(ids, err);
  auto rid3 = make_id<DecisionTag>(ids, err);
  auto rid4 = make_id<DecisionTag>(ids, err);
  Rule r_high{rid2, "high-priority", 10, [](const DecisionContext&) { return true; }, "high", 100};
  Rule r_low{rid3, "low-priority", 1, [](const DecisionContext&) { return true; }, "low", 10};
  Rule r_score{rid4, "high-score", 5, [](const DecisionContext&) { return true; }, "scored", 200};
  assert(engine.add_rule(r_high).has_value());
  assert(engine.add_rule(r_low).has_value());
  assert(engine.add_rule(r_score).has_value());
  assert(engine.rule_count() == 3);

  // duplicate rejected
  Rule dup{rid2, "dup", 1, [](const DecisionContext&) { return true; }, "dup", 1};
  auto dupr = engine.add_rule(dup);
  assert(!dupr.has_value());
  assert(dupr.error().code == ErrorCode::AlreadyExists);

  // remove unknown
  auto ru = engine.remove_rule(DecisionId{999});
  assert(!ru.has_value());
  assert(ru.error().code == ErrorCode::NotFound);
  assert(engine.remove_rule(rid3).has_value());
  assert(engine.rule_count() == 2);

  // no match -> NotFound
  DecisionContext empty_ctx{};
  empty_ctx.facts.set("x", "0"); // ignore result
  // rule conditions all return true, so to test no-match, use a context with a rule that returns false
  Rule r_false{make_id<DecisionTag>(ids, err), "false-rule", 1,
               [](const DecisionContext&) { return false; }, "never", 5};
  assert(err.code == ErrorCode::None);
  assert(engine.add_rule(r_false).has_value());

  // FirstMatch picks highest priority among matching (r_high priority 10)
  const auto fm = engine.decide(empty_ctx, DecisionPolicy::FirstMatch);
  assert(fm.has_value());
  assert(fm.value().outcome == "high");
  assert(fm.value().matched_rule == rid2);

  // HighestScore picks highest score (r_score score 200)
  const auto hs = engine.decide(empty_ctx, DecisionPolicy::HighestScore);
  assert(hs.has_value());
  assert(hs.value().outcome == "scored");
  assert(hs.value().matched_rule == rid4);

  // decide_all returns all matching in priority order
  const auto all = engine.decide_all(empty_ctx);
  assert(all.has_value());
  // r_high (pri 10), r_score (pri 5), r_false (non-match excluded)
  assert(all.value().size() == 2);
  assert(all.value()[0].outcome == "high");
  assert(all.value()[1].outcome == "scored");

  // no-match scenario: engine with only a false rule
  DecisionEngine empty_engine{ids};
  auto rid5 = make_id<DecisionTag>(ids, err);
  Rule only_false{rid5, "only-false", 1, [](const DecisionContext&) { return false; }, "never", 5};
  assert(empty_engine.add_rule(only_false).has_value());
  const auto nm = empty_engine.decide(empty_ctx, DecisionPolicy::FirstMatch);
  assert(!nm.has_value());
  assert(nm.error().code == ErrorCode::NotFound);

  // throwing condition treated as non-match
  DecisionEngine throw_engine{ids};
  auto rid6 = make_id<DecisionTag>(ids, err);
  Rule throwing{rid6, "throwing", 1, [](const DecisionContext&) -> bool { throw std::runtime_error{"boom"}; }, "boom", 5};
  assert(throw_engine.add_rule(throwing).has_value());
  const auto tm = throw_engine.decide(empty_ctx, DecisionPolicy::FirstMatch);
  assert(!tm.has_value());
  assert(tm.error().code == ErrorCode::NotFound);

  engine.clear();
  assert(engine.rule_count() == 0);
}
