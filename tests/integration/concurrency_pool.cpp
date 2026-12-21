#include "core/core.hpp"

#include <cassert>
#include <future>
#include <vector>

int main() {
  using namespace core;
  using namespace core::concurrency;

  ThreadPool pool{4};
  std::vector<std::future<int>> futures;
  for (int i = 0; i < 50; ++i) {
    futures.push_back(pool.submit([i]() { return i * i; }));
  }
  for (int i = 0; i < 50; ++i) {
    assert(futures[i].get() == i * i);
  }
  assert(pool.worker_count() == 4);

  return 0;
}
