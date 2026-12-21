#pragma once

#include "core/common/Clock.hpp"
#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Result.hpp"

#include <any>
#include <cstddef>
#include <exception>
#include <functional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::execution {

enum class ExecutionStatus { Pending, Running, Completed, Failed, Cancelled };

struct ExecutionRecord {
  ExecutionId id{};
  ExecutionStatus status{ExecutionStatus::Pending};
  std::any result;
  Error error;
  Timestamp started_at{};
  Timestamp finished_at{};
};

using Executable = std::function<Result<std::any>()>;

// Executor is non-copyable and non-movable because it holds references to
// an IClock and an IIdGenerator.
class Executor {
 public:
  Executor(const Executor&) = delete;
  Executor& operator=(const Executor&) = delete;
  Executor(Executor&&) = delete;
  Executor& operator=(Executor&&) = delete;

  explicit Executor(IClock& clock, IIdGenerator& ids) noexcept : clock_{clock}, ids_{ids} {}

  [[nodiscard]] Result<ExecutionId> submit(Executable executable) {
    try {
      if (!executable) {
        return Result<ExecutionId>::fail(
            make_error(ErrorCode::InvalidArgument, "executable must not be empty"));
      }
      Error err{};
      const auto id = make_id<ExecutionTag>(ids_, err);
      if (err.code != ErrorCode::None) {
        return Result<ExecutionId>::fail(err);
      }
      // Insert executable first, then record, with rollback so a
      // throwing insert cannot leave an orphaned record.
      executables_.emplace(id, std::move(executable));
      try {
        ExecutionRecord record;
        record.id = id;
        record.status = ExecutionStatus::Pending;
        record.started_at = clock_.now();
        records_.emplace(id, std::move(record));
      } catch (...) {
        executables_.erase(id);
        throw;
      }
      return Result<ExecutionId>::ok(id);
    } catch (const std::exception& exception) {
      return Result<ExecutionId>::fail(
          make_error(ErrorCode::Internal, "submit failed", exception.what()));
    } catch (...) {
      return Result<ExecutionId>::fail(make_error(ErrorCode::Internal, "submit failed"));
    }
  }

  [[nodiscard]] Result<ExecutionRecord> run_one() {
    ExecutionId target{};
    bool has_target = false;
    try {
      // find pending task with smallest id (deterministic)
      for (const auto& [id, rec] : records_) {
        if (rec.status == ExecutionStatus::Pending) {
          if (!has_target || id.value < target.value) {
            target = id;
            has_target = true;
          }
        }
      }
      if (!has_target) {
        return Result<ExecutionRecord>::fail(make_error(ErrorCode::NotFound, "no pending execution"));
      }
      auto it = records_.find(target);
      if (it == records_.end()) {
        return Result<ExecutionRecord>::fail(make_error(ErrorCode::Internal, "execution record missing"));
      }
      it->second.status = ExecutionStatus::Running;
      it->second.started_at = clock_.now();

      Executable exec{};
      auto eit = executables_.find(target);
      if (eit != executables_.end()) {
        exec = std::move(eit->second);
        executables_.erase(eit);
      } else {
        exec = {};
      }

      Result<std::any> outcome = Result<std::any>::ok(std::any{});
      if (!exec) {
        outcome = Result<std::any>::fail(
            make_error(ErrorCode::Internal, "executable missing"));
      } else {
        try {
          outcome = exec();
        } catch (const std::exception& exception) {
          outcome = Result<std::any>::fail(
              make_error(ErrorCode::Internal, "executable threw", exception.what()));
        } catch (...) {
          outcome = Result<std::any>::fail(
              make_error(ErrorCode::Internal, "executable threw"));
        }
      }

      // re-find the record; it may have been mutated by the callback
      auto rit = records_.find(target);
      if (rit == records_.end()) {
        return Result<ExecutionRecord>::fail(
            make_error(ErrorCode::Internal, "execution record disappeared"));
      }
      rit->second.finished_at = clock_.now();
      if (outcome.has_value()) {
        rit->second.status = ExecutionStatus::Completed;
        rit->second.result = std::move(outcome.value());
      } else {
        rit->second.status = ExecutionStatus::Failed;
        rit->second.error = outcome.error();
      }
      return Result<ExecutionRecord>::ok(rit->second);
    } catch (const std::exception& exception) {
      // best-effort: mark the task as failed if it was running
      if (has_target) {
        auto rit = records_.find(target);
        if (rit != records_.end() && rit->second.status == ExecutionStatus::Running) {
          rit->second.status = ExecutionStatus::Failed;
          rit->second.error = make_error(ErrorCode::Internal, "run_one failed", exception.what());
        }
      }
      return Result<ExecutionRecord>::fail(
          make_error(ErrorCode::Internal, "run_one failed", exception.what()));
    } catch (...) {
      if (has_target) {
        auto rit = records_.find(target);
        if (rit != records_.end() && rit->second.status == ExecutionStatus::Running) {
          rit->second.status = ExecutionStatus::Failed;
          rit->second.error = make_error(ErrorCode::Internal, "run_one failed");
        }
      }
      return Result<ExecutionRecord>::fail(make_error(ErrorCode::Internal, "run_one failed"));
    }
  }

