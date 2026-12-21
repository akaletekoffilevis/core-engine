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

class Executor {
 public:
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
      ExecutionRecord record;
      record.id = id;
      record.status = ExecutionStatus::Pending;
      record.started_at = clock_.now();
      records_.emplace(id, std::move(record));
      executables_.emplace(id, std::move(executable));
      return Result<ExecutionId>::ok(id);
    } catch (const std::exception& exception) {
      return Result<ExecutionId>::fail(
          make_error(ErrorCode::Internal, "submit failed", exception.what()));
    } catch (...) {
      return Result<ExecutionId>::fail(make_error(ErrorCode::Internal, "submit failed"));
    }
  }

  [[nodiscard]] Result<ExecutionRecord> run_one() {
    try {
      // find first pending
      ExecutionId target{};
      for (const auto& [id, rec] : records_) {
        if (rec.status == ExecutionStatus::Pending) {
          target = id;
          break;
        }
      }
      if (!static_cast<bool>(target)) {
        return Result<ExecutionRecord>::fail(make_error(ErrorCode::NotFound, "no pending execution"));
      }
      auto it = records_.find(target);
      it->second.status = ExecutionStatus::Running;
      it->second.started_at = clock_.now();
      // run
      Executable exec = executables_[target];
      Result<std::any> outcome = Result<std::any>::ok(std::any{});
      try {
        outcome = exec();
      } catch (const std::exception& exception) {
        outcome = Result<std::any>::fail(
            make_error(ErrorCode::Internal, "executable threw", exception.what()));
      } catch (...) {
        outcome = Result<std::any>::fail(
            make_error(ErrorCode::Internal, "executable threw"));
      }
      it->second.finished_at = clock_.now();
      if (outcome.has_value()) {
        it->second.status = ExecutionStatus::Completed;
        it->second.result = std::move(outcome.value());
      } else {
        it->second.status = ExecutionStatus::Failed;
        it->second.error = outcome.error();
      }
      executables_.erase(target);
      return Result<ExecutionRecord>::ok(it->second);
    } catch (const std::exception& exception) {
      return Result<ExecutionRecord>::fail(
          make_error(ErrorCode::Internal, "run_one failed", exception.what()));
    } catch (...) {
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
    records_.clear();
    executables_.clear();
  }

 private:
  IClock& clock_;
  IIdGenerator& ids_;
  std::unordered_map<ExecutionId, ExecutionRecord, IdentifierHash<ExecutionTag>> records_;
  std::unordered_map<ExecutionId, Executable, IdentifierHash<ExecutionTag>> executables_;
};

} // namespace core::execution
