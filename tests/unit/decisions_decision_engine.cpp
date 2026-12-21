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

  // tie-break: equal priority -> registration order (FirstMatch)
  DecisionEngine tie_engine{ids};
  auto t1 = make_id<DecisionTag>(ids, err);
  auto t2 = make_id<DecisionTag>(ids, err);
  assert(err.code == ErrorCode::None);
  Rule ta{t1, "first", 5, [](const DecisionContext&) { return true; }, "A", 1};
  Rule tb{t2, "second", 5, [](const DecisionContext&) { return true; }, "B", 1};
  assert(tie_engine.add_rule(ta).has_value());
  assert(tie_engine.add_rule(tb).has_value());
  const auto tie_fm = tie_engine.decide(empty_ctx, DecisionPolicy::FirstMatch);
  assert(tie_fm.has_value());
  assert(tie_fm.value().outcome == "A");

  // tie-break: equal score+priority -> registration order (HighestScore)
  const auto tie_hs = tie_engine.decide(empty_ctx, DecisionPolicy::HighestScore);
  assert(tie_hs.has_value());
  assert(tie_hs.value().outcome == "A");

  // decide_all: empty when no matches
  DecisionEngine none_engine{ids};
  auto tn = make_id<DecisionTag>(ids, err);
  Rule never{tn, "never", 1, [](const DecisionContext&) { return false; }, "never", 1};
  assert(none_engine.add_rule(never).has_value());
  const auto none_all = none_engine.decide_all(empty_ctx);
  assert(none_all.has_value());
  assert(none_all.value().empty());

  // decide_all: excludes throwing condition
  DecisionEngine throw_all_engine{ids};
  auto tthrow = make_id<DecisionTag>(ids, err);
  Rule throwing_all{tthrow, "throwing", 1, [](const DecisionContext&) -> bool { throw std::runtime_error{"x"}; }, "boom", 1};
  Rule ok_all{make_id<DecisionTag>(ids, err), "ok", 1, [](const DecisionContext&) { return true; }, "ok", 1};
  assert(throw_all_engine.add_rule(throwing_all).has_value());
  assert(throw_all_engine.add_rule(ok_all).has_value());
  const auto ta_all = throw_all_engine.decide_all(empty_ctx);
  assert(ta_all.has_value());
  assert(ta_all.value().size() == 1);
  assert(ta_all.value()[0].outcome == "ok");

  engine.clear();
  assert(engine.rule_count() == 0);
}
