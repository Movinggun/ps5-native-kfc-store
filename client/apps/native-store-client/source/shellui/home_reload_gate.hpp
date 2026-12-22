// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace homebrew_tab {

// AniketosHEN observed a ShellUI hang when Home was reloaded during startup.
inline constexpr uint64_t kHomeReloadSettleMs = 4000;

inline bool home_reload_due(uint64_t now_ms, uint64_t hooks_ms,
                            uint64_t home_start_ms, bool home_already_evaluated) {
  if (home_already_evaluated || !now_ms || !hooks_ms || now_ms < hooks_ms ||
      now_ms - hooks_ms < kHomeReloadSettleMs)
    return false;
  return !home_start_ms ||
         (now_ms >= home_start_ms &&
          now_ms - home_start_ms >= kHomeReloadSettleMs);
}

} // namespace homebrew_tab
