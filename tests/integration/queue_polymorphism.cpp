#include "core/core.hpp"

#include <cassert>
#include <memory>

int main() {
  using namespace core;
  using namespace core::queues;

  // FIFO
  {
    FifoQueue<int> concrete{4};
    IQueue<int>* q = &concrete;
    assert(q->enqueue(1).has_value());
    assert(q->enqueue(2).has_value());
    assert(q->enqueue(3).has_value());
    assert(q->dequeue().value() == 1);
    assert(q->dequeue().value() == 2);
    assert(q->dequeue().value() == 3);
  }

  // LIFO
  {
    LifoQueue<int> concrete{4};
    IQueue<int>* q = &concrete;
    assert(q->enqueue(1).has_value());
    assert(q->enqueue(2).has_value());
    assert(q->enqueue(3).has_value());
    assert(q->dequeue().value() == 3);
    assert(q->dequeue().value() == 2);
    assert(q->dequeue().value() == 1);
  }

  // Priority (max-heap)
  {
    PriorityQueue<int> concrete{4};
    IQueue<int>* q = &concrete;
    assert(q->enqueue(1).has_value());
    assert(q->enqueue(3).has_value());
    assert(q->enqueue(2).has_value());
    assert(q->dequeue().value() == 3);
    assert(q->dequeue().value() == 2);
    assert(q->dequeue().value() == 1);
  }

  // Empty dequeue through base pointer
  {
    FifoQueue<int> concrete{2};
    IQueue<int>* q = &concrete;
    const auto r = q->dequeue();
    assert(!r.has_value());
    assert(r.error().code == ErrorCode::NotFound);
  }

  // Full queue through base pointer
  {
    LifoQueue<int> concrete{1};
    IQueue<int>* q = &concrete;
    assert(q->enqueue(42).has_value());
    const auto r = q->enqueue(7);
    assert(!r.has_value());
    assert(r.error().code == ErrorCode::ResourceUnavailable);
  }

  return 0;
}
