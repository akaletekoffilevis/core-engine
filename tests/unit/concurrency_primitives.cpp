#include "core/concurrency/Concurrency.hpp"
#include "core/execution/Execution.hpp"

#include <cassert>
#include <future>
#include <thread>

int main() {
  using namespace core;
  using namespace core::concurrency;

  // single worker runs tasks and returns futures
  {
    ThreadPool pool{1};
    auto f1 = pool.submit([]() { return 42; });
    auto f2 = pool.submit([]() { return 7; });
    assert(f1.get() == 42);
    assert(f2.get() == 7);
    assert(pool.worker_count() == 1);
  }

  // multiple workers complete all
  {
    ThreadPool pool{4};
    std::vector<std::future<int>> fs;
    for (int i = 0; i < 100; ++i) {
      fs.push_back(pool.submit([i]() { return i * 2; }));
    }
    for (int i = 0; i < 100; ++i) {
      assert(fs[i].get() == i * 2);
    }
  }

  // semaphore counts
  {
    Semaphore sem{2};
    assert(sem.try_acquire());
    assert(sem.try_acquire());
    assert(!sem.try_acquire());
    sem.release();
    assert(sem.try_acquire());
  }

  // latch countdown unblocks
  {
    Latch latch{2};
    std::thread t1([&]() { latch.count_down(); });
    std::thread t2([&]() { latch.count_down(); });
    latch.wait();
    t1.join();
    t2.join();
    assert(latch.try_wait());
  }

  // atomic counter
  {
    AtomicCounter c;
    assert(c.load() == 0);
    c.increment();
    c.increment();
    assert(c.load() == 2);
    c.decrement();
    assert(c.load() == 1);
  }

  // mutex/lock guard basic
  {
    Mutex m;
    {
      LockGuard<Mutex> g{m};
      (void)g;
    }
  }

  // async executor runs executable
  {
    ManualClock clock;
    SequentialIdGenerator ids;
    core::execution::Executor exec{clock, ids};
    ThreadPool pool{1};
    AsyncExecutor ae{exec, pool};
    auto fut = ae.submit_async([]() { return Result<std::any>::ok(std::any{99}); });
    const auto rec = fut.get();
    assert(rec.has_value());
    assert(rec.value().status == core::execution::ExecutionStatus::Completed);
  }

  return 0;
}
