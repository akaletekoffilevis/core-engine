#include "core/core.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  using namespace core::monitoring;

  ManualClock clock;
  MonitoringHub hub{clock};

  hub.logger().log(LogLevel::Info, "started", Metadata{});
  hub.metrics().increment_counter("requests", 1);
  auto span = hub.tracer().start_span("operation");
  hub.tracer().end_span(span);

  const auto entries = hub.logger().entries();
  assert(entries.size() == 1);
  assert(entries[0].message == "started");

  assert(hub.metrics().counter("requests") == 1);

  const auto spans = hub.tracer().spans();
  assert(spans.size() == 1);
  assert(spans[0].name == "operation");
  assert(spans[0].ended);

  return 0;
}
