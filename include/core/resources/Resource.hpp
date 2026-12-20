#pragma once

#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <exception>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace core::resources {

struct Resource {
  ResourceId id{};
  std::string name;
  std::size_t capacity{0};
  std::size_t available{0};
};

struct Reservation {
  ReservationId id{};
  ResourceId resource{};
  std::size_t amount{0};
  std::string holder;
};

class ResourceManager {
 public:
  explicit ResourceManager(IIdGenerator& ids) noexcept : ids_{ids} {}

  [[nodiscard]] VoidResult add_resource(ResourceId id, std::string name, std::size_t capacity) {
    try {
      if (!static_cast<bool>(id)) {
        return VoidResult::fail(
            make_error(ErrorCode::InvalidArgument, "resource id must not be zero"));
      }
      if (name.empty()) {
        return VoidResult::fail(
            make_error(ErrorCode::ValidationFailed, "resource name must not be empty"));
      }
      if (capacity == 0) {
        return VoidResult::fail(
            make_error(ErrorCode::ValidationFailed, "resource capacity must be > 0"));
      }
      if (resources_.find(id) != resources_.end()) {
        return VoidResult::fail(
            make_error(ErrorCode::AlreadyExists, "resource already exists"));
      }
      resources_.emplace(id, Resource{id, std::move(name), capacity, capacity});
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "add_resource failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "add_resource failed"));
    }
  }

  [[nodiscard]] Result<Reservation> reserve(ResourceId resource, std::size_t amount,
                                            std::string holder = {}) {
    try {
      const auto it = resources_.find(resource);
      if (it == resources_.end()) {
        return Result<Reservation>::fail(make_error(ErrorCode::NotFound, "unknown resource"));
      }
      if (amount == 0) {
        return Result<Reservation>::fail(
            make_error(ErrorCode::InvalidArgument, "reservation amount must be > 0"));
      }
      if (it->second.available < amount) {
        return Result<Reservation>::fail(
            make_error(ErrorCode::ResourceUnavailable, "insufficient capacity",
                       "insufficient capacity"));
      }
      Error err{};
      const auto rid = make_id<ReservationTag>(ids_, err);
      if (err.code != ErrorCode::None) {
        return Result<Reservation>::fail(err);
      }
      Reservation reservation{rid, resource, amount, std::move(holder)};
      // Insert first (may throw); only then mutate availability, so a
      // throwing insert leaves available unchanged.
      reservations_.emplace(rid, reservation);
      it->second.available -= amount;
      return Result<Reservation>::ok(std::move(reservation));
    } catch (const std::exception& exception) {
      return Result<Reservation>::fail(
          make_error(ErrorCode::Internal, "reserve failed", exception.what()));
    } catch (...) {
      return Result<Reservation>::fail(make_error(ErrorCode::Internal, "reserve failed"));
    }
  }

  [[nodiscard]] VoidResult release(const Reservation& reservation) {
    try {
      if (released_.find(reservation.id) != released_.end()) {
        return VoidResult::fail(make_error(ErrorCode::AlreadyExists, "reservation already released"));
      }
      const auto it = reservations_.find(reservation.id);
      if (it == reservations_.end()) {
        return VoidResult::fail(make_error(ErrorCode::NotFound, "unknown reservation"));
      }
      if (it->second.resource != reservation.resource ||
          it->second.amount != reservation.amount) {
        return VoidResult::fail(make_error(ErrorCode::AlreadyExists, "reservation mismatch"));
      }
      // Erase the reservation first (may throw); only then restore
      // availability, so a throwing erase leaves availability unchanged.
      const auto amount = it->second.amount;
      reservations_.erase(it);
      const auto res_it = resources_.find(reservation.resource);
      if (res_it != resources_.end()) {
        res_it->second.available += amount;
      }
      released_.insert(reservation.id);
      return VoidResult::ok({});
    } catch (const std::exception& exception) {
      return VoidResult::fail(
          make_error(ErrorCode::Internal, "release failed", exception.what()));
    } catch (...) {
      return VoidResult::fail(make_error(ErrorCode::Internal, "release failed"));
    }
  }

  [[nodiscard]] Result<std::size_t> available(ResourceId resource) const {
    try {
      const auto it = resources_.find(resource);
      if (it == resources_.end()) {
        return Result<std::size_t>::fail(make_error(ErrorCode::NotFound, "unknown resource"));
      }
      return Result<std::size_t>::ok(it->second.available);
    } catch (const std::exception& exception) {
      return Result<std::size_t>::fail(
          make_error(ErrorCode::Internal, "available failed", exception.what()));
    } catch (...) {
      return Result<std::size_t>::fail(make_error(ErrorCode::Internal, "available failed"));
    }
  }

  [[nodiscard]] Result<std::size_t> capacity(ResourceId resource) const {
    try {
      const auto it = resources_.find(resource);
      if (it == resources_.end()) {
        return Result<std::size_t>::fail(make_error(ErrorCode::NotFound, "unknown resource"));
      }
      return Result<std::size_t>::ok(it->second.capacity);
    } catch (const std::exception& exception) {
      return Result<std::size_t>::fail(
          make_error(ErrorCode::Internal, "capacity failed", exception.what()));
    } catch (...) {
      return Result<std::size_t>::fail(make_error(ErrorCode::Internal, "capacity failed"));
    }
  }

  [[nodiscard]] Result<Resource> resource(ResourceId resource) const {
    try {
      const auto it = resources_.find(resource);
      if (it == resources_.end()) {
        return Result<Resource>::fail(make_error(ErrorCode::NotFound, "unknown resource"));
      }
      return Result<Resource>::ok(it->second);
    } catch (const std::exception& exception) {
      return Result<Resource>::fail(
          make_error(ErrorCode::Internal, "resource failed", exception.what()));
    } catch (...) {
      return Result<Resource>::fail(make_error(ErrorCode::Internal, "resource failed"));
    }
  }

  [[nodiscard]] std::size_t resource_count() const noexcept { return resources_.size(); }
  [[nodiscard]] std::size_t reservation_count() const noexcept { return reservations_.size(); }

  void clear() noexcept {
    resources_.clear();
    reservations_.clear();
    released_.clear();
  }

 private:
  IIdGenerator& ids_;
  std::unordered_map<ResourceId, Resource, IdentifierHash<ResourceTag>> resources_;
  std::unordered_map<ReservationId, Reservation, IdentifierHash<ReservationTag>> reservations_;
  std::unordered_set<ReservationId, IdentifierHash<ReservationTag>> released_;
};

} // namespace core::resources
