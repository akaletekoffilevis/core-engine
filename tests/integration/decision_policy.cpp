#include "core/core.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  using namespace core::decisions;

  SequentialIdGenerator ids;
  Error err{};
  DecisionEngine engine{ids};

  const auto r1 = make_id<DecisionTag>(ids, err);
  const auto r2 = make_id<DecisionTag>(ids, err);
  const auto r3 = make_id<DecisionTag>(ids, err);
  assert(err.code == ErrorCode::None);

  Rule high_pri{r1, "high-priority", 10, [](const DecisionContext&) { return true; }, "high", 10};
  Rule high_score{r2, "high-score", 5, [](const DecisionContext&) { return true; }, "scored", 100};
  Rule low{r3, "low", 1, [](const DecisionContext& ctx) {
    auto v = ctx.facts.get("allow");
    return v.has_value() && *v == "yes";
  }, "allowed", 1};
  assert(engine.add_rule(high_pri).has_value());
  assert(engine.add_rule(high_score).has_value());
  assert(engine.add_rule(low).has_value());

  DecisionContext ctx{};
  const auto set_ok = ctx.facts.set("allow", "yes");
  if (!set_ok.has_value()) return 1;

  // FirstMatch picks highest priority
  const auto fm = engine.decide(ctx, DecisionPolicy::FirstMatch);
  assert(fm.has_value());
  assert(fm.value().outcome == "high");
  assert(fm.value().matched_rule == r1);

  // HighestScore picks highest score
  const auto hs = engine.decide(ctx, DecisionPolicy::HighestScore);
  assert(hs.has_value());
  assert(hs.value().outcome == "scored");
  assert(hs.value().matched_rule == r2);

  // decide_all returns all matching in priority order
  const auto all = engine.decide_all(ctx);
  assert(all.has_value());
  assert(all.value().size() == 3);
  assert(all.value()[0].outcome == "high");

  return 0;
}
