#pragma once

#include "core/common/Clock.hpp"
#include "core/common/Error.hpp"
#include "core/common/Metadata.hpp"
#include "core/configuration/EngineConfiguration.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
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
    try {
      LogEntry entry;
      entry.timestamp = clock_.now();
      entry.level = level;
      entry.message = message;
      entry.context = context;
      entries_.push_back(std::move(entry));
    } catch (...) {
    }
  }

  [[nodiscard]] std::vector<LogEntry> entries() const override {
    try {
      return entries_;
    } catch (...) {
      return {};
    }
  }

  void clear() noexcept {
    try {
      entries_.clear();
    } catch (...) {
    }
  }

 private:
  IClock& clock_;
  std::vector<LogEntry> entries_;
};

class MetricsCollector {
 public:
  explicit MetricsCollector(IClock& clock) noexcept : clock_{clock} {}

  void increment_counter(const std::string& name, std::int64_t delta = 1) {
    try {
      counters_[name] += delta;
    } catch (...) {
    }
  }

  void set_gauge(const std::string& name, double value) {
    try {
      gauges_[name] = value;
    } catch (...) {
    }
  }

  void record_histogram(const std::string& name, double value) {
    try {
      histograms_[name].push_back(value);
    } catch (...) {
    }
  }

  void record_duration(const std::string& name, Timestamp duration) {
    try {
      durations_[name].push_back(duration);
    } catch (...) {
    }
  }

  [[nodiscard]] TimerHandle start_timer(const std::string& name) {
    try {
      TimerHandle handle = next_handle_++;
      if (next_handle_ == 0) next_handle_ = 1;
      ActiveTimer timer;
      timer.handle = handle;
      timer.name = name;
      timer.start = clock_.now();
      active_timers_.push_back(std::move(timer));
      return handle;
    } catch (...) {
      return 0;
    }
  }

  void stop_timer(TimerHandle handle) {
    try {
      for (auto it = active_timers_.begin(); it != active_timers_.end(); ++it) {
        if (it->handle == handle) {
          auto elapsed = clock_.now() - it->start;
          if (elapsed < Timestamp{0}) elapsed = Timestamp{0};
          record_duration(it->name, elapsed);
          active_timers_.erase(it);
          return;
        }
      }
    } catch (...) {
    }
  }

  [[nodiscard]] std::int64_t counter(const std::string& name) const {
    try {
      const auto it = counters_.find(name);
      return it == counters_.end() ? 0 : it->second;
    } catch (...) {
      return 0;
    }
  }

  [[nodiscard]] double gauge(const std::string& name) const {
    try {
      const auto it = gauges_.find(name);
      return it == gauges_.end() ? 0.0 : it->second;
    } catch (...) {
      return 0.0;
    }
  }

  [[nodiscard]] std::vector<double> histogram(const std::string& name) const {
    try {
      const auto it = histograms_.find(name);
      if (it == histograms_.end()) return {};
      return it->second;
    } catch (...) {
      return {};
    }
  }

  [[nodiscard]] std::vector<Timestamp> durations(const std::string& name) const {
    try {
      const auto it = durations_.find(name);
      if (it == durations_.end()) return {};
      return it->second;
    } catch (...) {
      return {};
    }
  }

  void clear() noexcept {
    try {
      counters_.clear();
      gauges_.clear();
      histograms_.clear();
      durations_.clear();
      active_timers_.clear();
      next_handle_ = 1;
    } catch (...) {
    }
  }

 private:
  struct ActiveTimer {
    TimerHandle handle{0};
    std::string name;
    Timestamp start{};
  };

  IClock& clock_;
  std::unordered_map<std::string, std::int64_t> counters_;
  std::unordered_map<std::string, double> gauges_;
  std::unordered_map<std::string, std::vector<double>> histograms_;
  std::unordered_map<std::string, std::vector<Timestamp>> durations_;
  std::vector<ActiveTimer> active_timers_;
  TimerHandle next_handle_{1};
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
    try {
      Span span;
      span.id = next_id_++;
      if (next_id_ == 0) next_id_ = 1;
      span.parent = parent;
      span.name = name;
      span.start = clock_.now();
      span.ended = false;
      return span;
    } catch (...) {
      Span span;
      return span;
    }
  }

  void end_span(Span& span) override {
    try {
      if (span.ended) return;
      span.end = clock_.now();
      span.ended = true;
      spans_.push_back(span);
    } catch (...) {
    }
  }

  [[nodiscard]] std::vector<Span> spans() const override {
    try {
      return spans_;
    } catch (...) {
      return {};
    }
  }

  void clear() noexcept {
    try {
      spans_.clear();
      next_id_ = 1;
    } catch (...) {
    }
  }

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

  void clear() noexcept {
    try {
      logger_.clear();
      metrics_.clear();
      tracer_.clear();
    } catch (...) {
    }
  }

 private:
  IClock& clock_;
  InMemoryLogger logger_;
  MetricsCollector metrics_;
  InMemoryTracer tracer_;
};

} // namespace core::monitoring