  [[nodiscard]] Result<std::vector<ExecutionRecord>> run_all() {
    try {
      std::vector<ExecutionRecord> results;
      while (true) {
        // check if any pending
        bool has_pending = false;
        for (const auto& [id, rec] : records_) {
          if (rec.status == ExecutionStatus::Pending) { has_pending = true; break; }
        }
        if (!has_pending) break;
        auto r = run_one();
        if (!r.has_value()) {
          return Result<std::vector<ExecutionRecord>>::fail(r.error());
        }
        results.push_back(std::move(r.value()));
      }
      return Result<std::vector<ExecutionRecord>>::ok(std::move(results));
    } catch (const std::exception& exception) {
      return Result<std::vector<ExecutionRecord>>::fail(
          make_error(ErrorCode::Internal, "run_all failed", exception.what()));
    } catch (...) {
      return Result<std::vector<ExecutionRecord>>::fail(
          make_error(ErrorCode::Internal, "run_all failed"));
    }
  }

  [[nodiscard]] VoidResult cancel(ExecutionId id) {
    try {
      const auto it = records_.find(id);
      if (it == records_.end()) {
        return VoidResult::fail(make_error(ErrorCode::NotFound, "unknown execution"));
      }
      if (it->second.status != ExecutionStatus::Pending) {
        return VoidResult::fail(
            make_error(ErrorCode::InvalidState, "execution is not pending"));
      }
      it->second.status = ExecutionStatus::Cancelled;
      it->second.finished_at = clock_.now();
      executables_.erase(id);
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "cancel failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "cancel failed"));
    }
  }

  [[nodiscard]] Result<ExecutionStatus> status(ExecutionId id) const {
    try {
      const auto it = records_.find(id);
      if (it == records_.end()) {
        return Result<ExecutionStatus>::fail(make_error(ErrorCode::NotFound, "unknown execution"));
      }
      return Result<ExecutionStatus>::ok(it->second.status);
    } catch (const std::exception& exception) {
      return Result<ExecutionStatus>::fail(
          make_error(ErrorCode::Internal, "status failed", exception.what()));
    } catch (...) {
      return Result<ExecutionStatus>::fail(make_error(ErrorCode::Internal, "status failed"));
    }
  }

  [[nodiscard]] Result<ExecutionRecord> record(ExecutionId id) const {
    try {
      const auto it = records_.find(id);
      if (it == records_.end()) {
        return Result<ExecutionRecord>::fail(make_error(ErrorCode::NotFound, "unknown execution"));
      }
      return Result<ExecutionRecord>::ok(it->second);
    } catch (const std::exception& exception) {
      return Result<ExecutionRecord>::fail(
          make_error(ErrorCode::Internal, "record failed", exception.what()));
    } catch (...) {
      return Result<ExecutionRecord>::fail(make_error(ErrorCode::Internal, "record failed"));
    }
  }

  [[nodiscard]] std::size_t pending_count() const noexcept {
    std::size_t n = 0;
    for (const auto& [id, rec] : records_) {
      if (rec.status == ExecutionStatus::Pending) ++n;
    }
    return n;
  }

  [[nodiscard]] std::size_t completed_count() const noexcept {
    std::size_t n = 0;
    for (const auto& [id, rec] : records_) {
      if (rec.status == ExecutionStatus::Completed) ++n;
    }
    return n;
  }

  void clear() noexcept {
    try {
      records_.clear();
      executables_.clear();
    } catch (...) {
    }
  }

 private:
  IClock& clock_;
  IIdGenerator& ids_;
  std::unordered_map<ExecutionId, ExecutionRecord, IdentifierHash<ExecutionTag>> records_;
  std::unordered_map<ExecutionId, Executable, IdentifierHash<ExecutionTag>> executables_;
};

} // namespace core::execution
