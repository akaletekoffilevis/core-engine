#include "core/monitoring/Monitoring.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  using namespace core::monitoring;

  ManualClock clock;
  MonitoringHub hub{clock};

  // Logger stores entries
  hub.logger().log(LogLevel::Info, "hello", Metadata{});
  const auto entries = hub.logger().entries();
  assert(entries.size() == 1);
  assert(entries[0].level == LogLevel::Info);
  assert(entries[0].message == "hello");
  assert(entries[0].timestamp == Timestamp{0});

  // Metrics counter accumulates
  hub.metrics().increment_counter("requests", 2);
  hub.metrics().increment_counter("requests", 3);
  assert(hub.metrics().counter("requests") == 5);
  assert(hub.metrics().counter("unknown") == 0);

  // Metrics gauge overwrites
  hub.metrics().set_gauge("cpu", 0.5);
  hub.metrics().set_gauge("cpu", 0.75);
  assert(hub.metrics().gauge("cpu") == 0.75);
  assert(hub.metrics().gauge("unknown") == 0.0);

  // Metrics histogram
  hub.metrics().record_histogram("latency", 1.5);
  hub.metrics().record_histogram("latency", 2.5);
  const auto hist = hub.metrics().histogram("latency");
  assert(hist.size() == 2);
  assert(hist[0] == 1.5);
  assert(hist[1] == 2.5);
  assert(hub.metrics().histogram("unknown").empty());

  // Metrics duration
  hub.metrics().record_duration("op", Timestamp{100});
  const auto durs = hub.metrics().durations("op");
  assert(durs.size() == 1);
  assert(durs[0] == Timestamp{100});

  // Metrics timer
  auto handle = hub.metrics().start_timer("timer_op");
  assert(handle != 0);
  clock.advance(Timestamp{50});
  hub.metrics().stop_timer(handle);
  const auto timer_durs = hub.metrics().durations("timer_op");
  assert(timer_durs.size() == 1);
  assert(timer_durs[0] == Timestamp{50});

  // Tracer stores spans
  auto span = hub.tracer().start_span("work", 0);
  assert(span.name == "work");
  assert(span.parent == 0);
  span.attributes.set("key", "val");
  hub.tracer().end_span(span);
  assert(span.ended);
  assert(span.end == Timestamp{50});
  const auto spans = hub.tracer().spans();
  assert(spans.size() == 1);
  assert(spans[0].name == "work");
  assert(spans[0].attributes.get("key") == "val");

  // child span parent
  auto parent = hub.tracer().start_span("parent");
  auto child = hub.tracer().start_span("child", parent.id);
  hub.tracer().end_span(child);
  hub.tracer().end_span(parent);
  const auto all_spans = hub.tracer().spans();
  assert(all_spans.size() == 3);
  // find child
  bool found_child = false;
  for (const auto& s : all_spans) {
    if (s.name == "child") {
      found_child = true;
      assert(s.parent == parent.id);
    }
  }
  assert(found_child);

  return 0;
}
