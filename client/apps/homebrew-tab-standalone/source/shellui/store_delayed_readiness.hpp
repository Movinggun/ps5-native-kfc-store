#pragma once

#include <cstdint>

namespace homebrew_tab {

inline bool should_retry_store_probe(unsigned executor_revision,
                                     unsigned eligible_revision,
                                     unsigned ready_revision,
                                     unsigned attempts,
                                     std::uint64_t started_ms,
                                     std::uint64_t now_ms) {
  return executor_revision != 0 &&
         eligible_revision == executor_revision &&
         ready_revision != executor_revision && attempts < 20 &&
         now_ms != 0 &&
         (started_ms == 0 ||
          (now_ms >= started_ms && now_ms - started_ms <= 30000));
}

inline bool store_overlay_ready_for_native_action(unsigned executor_revision,
                                                  unsigned ready_revision,
                                                  int observer_arm_eval) {
  return executor_revision != 0 && ready_revision == executor_revision &&
         observer_arm_eval == 1;
}

} // namespace homebrew_tab
