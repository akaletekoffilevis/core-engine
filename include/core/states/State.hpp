#pragma once

#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::states {

struct State {
  StateId id{};
  std::string name;
};

struct Transition {
  StateId from{};
  StateId to{};
  std::function<bool()> guard{};
  std::function<void()> action{};
};

class StateMachine {
 public:
  [[nodiscard]] VoidResult add_state(StateId id, std::string name) {
    try {
      if (!static_cast<bool>(id)) {
        return VoidResult::fail(
            make_error(ErrorCode::InvalidArgument, "state id must not be zero"));
      }
      if (name.empty()) {
        return VoidResult::fail(
            make_error(ErrorCode::ValidationFailed, "state name must not be empty"));
      }
      if (states_.find(id) != states_.end()) {
        return VoidResult::fail(
            make_error(ErrorCode::AlreadyExists, "state already exists", std::to_string(id.value)));
      }
      states_.emplace(id, State{id, std::move(name)});
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "add_state failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "add_state failed"));
    }
  }

  [[nodiscard]] VoidResult add_transition(StateId from, StateId to,
                                         std::function<bool()> guard = {},
                                         std::function<void()> action = {}) {
    try {
      if (states_.find(from) == states_.end()) {
        return VoidResult::fail(make_error(ErrorCode::NotFound, "unknown source state"));
      }
      if (states_.find(to) == states_.end()) {
        return VoidResult::fail(make_error(ErrorCode::NotFound, "unknown target state"));
      }
      for (const auto& t : transitions_) {
        if (t.from == from && t.to == to) {
          return VoidResult::fail(
              make_error(ErrorCode::AlreadyExists, "transition already exists"));
        }
      }
      transitions_.push_back(Transition{from, to, std::move(guard), std::move(action)});
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "add_transition failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "add_transition failed"));
    }
  }

  [[nodiscard]] VoidResult set_initial(StateId id) {
    try {
      if (states_.find(id) == states_.end()) {
        return VoidResult::fail(make_error(ErrorCode::NotFound, "unknown initial state"));
      }
      initial_ = id;
      current_ = id;
      has_current_ = true;
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "set_initial failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "set_initial failed"));
    }
  }

  [[nodiscard]] Result<StateId> current() const {
    try {
      if (!has_current_) {
        return Result<StateId>::fail(make_error(ErrorCode::NotFound, "no current state"));
      }
      return Result<StateId>::ok(current_);
    } catch (const std::exception& exception) {
      return Result<StateId>::fail(
          make_error(ErrorCode::Internal, "current failed", exception.what()));
    } catch (...) {
      return Result<StateId>::fail(make_error(ErrorCode::Internal, "current failed"));
    }
  }

  [[nodiscard]] bool can_transition(StateId to) const {
    if (!has_current_) {
      return false;
    }
    for (const auto& t : transitions_) {
      if (t.from == current_ && t.to == to) {
        try {
          if (!t.guard || t.guard()) {
            return true;
          }
        } catch (...) {
          return false;
        }
      }
    }
    return false;
  }

  [[nodiscard]] VoidResult transition(StateId to) {
    if (!has_current_) {
      return VoidResult::fail(make_error(ErrorCode::InvalidState, "no current state"));
    }
    // find first qualifying transition (by index, to avoid dangling pointers)
    std::size_t chosen_index = transitions_.size();
    for (std::size_t i = 0; i < transitions_.size(); ++i) {
      const auto& t = transitions_[i];
      if (t.from == current_ && t.to == to) {
        bool allowed = true;
        try {
          if (t.guard) {
            allowed = t.guard();
          }
        } catch (const std::exception& exception) {
          return VoidResult::fail(
              make_error(ErrorCode::Internal, "state guard threw", exception.what()));
        } catch (...) {
          return VoidResult::fail(make_error(ErrorCode::Internal, "state guard threw"));
        }
        if (allowed) {
          chosen_index = i;
          break;
        }
      }
    }
    if (chosen_index == transitions_.size()) {
      return VoidResult::fail(
          make_error(ErrorCode::InvalidTransition, "no qualifying transition"));
    }
    // copy the chosen transition before invoking the action (reentrancy safety)
    Transition chosen = transitions_[chosen_index];
    // run action
    try {
      if (chosen.action) {
        chosen.action();
      }
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "state action threw", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "state action threw"));
    }
    current_ = to;
    return VoidResult::ok({});
  }

  [[nodiscard]] VoidResult reset() {
    if (!initial_.has_value()) {
      return VoidResult::fail(make_error(ErrorCode::InvalidState, "no initial state set"));
    }
    current_ = *initial_;
    has_current_ = true;
    return VoidResult::ok({});
  }

  [[nodiscard]] std::size_t state_count() const noexcept { return states_.size(); }
  [[nodiscard]] std::size_t transition_count() const noexcept { return transitions_.size(); }

  [[nodiscard]] std::optional<State> state(StateId id) const {
    try {
      const auto it = states_.find(id);
      if (it == states_.end()) {
        return std::nullopt;
      }
      return it->second;
    } catch (...) {
      return std::nullopt;
    }
  }

  void clear() noexcept {
    states_.clear();
    transitions_.clear();
    has_current_ = false;
    initial_.reset();
  }

 private:
  std::unordered_map<StateId, State, IdentifierHash<StateTag>> states_;
  std::vector<Transition> transitions_;
  std::optional<StateId> initial_;
  StateId current_{};
  bool has_current_{false};
};

} // namespace core::states
