#include "core/common/Error.hpp"
#include "core/common/Result.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;

  auto bad = make_error(ErrorCode::InvalidArgument, "capacity must be > 0", "queue=orders");
  assert(is_error(bad.code));
  assert(bad.code == ErrorCode::InvalidArgument);
  assert(bad.message == "capacity must be > 0");
  assert(bad.detail == "queue=orders");

  auto ok = Result<int>::ok(42);
  assert(ok.has_value());
  assert(static_cast<bool>(ok));
  assert(ok.value() == 42);

  auto fail = Result<int>::fail(bad);
  assert(!fail.has_value());
  assert(!static_cast<bool>(fail));
  assert(fail.error().code == ErrorCode::InvalidArgument);
}
