#include "core/common/Identifier.hpp"
#include "core/resources/Resource.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  using namespace core::resources;

  SequentialIdGenerator ids;
  ResourceManager rm{ids};

  // zero ID rejected
  auto zero_id = rm.add_resource(ResourceId{0}, "gpu", 4);
  assert(!zero_id.has_value());
  assert(zero_id.error().code == ErrorCode::InvalidArgument);

  // empty name rejected
  Error err{};
  auto rid1 = make_id<ResourceTag>(ids, err);
  assert(err.code == ErrorCode::None);
  auto empty_name = rm.add_resource(rid1, "", 4);
  assert(!empty_name.has_value());
  assert(empty_name.error().code == ErrorCode::ValidationFailed);

  // zero capacity rejected
  auto rid2 = make_id<ResourceTag>(ids, err);
  auto zero_cap = rm.add_resource(rid2, "gpu", 0);
  assert(!zero_cap.has_value());
  assert(zero_cap.error().code == ErrorCode::ValidationFailed);

  // successful registration
  auto rid3 = make_id<ResourceTag>(ids, err);
  auto rid4 = make_id<ResourceTag>(ids, err);
  assert(rm.add_resource(rid3, "gpu", 4).has_value());
  assert(rm.add_resource(rid4, "cpu", 2).has_value());
  assert(rm.resource_count() == 2);

  // duplicate resource rejected
  auto dup = rm.add_resource(rid3, "gpu2", 8);
  assert(!dup.has_value());
  assert(dup.error().code == ErrorCode::AlreadyExists);

  // resource query
  const auto gpu = rm.resource(rid3);
  assert(gpu.has_value());
  assert(gpu.value().name == "gpu");
  assert(gpu.value().capacity == 4);
  assert(gpu.value().available == 4);

  // capacity query
  const auto cap = rm.capacity(rid3);
  assert(cap.has_value() && cap.value() == 4);

  // available query
  const auto avail = rm.available(rid3);
  assert(avail.has_value() && avail.value() == 4);

  // unknown resource queries
  assert(!rm.resource(ResourceId{999}).has_value());
  assert(rm.resource(ResourceId{999}).error().code == ErrorCode::NotFound);
  assert(!rm.available(ResourceId{999}).has_value());
  assert(!rm.capacity(ResourceId{999}).has_value());

  // reserve zero amount rejected
  auto zero_amt = rm.reserve(rid3, 0);
  assert(!zero_amt.has_value());
  assert(zero_amt.error().code == ErrorCode::InvalidArgument);

  // reserve unknown resource
  auto unknown_res = rm.reserve(ResourceId{999}, 1);
  assert(!unknown_res.has_value());
  assert(unknown_res.error().code == ErrorCode::NotFound);

  // reserve insufficient capacity (atomic)
  auto before = rm.available(rid3).value();
  auto insufficient = rm.reserve(rid3, 10);
  assert(!insufficient.has_value());
  assert(insufficient.error().code == ErrorCode::ResourceUnavailable);
  assert(insufficient.error().detail == "insufficient capacity");
  assert(rm.available(rid3).value() == before);

  // successful reserve decrements available
  auto r1 = rm.reserve(rid3, 2, "job-a");
  assert(r1.has_value());
  assert(r1.value().resource == rid3);
  assert(r1.value().amount == 2);
  assert(r1.value().holder == "job-a");
  assert(rm.available(rid3).value() == 2);
  assert(rm.reservation_count() == 1);

  // multiple reservations accumulate
  auto r2 = rm.reserve(rid3, 1);
  assert(r2.has_value());
  assert(rm.available(rid3).value() == 1);
  assert(rm.reservation_count() == 2);

  // release restores available
  assert(rm.release(r1.value()).has_value());
  assert(rm.available(rid3).value() == 3);
  assert(rm.reservation_count() == 1);

  // double release rejected
  auto double_rel = rm.release(r1.value());
  assert(!double_rel.has_value());
  assert(double_rel.error().code == ErrorCode::AlreadyExists);
  assert(rm.available(rid3).value() == 3);

  // release unknown reservation
  Reservation fake{ReservationId{999}, rid3, 1, "x"};
  auto unknown_rel = rm.release(fake);
  assert(!unknown_rel.has_value());
  assert(unknown_rel.error().code == ErrorCode::NotFound);

  // release remaining
  assert(rm.release(r2.value()).has_value());
  assert(rm.available(rid3).value() == 4);
  assert(rm.reservation_count() == 0);

  // clear resets
  rm.clear();
  assert(rm.resource_count() == 0);
  assert(rm.reservation_count() == 0);
}
