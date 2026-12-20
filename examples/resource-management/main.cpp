#include "core/core.hpp"

#include <iostream>

int main() {
  using namespace core;
  using namespace core::resources;

  SequentialIdGenerator ids;
  Error err{};
  const auto gpu_id = make_id<ResourceTag>(ids, err);
  const auto cpu_id = make_id<ResourceTag>(ids, err);
  if (err.code != ErrorCode::None) {
    std::cerr << "id generation failed\n";
    return 1;
  }

  ResourceManager rm{ids};
  if (!rm.add_resource(gpu_id, "gpu", 4).has_value() ||
      !rm.add_resource(cpu_id, "cpu", 2).has_value()) {
    std::cerr << "resource setup failed\n";
    return 1;
  }

  const auto r_gpu = rm.reserve(gpu_id, 2, "job-1");
  const auto r_cpu = rm.reserve(cpu_id, 1, "job-1");
  if (!r_gpu.has_value() || !r_cpu.has_value()) {
    std::cerr << "reserve failed\n";
    return 1;
  }
  std::cout << "gpu available: " << rm.available(gpu_id).value() << '\n';
  std::cout << "cpu available: " << rm.available(cpu_id).value() << '\n';

  if (!rm.release(r_gpu.value()).has_value()) {
    std::cerr << "release failed\n";
    return 1;
  }
  std::cout << "gpu available after release: " << rm.available(gpu_id).value() << '\n';
  return 0;
}
