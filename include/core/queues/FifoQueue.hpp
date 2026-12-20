#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/queues/IQueue.hpp"

#include <cstddef>
#include <deque>
#include <exception>
#include <utility>
#include <vector>

namespace core::queues {

template <typename T>
class FifoQueue final : public IQueue<T> {
 public:
  explicit FifoQueue(std::size_t capacity = 0) noexcept : capacity_{capacity} {}

  [[nodiscard]] VoidResult enqueue(T value) override {
    try {
      if (capacity_ != 0 && items_.size() >= capacity_) {
        return VoidResult::fail(
            make_error(ErrorCode::ResourceUnavailable, "queue is full", "queue is full"));
      }
      items_.push_back(std::move(value));
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "fifo enqueue failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "fifo enqueue failed"));
    }
  }

  [[nodiscard]] Result<T> dequeue() override {
    try {
      if (items_.empty()) {
        return Result<T>::fail(make_error(ErrorCode::NotFound, "queue is empty", "fifo"));
      }
      T value = std::move(items_.front());
      items_.pop_front();
      return Result<T>::ok(std::move(value));
    } catch (const std::exception& exception) {
      return Result<T>::fail(
          make_error(ErrorCode::Internal, "fifo dequeue failed", exception.what()));
    } catch (...) {
      return Result<T>::fail(make_error(ErrorCode::Internal, "fifo dequeue failed"));
    }
  }

  [[nodiscard]] Result<T> peek() const override {
    try {
      if (items_.empty()) {
        return Result<T>::fail(make_error(ErrorCode::NotFound, "queue is empty", "fifo"));
      }
      return Result<T>::ok(items_.front());
    } catch (const std::exception& exception) {
      return Result<T>::fail(
          make_error(ErrorCode::Internal, "fifo peek failed", exception.what()));
    } catch (...) {
      return Result<T>::fail(make_error(ErrorCode::Internal, "fifo peek failed"));
    }
  }

  [[nodiscard]] std::size_t size() const noexcept override { return items_.size(); }
  [[nodiscard]] bool empty() const noexcept override { return items_.empty(); }
  [[nodiscard]] std::size_t capacity() const noexcept override { return capacity_; }

  [[nodiscard]] std::vector<T> snapshot() const override {
    try {
      std::vector<T> result;
      result.reserve(items_.size());
      for (const auto& item : items_) {
        result.push_back(item);
      }
      return result;
    } catch (...) {
      return {};
    }
  }

  void clear() noexcept override {
    try {
      items_.clear();
    } catch (...) {
    }
  }

 private:
  std::size_t capacity_;
  std::deque<T> items_;
};

} // namespace core::queues
