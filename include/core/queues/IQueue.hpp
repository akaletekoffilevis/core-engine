#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <vector>

namespace core::queues {

template <typename T>
class IQueue {
 public:
  virtual ~IQueue() = default;

  [[nodiscard]] virtual VoidResult enqueue(T value) = 0;
  [[nodiscard]] virtual Result<T> dequeue() = 0;
  [[nodiscard]] virtual Result<T> peek() const = 0;

  [[nodiscard]] virtual std::size_t size() const noexcept = 0;
  [[nodiscard]] virtual bool empty() const noexcept = 0;
  [[nodiscard]] virtual std::size_t capacity() const noexcept = 0;

  [[nodiscard]] virtual std::vector<T> snapshot() const = 0;
  virtual void clear() noexcept = 0;
};

} // namespace core::queues
