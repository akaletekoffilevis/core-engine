#include "core/core.hpp"
#include <chrono>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using bench_clock = std::chrono::steady_clock;

template <typename F>
double measure_ms(F&& fn, int iterations) {
  const auto start = bench_clock::now();
  for (int i = 0; i < iterations; ++i) fn();
  const auto end = bench_clock::now();
  return std::chrono::duration<double, std::milli>(end - start).count() / iterations;
}

int main() {
  using namespace core;
  using namespace core::events;
  using namespace core::states;
  using namespace core::scheduling;

  // Event bus: enqueue + flush of a single event
  {
    ManualClock clk;
    SequentialIdGenerator ids;
    EventBus bus(clk, ids);
    const auto type = EventType::make("bench.event").value();
    struct Payload { int x; };
    // Use a simple handler via TypedEventHandler with a trivial payload
    // We'll measure enqueue+flush only (handler no-op)
    struct E { int v; };
    const auto t = EventType::make("bench.e").value();
    auto handler = std::make_shared<TypedEventHandler<E>>(
        t, [](const E&) { return VoidResult::ok({}); });
    bus.registry().subscribe(t, handler);

    const int N = 100000;
    const double ms = measure_ms([&] {
      (void)bus.enqueue<E>(t, E{1});
      (void)bus.flush();
    }, N);
    std::cout << "event_enqueue_flush_ms=" << ms << " (iters=" << N << ")\n";
  }

  // State machine: transition
  {
    SequentialIdGenerator ids;
    Error err{};
    const auto a = make_id<StateTag>(ids, err);
    const auto b = make_id<StateTag>(ids, err);
    StateMachine sm;
    sm.add_state(a, "a");
    sm.add_state(b, "b");
    sm.set_initial(a);
    sm.add_transition(a, b, [] { return true; });

    const int N = 1000000;
    const double ms = measure_ms([&] {
      (void)sm.transition(b);
      (void)sm.reset();
    }, N);
    std::cout << "state_transition_reset_ms=" << ms << " (iters=" << N << ")\n";
  }

  // Scheduling: dependency schedule of 4 tasks
  {
    DependencyScheduler scheduler;
    const int N = 100000;
    const double ms = measure_ms([&] {
      (void)scheduler.schedule({
          ScheduledTask{TaskId{1}, 1, {}},
          ScheduledTask{TaskId{2}, 5, {TaskId{1}}},
          ScheduledTask{TaskId{3}, 2, {TaskId{1}}},
          ScheduledTask{TaskId{4}, 9, {TaskId{2}, TaskId{3}}},
      });
    }, N);
    std::cout << "schedule_4tasks_ms=" << ms << " (iters=" << N << ")\n";
  }

  return 0;
}