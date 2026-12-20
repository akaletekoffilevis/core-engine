#pragma once

#include "core/common/Error.hpp"
#include "core/common/Metadata.hpp"
#include "core/common/Result.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace core {

struct Constraint {
  std::string key;
  std::string value;
};

class ConstraintSet {
 public:
  [[nodiscard]] VoidResult add(Constraint constraint) {
    if (constraint.key.empty()) {
      return VoidResult::fail(
          make_error(ErrorCode::ValidationFailed, "constraint key must not be empty"));
    }
    const auto exists = std::any_of(constraints_.begin(), constraints_.end(),
                                    [&](const Constraint& current) {
                                      return current.key == constraint.key;
                                    });
    if (exists) {
      return VoidResult::fail(
          make_error(ErrorCode::AlreadyExists, "constraint key already exists", constraint.key));
    }
    constraints_.push_back(std::move(constraint));
    return VoidResult::ok({});
  }

  [[nodiscard]] bool satisfied_by(const Metadata& metadata) const noexcept {
    for (const auto& constraint : constraints_) {
      const auto value = metadata.get(constraint.key);
      if (!value.has_value() || *value != constraint.value) {
        return false;
      }
    }
    return true;
  }

  [[nodiscard]] std::size_t size() const noexcept { return constraints_.size(); }

 private:
  std::vector<Constraint> constraints_;
};

} // namespace core
