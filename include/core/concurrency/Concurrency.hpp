#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/execution/Execution.hpp"

#include <atomic>
#include <barrier>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <latch>
#include <memory>
#include <mutex>
#include <semaphore>
#include <shared_mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace core::concurrency {

// --- ThreadPool ---

class ThreadPool {
 public:
  explicit ThreadPool(std::size_t workers = 1) {
    if (workers == 0) workers = 1;
    std::vector<std::thread> tmp;
    tmp.reserve(workers);
    try {
      for (std::size_t i = 0; i < workers; ++i) {
        tmp.emplace_back([this]() { worker_loop(); });
      }
    } catch (...) {
      for (auto& t : tmp) {
        if (t.joinable()) t.join();
      }
      throw;
    }
    workers_ = std::move(tmp);
  }

  ~ThreadPool() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stop_ = true;
    }
    cv_.notify_all();
    for (auto& t : workers_) {
      if (t.joinable()) t.join();
    }
  }

  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;
  ThreadPool(ThreadPool&&) = delete;
  ThreadPool& operator=(ThreadPool&&) = delete;

  template <typename F>
  auto submit(F&& f) -> std::future<decltype(f())> {
    using R = decltype(f());
    auto task = std::make_shared<std::packaged_task<R()>>(std::forward<F>(f));
    std::future<R> result = task->get_future();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (stop_) {
        throw std::runtime_error("thread pool is stopped");
      }
      tasks_.emplace_back([task]() { (*task)(); });
    }
    cv_.notify_one();
    return result;
  }

  [[nodiscard]] std::size_t worker_count() const noexcept { return workers_.size(); }

 private:
  void worker_loop() {
    while (true) {
      std::function<void()> task;
      {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this]() { return stop_ || !tasks_.empty(); });
        if (stop_ && tasks_.empty()) {
          return;
        }
        task = std::move(tasks_.front());
        tasks_.pop_front();
      }
      try {
        task();
      } catch (...) {
        // packaged_task captures exceptions into the future
      }
    }
  }

  std::vector<std::thread> workers_;
  std::mutex mutex_;
  std::condition_variable cv_;
  std::deque<std::function<void()>> tasks_;
  bool stop_{false};
};

// --- AsyncExecutor ---

class AsyncExecutor {
 public:
  AsyncExecutor(core::execution::Executor& executor, ThreadPool& pool)
      : executor_{executor}, pool_{pool} {}

  [[nodiscard]] std::future<core::Result<core::execution::ExecutionRecord>> submit_async(
      core::execution::Executable executable) {
    auto id_result = executor_.submit(std::move(executable));
    if (!id_result.has_value()) {
      std::promise<core::Result<core::execution::ExecutionRecord>> p;
      try {
        p.set_value(core::Result<core::execution::ExecutionRecord>::fail(id_result.error()));
      } catch (...) {
      }
      return p.get_future();
    }
    core::ExecutionId id = id_result.value();
    return pool_.submit([&executor = executor_, id]() -> core::Result<core::execution::ExecutionRecord> {
      while (true) {
        auto st = executor.status(id);
        if (!st.has_value()) {
          return core::Result<core::execution::ExecutionRecord>::fail(st.error());
        }
        if (st.value() == core::execution::ExecutionStatus::Completed ||
            st.value() == core::execution::ExecutionStatus::Failed ||
            st.value() == core::execution::ExecutionStatus::Cancelled) {
          break;
        }
        auto r = executor.run_one();
        if (!r.has_value()) {
          break;
        }
      }
      return executor.record(id);
    });
  }

 private:
  core::execution::Executor& executor_;
  ThreadPool& pool_;
};

// --- Sync primitives (thin wrappers) ---

using Mutex = std::mutex;
using SharedMutex = std::shared_mutex;

template <typename M>
using LockGuard = std::lock_guard<M>;

template <typename M>
using SharedLockGuard = std::shared_lock<M>;

using ConditionVariable = std::condition_variable;

using Semaphore = std::counting_semaphore<>;
using Latch = std::latch;
using Barrier = std::barrier<>;

class AtomicCounter {
 public:
  explicit AtomicCounter(std::size_t initial = 0) noexcept : value_{initial} {}

  void increment() noexcept { value_.fetch_add(1); }
  void decrement() noexcept { value_.fetch_sub(1); }
  [[nodiscard]] std::size_t load() const noexcept { return value_.load(); }

 private:
  std::atomic<std::size_t> value_;
};

} // namespace core::concurrency
