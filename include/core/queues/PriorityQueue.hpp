#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/queues/IQueue.hpp"

#include <cstddef>
#include <exception>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace core::queues {

template <typename T, typename Compare = std::less<T>>
class PriorityQueue final : public IQueue<T> {
 public:
  explicit PriorityQueue(std::size_t capacity = 0)
      : capacity_{capacity}, pq_{Compare{}} {}

  explicit PriorityQueue(Compare compare, std::size_t capacity = 0)
      : capacity_{capacity}, pq_{std::move(compare)} {}

  [[nodiscard]] VoidResult enqueue(T value) override {
    try {
      if (capacity_ != 0 && pq_.size() >= capacity_) {
        return VoidResult::fail(
            make_error(ErrorCode::ResourceUnavailable, "queue is full", "queue is full"));
      }
      pq_.push(std::move(value));
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "priority enqueue failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "priority enqueue failed"));
    }
  }

  [[nodiscard]] Result<T> dequeue() override {
    try {
      if (pq_.empty()) {
        return Result<T>::fail(
            make_error(ErrorCode::NotFound, "queue is empty", "priority"));
      }
      T value = pq_.top();
      pq_.pop();
      return Result<T>::ok(std::move(value));
    } catch (const std::exception& exception) {
      return Result<T>::fail(
          make_error(ErrorCode::Internal, "priority dequeue failed", exception.what()));
    } catch (...) {
      return Result<T>::fail(make_error(ErrorCode::Internal, "priority dequeue failed"));
    }
  }

  [[nodiscard]] Result<T> peek() const override {
    try {
      if (pq_.empty()) {
        return Result<T>::fail(
            make_error(ErrorCode::NotFound, "queue is empty", "priority"));
      }
      return Result<T>::ok(pq_.top());
    } catch (const std::exception& exception) {
      return Result<T>::fail(
          make_error(ErrorCode::Internal, "priority peek failed", exception.what()));
    } catch (...) {
      return Result<T>::fail(make_error(ErrorCode::Internal, "priority peek failed"));
    }
  }

  [[nodiscard]] std::size_t size() const noexcept override { return pq_.size(); }
  [[nodiscard]] bool empty() const noexcept override { return pq_.empty(); }
  [[nodiscard]] std::size_t capacity() const noexcept override { return capacity_; }

  [[nodiscard]] std::vector<T> snapshot() const override {
    try {
      std::vector<T> result;
      auto copy = pq_;
      result.reserve(copy.size());
      while (!copy.empty()) {
        result.push_back(copy.top());
        copy.pop();
      }
      return result;
    } catch (...) {
      return {};
    }
  }

  void clear() noexcept override {
    try {
      while (!pq_.empty()) {
        pq_.pop();
      }
    } catch (...) {
    }
  }

 private:
  std::size_t capacity_;
  std::priority_queue<T, std::vector<T>, Compare> pq_;
};

} // namespace core::queues
