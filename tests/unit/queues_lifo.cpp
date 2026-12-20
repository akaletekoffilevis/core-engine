#include "core/queues/IQueue.hpp"
#include "core/queues/LifoQueue.hpp"

#include <cassert>
#include <vector>

int main() {
  using namespace core;
  using namespace core::queues;

  LifoQueue<int> q{2};
  assert(q.capacity() == 2);
  assert(q.empty());

  assert(q.enqueue(10).has_value());
  assert(q.enqueue(20).has_value());
  assert(q.size() == 2);

  auto full = q.enqueue(30);
  assert(!full.has_value());
  assert(full.error().code == ErrorCode::ResourceUnavailable);
  assert(full.error().detail == "queue is full");

  const auto peeked = q.peek();
  assert(peeked.has_value());
  assert(peeked.value() == 20);

  const auto first = q.dequeue();
  assert(first.has_value());
  assert(first.value() == 20);

  const auto second = q.dequeue();
  assert(second.has_value());
  assert(second.value() == 10);
  assert(q.empty());

  const auto empty_dequeue = q.dequeue();
  assert(!empty_dequeue.has_value());
  assert(empty_dequeue.error().code == ErrorCode::NotFound);

  q.enqueue(1);
  q.enqueue(2);
  q.clear();
  assert(q.empty());

  LifoQueue<int> snap{4};
  snap.enqueue(1);
  snap.enqueue(2);
  snap.enqueue(3);
  const auto s = snap.snapshot();
  assert((s == std::vector<int>{3, 2, 1}));

  LifoQueue<int> unbounded{0};
  for (int i = 0; i < 1000; ++i) {
    assert(unbounded.enqueue(i).has_value());
  }
  assert(unbounded.size() == 1000);
}
