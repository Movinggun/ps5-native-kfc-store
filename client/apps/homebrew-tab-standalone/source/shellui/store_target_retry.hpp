// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace homebrew_tab {

enum class StoreTargetProbeResult {
  safe,
  protection_unavailable,
  rejected,
};

enum class StoreTargetMode { reject, both, store_only };

constexpr StoreTargetMode store_target_mode(
    bool run_safe, bool query_safe, bool query_protection_unavailable) {
  if (!run_safe) return StoreTargetMode::reject;
  if (query_safe) return StoreTargetMode::both;
  return query_protection_unavailable ? StoreTargetMode::store_only
                                      : StoreTargetMode::reject;
}

// Retry only a protection lookup that could not be completed. A readable but
// unsafe target is always rejected immediately. The caller performs the full
// protection, byte-copy, and prologue checks on every attempt.
template <typename Probe, typename Wait>
bool retry_store_target(Probe probe, Wait wait, unsigned &attempts) {
  constexpr unsigned kMaxAttempts = 3;
  attempts = 0;
  for (; attempts < kMaxAttempts;) {
    ++attempts;
    const auto result = probe();
    if (result == StoreTargetProbeResult::safe) return true;
    if (result != StoreTargetProbeResult::protection_unavailable ||
        attempts == kMaxAttempts)
      return false;
    wait();
  }
  return false;
}

} // namespace homebrew_tab
