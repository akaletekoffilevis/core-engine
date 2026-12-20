#include "core/common/Constraint.hpp"

#include <cassert>

int main() {
  using namespace core;

  ConstraintSet constraints;
  assert(constraints.add(Constraint{"zone", "A"}).has_value());

  auto duplicate = constraints.add(Constraint{"zone", "B"});
  assert(!duplicate.has_value());
  assert(duplicate.error().code == ErrorCode::AlreadyExists);
  assert(duplicate.error().detail == "zone");
  assert(constraints.size() == 1);

  auto empty = constraints.add(Constraint{"", "value"});
  assert(!empty.has_value());
  assert(empty.error().code == ErrorCode::ValidationFailed);
}
