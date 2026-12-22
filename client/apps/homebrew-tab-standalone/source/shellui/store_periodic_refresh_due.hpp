#pragma once

#include <cstdint>

namespace homebrew_tab {

struct StorePeriodicRefreshDue {
  bool visual = false;
  bool account = false;
};

// The catalog and account feeds have independent deadlines. A catalog fetch
// can consume the entire visual interval, so an else-if schedule can leave a
// mounted Store with its first (possibly transient) account error forever.
inline StorePeriodicRefreshDue store_periodic_refresh_due(
    bool helper_started, std::uint64_t now_ms,
    std::uint64_t last_visual_ms, std::uint64_t last_account_ms,
    bool account_signed_in) {
  if (!helper_started || !now_ms) return {};
  const auto due = [now_ms](std::uint64_t last_ms,
                            std::uint64_t interval_ms) {
    return now_ms >= last_ms &&
        (!last_ms || now_ms - last_ms >= interval_ms);
  };
  return {due(last_visual_ms, 3000),
          due(last_account_ms, account_signed_in ? 10000 : 3000)};
}

// Queue and saved-package requests require an authenticated account. During
// recovery they only occupy the same worker that serves the local account
// status endpoint, delaying the next account retry and mounted UI update.
inline bool store_account_auxiliary_refresh_due(
    bool helper_started, bool account_signed_in, std::uint64_t now_ms,
    std::uint64_t last_refresh_ms) {
  return helper_started && account_signed_in && now_ms &&
      now_ms >= last_refresh_ms &&
      (!last_refresh_ms || now_ms - last_refresh_ms >= 15000);
}

} // namespace homebrew_tab
