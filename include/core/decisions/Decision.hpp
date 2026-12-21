#pragma once

#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Metadata.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <exception>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace core::decisions {

struct DecisionContext {
  Metadata facts;
};

struct Decision {
  DecisionId id{};
  std::string outcome;
  int score{0};
  std::string reason;
  DecisionId matched_rule{};
};

struct Rule {
  DecisionId id{};
  std::string name;
  int priority{0};
  std::function<bool(const DecisionContext&)> condition{};
  std::string outcome;
  int score{0};
};

enum class DecisionPolicy { FirstMatch, HighestScore };

class DecisionEngine {
 public:
  explicit DecisionEngine(IIdGenerator& ids) noexcept : ids_{ids} {}

  [[nodiscard]] VoidResult add_rule(Rule rule) {
    try {
      if (!static_cast<bool>(rule.id)) {
        return VoidResult::fail(
            make_error(ErrorCode::InvalidArgument, "rule id must not be zero"));
      }
      if (rule.name.empty()) {
        return VoidResult::fail(
            make_error(ErrorCode::ValidationFailed, "rule name must not be empty"));
      }
      for (const auto& existing : rules_) {
        if (existing.id == rule.id) {
          return VoidResult::fail(
              make_error(ErrorCode::AlreadyExists, "rule already exists"));
        }
      }
      rules_.push_back(std::move(rule));
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "add_rule failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "add_rule failed"));
    }
  }

  [[nodiscard]] VoidResult remove_rule(DecisionId id) {
    try {
      for (auto it = rules_.begin(); it != rules_.end(); ++it) {
        if (it->id == id) {
          rules_.erase(it);
          return VoidResult::ok({});
        }
      }
      return VoidResult::fail(make_error(ErrorCode::NotFound, "rule not found"));
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "remove_rule failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "remove_rule failed"));
    }
  }

  [[nodiscard]] Result<Decision> decide(const DecisionContext& ctx,
                                       DecisionPolicy policy = DecisionPolicy::FirstMatch) {
    try {
      // collect matching rules with their registration index
      struct Match {
        std::size_t index;
        const Rule* rule;
      };
      std::vector<Match> matches;
      for (std::size_t i = 0; i < rules_.size(); ++i) {
        const auto& rule = rules_[i];
        bool ok = false;
        try {
          if (rule.condition) {
            ok = rule.condition(ctx);
          } else {
            ok = true;
          }
        } catch (...) {
          ok = false;
        }
        if (ok) {
          matches.push_back(Match{i, &rule});
        }
      }
      if (matches.empty()) {
        return Result<Decision>::fail(make_error(ErrorCode::NotFound, "no matching rule"));
      }
      // choose according to policy
      std::size_t chosen = 0;
      for (std::size_t i = 1; i < matches.size(); ++i) {
        const auto& a = *matches[chosen].rule;
        const auto& b = *matches[i].rule;
        bool b_better = false;
        if (policy == DecisionPolicy::HighestScore) {
          if (b.score > a.score) {
            b_better = true;
          } else if (b.score == a.score) {
            if (b.priority > a.priority) {
              b_better = true;
            } else if (b.priority == a.priority && matches[i].index < matches[chosen].index) {
              b_better = true;
            }
          }
        } else {  // FirstMatch: highest priority, then registration order
          if (b.priority > a.priority) {
            b_better = true;
          } else if (b.priority == a.priority && matches[i].index < matches[chosen].index) {
            b_better = true;
          }
        }
        if (b_better) {
          chosen = i;
        }
      }
      const auto& rule = *matches[chosen].rule;
      Error err{};
      const auto did = make_id<DecisionTag>(ids_, err);
      if (err.code != ErrorCode::None) {
        return Result<Decision>::fail(err);
      }
      Decision decision{did, rule.outcome, rule.score, rule.name, rule.id};
      return Result<Decision>::ok(std::move(decision));
    } catch (const std::exception& exception) {
      return Result<Decision>::fail(
          make_error(ErrorCode::Internal, "decide failed", exception.what()));
    } catch (...) {
      return Result<Decision>::fail(make_error(ErrorCode::Internal, "decide failed"));
    }
  }

  [[nodiscard]] Result<std::vector<Decision>> decide_all(const DecisionContext& ctx) {
    try {
      std::vector<Decision> result;
      // collect matching in priority/registration order
      struct Match {
        std::size_t index;
        const Rule* rule;
      };
      std::vector<Match> matches;
      for (std::size_t i = 0; i < rules_.size(); ++i) {
        const auto& rule = rules_[i];
        bool ok = false;
        try {
          if (rule.condition) {
            ok = rule.condition(ctx);
          } else {
            ok = true;
          }
        } catch (...) {
          ok = false;
        }
        if (ok) {
          matches.push_back(Match{i, &rule});
        }
      }
      // sort by priority desc, registration index asc
      // stable sort
      std::vector<std::size_t> order(matches.size());
      for (std::size_t i = 0; i < matches.size(); ++i) order[i] = i;
      // simple selection sort by (priority desc, index asc)
      for (std::size_t i = 0; i < order.size(); ++i) {
        for (std::size_t j = i + 1; j < order.size(); ++j) {
          const auto& a = *matches[order[i]].rule;
          const auto& b = *matches[order[j]].rule;
          bool b_first = false;
          if (b.priority > a.priority) b_first = true;
          else if (b.priority == a.priority && matches[order[j]].index < matches[order[i]].index)
            b_first = true;
          if (b_first) std::swap(order[i], order[j]);
        }
      }
      for (std::size_t k = 0; k < order.size(); ++k) {
        const auto& rule = *matches[order[k]].rule;
        Error err{};
        const auto did = make_id<DecisionTag>(ids_, err);
        if (err.code != ErrorCode::None) continue;
        result.push_back(Decision{did, rule.outcome, rule.score, rule.name, rule.id});
      }
      return Result<std::vector<Decision>>::ok(std::move(result));
    } catch (const std::exception& exception) {
      return Result<std::vector<Decision>>::fail(
          make_error(ErrorCode::Internal, "decide_all failed", exception.what()));
    } catch (...) {
      return Result<std::vector<Decision>>::fail(
          make_error(ErrorCode::Internal, "decide_all failed"));
    }
  }

  [[nodiscard]] std::size_t rule_count() const noexcept { return rules_.size(); }

  void clear() noexcept { rules_.clear(); }

 private:
  IIdGenerator& ids_;
  std::vector<Rule> rules_;
};

} // namespace core::decisions
