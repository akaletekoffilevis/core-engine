#include "core/common/Constraint.hpp"
#include "core/common/Metadata.hpp"

#include <cassert>

int main() {
  using namespace core;

  Metadata metadata;
  assert(metadata.set("zone", "A").has_value());
  assert(metadata.set("priority", "high").has_value());
  assert(metadata.size() == 2);
  assert(metadata.contains("zone"));
  assert(!metadata.contains("missing"));

  const auto zone = metadata.get("zone");
  assert(zone.has_value());
  assert(*zone == "A");
  assert(!metadata.get("missing").has_value());

  auto empty = metadata.set("", "x");
  assert(!empty.has_value());
  assert(empty.error().code == ErrorCode::ValidationFailed);

  auto duplicate = metadata.set("zone", "B");
  assert(!duplicate.has_value());
  assert(duplicate.error().code == ErrorCode::AlreadyExists);

  ConstraintSet constraints;
  assert(constraints.add(Constraint{"zone", "A"}).has_value());
  assert(constraints.add(Constraint{"priority", "low"}).has_value());
  assert(!constraints.satisfied_by(metadata));

  ConstraintSet feasible;
  assert(feasible.add(Constraint{"zone", "A"}).has_value());
  assert(feasible.add(Constraint{"priority", "high"}).has_value());
  assert(feasible.satisfied_by(metadata));

  metadata.clear();
  assert(metadata.size() == 0);
  assert(!feasible.satisfied_by(metadata));
}
