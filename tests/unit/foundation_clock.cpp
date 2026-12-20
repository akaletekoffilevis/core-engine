#include "core/common/Clock.hpp"

#include <cassert>

int main() {
  using namespace core;

  ManualClock clock{Timestamp{100}};
  assert(clock.now() == Timestamp{100});

  clock.advance(Timestamp{50});
  assert(clock.now() == Timestamp{150});

  clock.advance(Timestamp{-999});
  assert(clock.now() == Timestamp{150});

  clock.set(Timestamp{500});
  assert(clock.now() == Timestamp{500});

  clock.set(Timestamp{250});
  assert(clock.now() == Timestamp{500});
}
