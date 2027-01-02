// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace homebrew_tab {

// onion_proc_generation encodes ki_start.tv_sec in the upper 32 bits and
// ki_start.tv_usec in the lower 32 bits. A ShellUI that has already run for
// at least 30 seconds needs only a short stability sample. If the clock or
// generation is uncertain, retain the established ten-second check.
inline unsigned shellui_stability_samples(std::uint64_t generation,
                                          std::uint64_t current_seconds) {
  constexpr unsigned kFullSamples = 40;
  constexpr unsigned kAgedSamples = 4;
  constexpr std::uint64_t kMinimumStartSeconds = 946684800; // 2000-01-01
  constexpr std::uint64_t kAgedSeconds = 30;
  const std::uint64_t start_seconds = generation >> 32;
  const std::uint64_t start_microseconds = generation & 0xffffffffu;
  if (start_seconds < kMinimumStartSeconds ||
      start_microseconds >= 1000000 ||
      current_seconds < start_seconds ||
      current_seconds - start_seconds < kAgedSeconds)
    return kFullSamples;
  return kAgedSamples;
}

} // namespace homebrew_tab
