#include "core/core.hpp"

#include <cassert>

int main() {
  using namespace core;
  using namespace core::resources;

  SequentialIdGenerator ids;
  Error err{};
  const auto gpu_id = make_id<ResourceTag>(ids, err);
  const auto cpu_id = make_id<ResourceTag>(ids, err);
  assert(err.code == ErrorCode::None);

  ResourceManager rm{ids};
  assert(rm.add_resource(gpu_id, "gpu", 4).has_value());
  assert(rm.add_resource(cpu_id, "cpu", 2).has_value());

  const auto r_gpu = rm.reserve(gpu_id, 2, "job-1");
  const auto r_cpu = rm.reserve(cpu_id, 1, "job-1");
  assert(r_gpu.has_value());
  assert(r_cpu.has_value());
  assert(rm.available(gpu_id).value() == 2);
  assert(rm.available(cpu_id).value() == 1);

  // release gpu reservation
  assert(rm.release(r_gpu.value()).has_value());
  assert(rm.available(gpu_id).value() == 4);
  assert(rm.available(cpu_id).value() == 1);
  assert(rm.reservation_count() == 1);

  // release cpu reservation
  assert(rm.release(r_cpu.value()).has_value());
  assert(rm.available(cpu_id).value() == 2);
  assert(rm.reservation_count() == 0);

  return 0;
}
