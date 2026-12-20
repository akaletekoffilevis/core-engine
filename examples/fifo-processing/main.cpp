#include "core/core.hpp"

#include <iostream>

int main() {
  using namespace core;
  using namespace core::queues;

  FifoQueue<int> queue{4};
  for (int value : {10, 20, 30}) {
    const auto enqueued = queue.enqueue(value);
    if (!enqueued.has_value()) {
      std::cerr << "enqueue failed: " << to_string(enqueued.error().code) << '\n';
      return 1;
    }
  }

  while (!queue.empty()) {
    const auto value = queue.dequeue();
    if (!value.has_value()) {
      std::cerr << "dequeue failed: " << to_string(value.error().code) << '\n';
      return 1;
    }
    std::cout << "dequeued: " << value.value() << '\n';
  }
  std::cout << "remaining: " << queue.size() << '\n';
  return 0;
}
