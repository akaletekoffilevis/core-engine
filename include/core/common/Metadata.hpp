#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace core {

class Metadata {
 public:
  [[nodiscard]] VoidResult set(std::string key, std::string value) {
    if (key.empty()) {
      return VoidResult::fail(
          make_error(ErrorCode::ValidationFailed, "metadata key must not be empty"));
    }
    if (values_.find(key) != values_.end()) {
      return VoidResult::fail(
          make_error(ErrorCode::AlreadyExists, "metadata key already exists", key));
    }
    values_.emplace(std::move(key), std::move(value));
    return VoidResult::ok({});
  }

  [[nodiscard]] std::optional<std::string_view> get(std::string_view key) const noexcept {
    const auto it = values_.find(std::string{key});
    if (it == values_.end()) {
      return std::nullopt;
    }
    return std::string_view{it->second};
  }

  [[nodiscard]] bool contains(std::string_view key) const noexcept {
    return get(key).has_value();
  }

  [[nodiscard]] std::size_t size() const noexcept { return values_.size(); }

  void clear() noexcept { values_.clear(); }

 private:
  std::unordered_map<std::string, std::string> values_;
};

} // namespace core
