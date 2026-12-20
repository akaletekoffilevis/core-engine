#include "core/queues/IQueue.hpp"
#include "core/queues/PriorityQueue.hpp"

#include <cassert>
#include <functional>
#include <vector>

int main() {
  using namespace core;
  using namespace core::queues;

  PriorityQueue<int> q;
  assert(q.enqueue(3).has_value());
  assert(q.enqueue(1).has_value());
  assert(q.enqueue(2).has_value());
  assert(q.size() == 3);

  const auto first = q.dequeue();
  assert(first.has_value());
  assert(first.value() == 3);
  const auto second = q.dequeue();
  assert(second.has_value());
  assert(second.value() == 2);
  const auto third = q.dequeue();
  assert(third.has_value());
  assert(third.value() == 1);
  assert(q.empty());

  const auto empty_dequeue = q.dequeue();
  assert(!empty_dequeue.has_value());
  assert(empty_dequeue.error().code == ErrorCode::NotFound);

  const auto empty_peek = q.peek();
  assert(!empty_peek.has_value());
  assert(empty_peek.error().code == ErrorCode::NotFound);

  PriorityQueue<int, std::greater<int>> min_heap{std::greater<int>{}, 0};
  assert(min_heap.enqueue(3).has_value());
  assert(min_heap.enqueue(1).has_value());
  assert(min_heap.enqueue(2).has_value());
  const auto m1 = min_heap.dequeue();
  assert(m1.has_value() && m1.value() == 1);
  const auto m2 = min_heap.dequeue();
  assert(m2.has_value() && m2.value() == 2);
  const auto m3 = min_heap.dequeue();
  assert(m3.has_value() && m3.value() == 3);

  PriorityQueue<int> bounded{2};
  assert(bounded.enqueue(5).has_value());
  assert(bounded.enqueue(7).has_value());
  auto full = bounded.enqueue(9);
  assert(!full.has_value());
  assert(full.error().code == ErrorCode::ResourceUnavailable);
  assert(full.error().detail == "queue is full");

  PriorityQueue<int> snap;
  snap.enqueue(4);
  snap.enqueue(7);
  snap.enqueue(1);
  const auto s = snap.snapshot();
  assert(s.size() == 3);
  assert(s[0] == 7);

  snap.clear();
  assert(snap.empty());

  PriorityQueue<int> unbounded{0};
  for (int i = 0; i < 1000; ++i) {
    assert(unbounded.enqueue(i).has_value());
  }
  assert(unbounded.size() == 1000);

  const auto peeked = [&]() {
    PriorityQueue<int> p;
    p.enqueue(5);
    p.enqueue(9);
    return p.peek();
  }();
  assert(peeked.has_value());
  assert(peeked.value() == 9);
}
