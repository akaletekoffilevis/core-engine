#include "core/queues/FifoQueue.hpp"
#include "core/queues/IQueue.hpp"

#include <cassert>
#include <vector>

int main() {
  using namespace core;
  using namespace core::queues;

  FifoQueue<int> q{2};
  assert(q.capacity() == 2);
  assert(q.empty());
  assert(q.size() == 0);

  assert(q.enqueue(10).has_value());
  assert(q.enqueue(20).has_value());
  assert(q.size() == 2);
  assert(!q.empty());

  auto full = q.enqueue(30);
  assert(!full.has_value());
  assert(full.error().code == ErrorCode::ResourceUnavailable);
  assert(full.error().detail == "queue is full");
  assert(q.size() == 2);

  const auto peeked = q.peek();
  assert(peeked.has_value());
  assert(peeked.value() == 10);
  assert(q.size() == 2);

  const auto first = q.dequeue();
  assert(first.has_value());
  assert(first.value() == 10);
  assert(q.size() == 1);

  const auto second = q.dequeue();
  assert(second.has_value());
  assert(second.value() == 20);
  assert(q.empty());

  const auto empty_dequeue = q.dequeue();
  assert(!empty_dequeue.has_value());
  assert(empty_dequeue.error().code == ErrorCode::NotFound);

  const auto empty_peek = q.peek();
  assert(!empty_peek.has_value());
  assert(empty_peek.error().code == ErrorCode::NotFound);

  q.enqueue(1);
  q.enqueue(2);
  q.clear();
  assert(q.empty());
  assert(q.size() == 0);

  FifoQueue<int> unbounded{0};
  for (int i = 0; i < 1000; ++i) {
    assert(unbounded.enqueue(i).has_value());
  }
  assert(unbounded.size() == 1000);
  assert(unbounded.capacity() == 0);

  FifoQueue<int> snap{4};
  snap.enqueue(1);
  snap.enqueue(2);
  snap.enqueue(3);
  const auto s = snap.snapshot();
  assert((s == std::vector<int>{1, 2, 3}));
}
