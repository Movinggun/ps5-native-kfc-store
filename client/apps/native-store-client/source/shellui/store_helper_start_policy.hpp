// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace homebrew_tab {

// The direct hook retains its proven delay before the nested port-9021 helper
// load. A live KFCHen broker permits a shorter delay after the ShellUI marker:
// the outer launcher observes that marker and returns before the helper send.
inline std::uint64_t store_helper_start_due_ms(std::uint64_t marker_clock,
                                                bool broker_mode) {
  if (!marker_clock) return 0;
  return marker_clock + (broker_mode ? 2000u : 15000u);
}

// Standalone can use the broker's short settle only after its own launcher
// reported the same ShellUI generation and has actually exited. Missing or
// unreadable evidence retains the established loader-unwind delay.
inline bool store_helper_can_start(std::uint64_t now,
                                   std::uint64_t marker_clock,
                                   bool broker_mode,
                                   bool standalone_launcher_exited) {
  if (!now || !marker_clock || now < marker_clock) return false;
  if (now >= store_helper_start_due_ms(marker_clock, broker_mode)) return true;
  return !broker_mode && standalone_launcher_exited &&
         now - marker_clock >= 2000u;
}

inline std::uint64_t store_helper_retry_ms(bool broker_mode,
                                            bool launch_pending,
                                            unsigned launch_attempts) {
  if (launch_pending || (broker_mode && launch_attempts < 3)) return 3000u;
  return 15000u;
}

} // namespace homebrew_tab
