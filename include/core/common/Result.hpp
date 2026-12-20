#pragma once

#include "core/common/Error.hpp"

#include <cstdio>
#include <cstdlib>
#include <new>
#include <string_view>
#include <utility>
#include <variant>

namespace core {

template <typename T>
class [[nodiscard]] Result {
 public:
  static Result ok(T value) {
    return Result{std::in_place_index<0>, std::move(value)};
  }

  static Result fail(Error error) {
    return Result{std::in_place_index<1>, std::move(error)};
  }

  [[nodiscard]] bool has_value() const noexcept {
    return storage_.index() == 0;
  }

  [[nodiscard]] explicit operator bool() const noexcept {
    return has_value();
  }

  [[nodiscard]] T& value() {
    require_value();
    return std::get<0>(storage_);
  }

  [[nodiscard]] const T& value() const {
    require_value();
    return std::get<0>(storage_);
  }

  [[nodiscard]] Error& error() {
    require_error();
    return std::get<1>(storage_);
  }

  [[nodiscard]] const Error& error() const {
    require_error();
    return std::get<1>(storage_);
  }

 private:
  template <std::size_t I, typename... Args>
  explicit Result(std::in_place_index_t<I> tag, Args&&... args)
      : storage_{tag, std::forward<Args>(args)...} {}

  void require_value() const {
    if (!has_value()) {
      terminate_with("core::Result::value() called on an error result");
    }
  }

  void require_error() const {
    if (has_value()) {
      terminate_with("core::Result::error() called on a success result");
    }
  }

  [[noreturn]] static void terminate_with(std::string_view message) noexcept {
    // No I/O dependency in the core: print the reason then terminate.
    std::fputs(message.data(), stderr);
    std::fputs("\n", stderr);
    std::abort();
  }

  std::variant<T, Error> storage_;
};

using VoidResult = Result<std::monostate>;

} // namespace core
