#pragma once

#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Result.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace core::scheduling {

struct ScheduledTask {
  TaskId id{};
  int priority{0};
  std::vector<TaskId> dependencies;
};

class IScheduler {
 public:
  virtual ~IScheduler() = default;
  [[nodiscard]] virtual Result<std::vector<TaskId>> schedule(
      const std::vector<ScheduledTask>& tasks) = 0;
};

class FifoScheduler final : public IScheduler {
 public:
  [[nodiscard]] Result<std::vector<TaskId>> schedule(
      const std::vector<ScheduledTask>& tasks) override {
    try {
      // duplicate check
      std::unordered_set<TaskId, IdentifierHash<TaskTag>> seen;
      for (const auto& t : tasks) {
        if (!seen.insert(t.id).second) {
          return Result<std::vector<TaskId>>::fail(
              make_error(ErrorCode::AlreadyExists, "duplicate task id"));
        }
      }
      std::vector<TaskId> result;
      result.reserve(tasks.size());
      for (const auto& t : tasks) {
        result.push_back(t.id);
      }
      return Result<std::vector<TaskId>>::ok(std::move(result));
    } catch (const std::exception& exception) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "fifo schedule failed", exception.what()));
    } catch (...) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "fifo schedule failed"));
    }
  }
};

class PriorityScheduler final : public IScheduler {
 public:
  [[nodiscard]] Result<std::vector<TaskId>> schedule(
      const std::vector<ScheduledTask>& tasks) override {
    try {
      std::unordered_set<TaskId, IdentifierHash<TaskTag>> seen;
      for (const auto& t : tasks) {
        if (!seen.insert(t.id).second) {
          return Result<std::vector<TaskId>>::fail(
              make_error(ErrorCode::AlreadyExists, "duplicate task id"));
        }
      }
      std::vector<std::size_t> order(tasks.size());
      for (std::size_t i = 0; i < tasks.size(); ++i) order[i] = i;
      std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (tasks[a].priority != tasks[b].priority) {
          return tasks[a].priority > tasks[b].priority;
        }
        return tasks[a].id.value < tasks[b].id.value;
      });
      std::vector<TaskId> result;
      result.reserve(tasks.size());
      for (auto idx : order) {
        result.push_back(tasks[idx].id);
      }
      return Result<std::vector<TaskId>>::ok(std::move(result));
    } catch (const std::exception& exception) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "priority schedule failed", exception.what()));
    } catch (...) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "priority schedule failed"));
    }
  }
};

class DependencyScheduler final : public IScheduler {
 public:
  [[nodiscard]] Result<std::vector<TaskId>> schedule(
      const std::vector<ScheduledTask>& tasks) override {
    try {
      // duplicate check
      std::unordered_set<TaskId, IdentifierHash<TaskTag>> seen;
      for (const auto& t : tasks) {
        if (!seen.insert(t.id).second) {
          return Result<std::vector<TaskId>>::fail(
              make_error(ErrorCode::AlreadyExists, "duplicate task id"));
        }
      }
      // build id -> index map
      std::unordered_map<TaskId, std::size_t, IdentifierHash<TaskTag>> index;
      for (std::size_t i = 0; i < tasks.size(); ++i) {
        index[tasks[i].id] = i;
      }
      // validate dependencies
      for (const auto& t : tasks) {
        for (const auto& dep : t.dependencies) {
          if (index.find(dep) == index.end()) {
            return Result<std::vector<TaskId>>::fail(
                make_error(ErrorCode::NotFound, "unknown dependency"));
          }
        }
      }
      // in-degree
      std::vector<std::size_t> in_degree(tasks.size(), 0);
      std::vector<std::vector<std::size_t>> dependents(tasks.size());
      for (std::size_t i = 0; i < tasks.size(); ++i) {
        for (const auto& dep : tasks[i].dependencies) {
          in_degree[i]++;
          dependents[index[dep]].push_back(i);
        }
      }
      // ready set: tasks with in_degree 0
      std::vector<std::size_t> ready;
      for (std::size_t i = 0; i < tasks.size(); ++i) {
        if (in_degree[i] == 0) ready.push_back(i);
      }
      std::vector<TaskId> result;
      result.reserve(tasks.size());
      while (!ready.empty()) {
        // pick highest priority, then lowest id
        std::size_t best = 0;
        for (std::size_t i = 1; i < ready.size(); ++i) {
          const auto& a = tasks[ready[best]];
          const auto& b = tasks[ready[i]];
          bool b_better = false;
          if (b.priority > a.priority) b_better = true;
          else if (b.priority == a.priority && b.id.value < a.id.value) b_better = true;
          if (b_better) best = i;
        }
        std::size_t chosen = ready[best];
        ready.erase(ready.begin() + static_cast<std::ptrdiff_t>(best));
        result.push_back(tasks[chosen].id);
        for (auto dep_idx : dependents[chosen]) {
          if (--in_degree[dep_idx] == 0) {
            ready.push_back(dep_idx);
          }
        }
      }
      if (result.size() != tasks.size()) {
        return Result<std::vector<TaskId>>::fail(
            make_error(ErrorCode::InvalidState, "dependency cycle", "dependency cycle"));
      }
      return Result<std::vector<TaskId>>::ok(std::move(result));
    } catch (const std::exception& exception) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "dependency schedule failed", exception.what()));
    } catch (...) {
      return Result<std::vector<TaskId>>::fail(
          make_error(ErrorCode::Internal, "dependency schedule failed"));
    }
  }
};

} // namespace core::scheduling
