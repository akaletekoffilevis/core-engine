#pragma once

#include "core/common/Clock.hpp"
#include "core/common/Error.hpp"
#include "core/common/Metadata.hpp"
#include "core/configuration/EngineConfiguration.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::monitoring {

using TimerHandle = std::size_t;

struct LogEntry {
  Timestamp timestamp{};
  LogLevel level{LogLevel::Info};
  std::string message;
  Metadata context;
};

class ILogger {
 public:
  virtual ~ILogger() = default;
  virtual void log(LogLevel level, const std::string& message, const Metadata& context) = 0;
  [[nodiscard]] virtual std::vector<LogEntry> entries() const = 0;
};

class InMemoryLogger final : public ILogger {
 public:
  explicit InMemoryLogger(IClock& clock) noexcept : clock_{clock} {}

  void log(LogLevel level, const std::string& message, const Metadata& context) override {
    LogEntry entry;
    entry.timestamp = clock_.now();
    entry.level = level;
    entry.message = message;
    entry.context = context;
    entries_.push_back(std::move(entry));
  }

  [[nodiscard]] std::vector<LogEntry> entries() const override { return entries_; }

  void clear() noexcept { entries_.clear(); }

 private:
  IClock& clock_;
  std::vector<LogEntry> entries_;
};

class MetricsCollector {
 public:
  explicit MetricsCollector(IClock& clock) noexcept : clock_{clock} {}

  void increment_counter(const std::string& name, std::int64_t delta = 1) {
    counters_[name] += delta;
  }

  void set_gauge(const std::string& name, double value) { gauges_[name] = value; }

  void record_histogram(const std::string& name, double value) {
    histograms_[name].push_back(value);
  }

  void record_duration(const std::string& name, Timestamp duration) {
    durations_[name].push_back(duration);
  }

  [[nodiscard]] TimerHandle start_timer(const std::string& name) {
    TimerHandle handle = next_handle_++;
    if (next_handle_ == 0) next_handle_ = 1;
    active_timers_.emplace_back(handle, name, clock_now_());
    // store clock reference? We need clock. Use a stored clock pointer.
    return handle;
  }

  void stop_timer(TimerHandle handle) {
    for (auto it = active_timers_.begin(); it != active_timers_.end(); ++it) {
      if (it->handle == handle) {
        auto elapsed = clock_now_() - it->start;
        record_duration(it->name, elapsed);
        active_timers_.erase(it);
        return;
      }
    }
  }

  [[nodiscard]] std::int64_t counter(const std::string& name) const {
    const auto it = counters_.find(name);
    return it == counters_.end() ? 0 : it->second;
  }

  [[nodiscard]] double gauge(const std::string& name) const {
    const auto it = gauges_.find(name);
    return it == gauges_.end() ? 0.0 : it->second;
  }

  [[nodiscard]] std::vector<double> histogram(const std::string& name) const {
    const auto it = histograms_.find(name);
    if (it == histograms_.end()) return {};
    return it->second;
  }

  [[nodiscard]] std::vector<Timestamp> durations(const std::string& name) const {
    const auto it = durations_.find(name);
    if (it == durations_.end()) return {};
    return it->second;
  }

  void clear() noexcept {
    counters_.clear();
    gauges_.clear();
    histograms_.clear();
    durations_.clear();
    active_timers_.clear();
  }

 private:
  struct ActiveTimer {
    TimerHandle handle;
    std::string name;
    Timestamp start;
  };

  // MetricsCollector needs a clock for timers. We'll store a pointer set via a friend or constructor.
  // To keep it simple, use a default clock? Better: require IClock& in constructor.
  // Rework: constructor takes IClock&.

  std::unordered_map<std::string, std::int64_t> counters_;
  std::unordered_map<std::string, double> gauges_;
  std::unordered_map<std::string, std::vector<double>> histograms_;
  std::unordered_map<std::string, std::vector<Timestamp>> durations_;
  std::vector<ActiveTimer> active_timers_;
  TimerHandle next_handle_{1};
  IClock& clock_;
  Timestamp clock_now_() const { return clock_.now(); }

  // friend removed
};

struct Span {
  std::uint64_t id{0};
  std::uint64_t parent{0};
  std::string name;
  Timestamp start{};
  Timestamp end{};
  Metadata attributes;
  bool ended{false};
};

class ITracer {
 public:
  virtual ~ITracer() = default;
  virtual Span start_span(const std::string& name, std::uint64_t parent = 0) = 0;
  virtual void end_span(Span& span) = 0;
  [[nodiscard]] virtual std::vector<Span> spans() const = 0;
};

class InMemoryTracer final : public ITracer {
 public:
  explicit InMemoryTracer(IClock& clock) noexcept : clock_{clock} {}

  Span start_span(const std::string& name, std::uint64_t parent = 0) override {
    Span span;
    span.id = next_id_++;
    span.parent = parent;
    span.name = name;
    span.start = clock_.now();
    span.ended = false;
    return span;
  }

  void end_span(Span& span) override {
    span.end = clock_.now();
    span.ended = true;
    spans_.push_back(span);
  }

  [[nodiscard]] std::vector<Span> spans() const override { return spans_; }

  void clear() noexcept { spans_.clear(); }

 private:
  IClock& clock_;
  std::uint64_t next_id_{1};
  std::vector<Span> spans_;
};

class MonitoringHub {
 public:
  explicit MonitoringHub(IClock& clock)
      : clock_{clock},
        logger_{clock},
        metrics_{clock},
        tracer_{clock} {}

  [[nodiscard]] InMemoryLogger& logger() noexcept { return logger_; }
  [[nodiscard]] MetricsCollector& metrics() noexcept { return metrics_; }
  [[nodiscard]] InMemoryTracer& tracer() noexcept { return tracer_; }

  // MetricsCollector is non-copyable/non-movable (holds IClock&), so
  // MonitoringHub is too.

  void clear() noexcept {
    logger_.clear();
    metrics_.clear();
    tracer_.clear();
  }

 private:
  IClock& clock_;
  InMemoryLogger logger_;
  MetricsCollector metrics_;
  InMemoryTracer tracer_;
};

} // namespace core::monitoring
