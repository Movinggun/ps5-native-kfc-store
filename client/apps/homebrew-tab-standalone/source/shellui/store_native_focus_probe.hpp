#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace homebrew_tab {

using StoreFocusStatusFn = int (*)(void *, void *);
using StoreAppIdFn = int (*)(const char *);

struct StoreNativeFocusSample {
  int focus_status = -1;
  std::int32_t focused_app_id = 0;
  int store_app_id = -1;
  int home_app_id = -1;
  bool focused_id_valid = false;
  // Read-only diagnostic copies. They never leave native memory; focus.txt
  // reports only an equality assessment across controlled screen phases.
  std::array<std::uint8_t, 48> first_prefix{};
  std::array<std::uint8_t, 48> second_prefix{};
  bool prefixes_valid = false;
};

// These are diagnostic classifications, not authorization decisions. In
// particular, a Store match is only a candidate until a console measurement
// shows that Home and other RNPS scenes produce different native focus IDs.
enum class StoreNativeFocusClass : std::uint8_t {
  unavailable,
  invalid_app_mapping,
  aliased_app_mapping,
  store_candidate,
  home,
  other,
};

StoreNativeFocusClass classify_store_native_focus(
    const StoreNativeFocusSample &sample);

// Report only bounded counts to diagnostics; no title IDs or raw buffers.
struct StoreNativeFocusCounts {
  std::uint32_t unavailable = 0;
  std::uint32_t invalid_app_mapping = 0;
  std::uint32_t aliased_app_mapping = 0;
  std::uint32_t store_candidate = 0;
  std::uint32_t home = 0;
  std::uint32_t other = 0;
};

void count_store_native_focus(StoreNativeFocusCounts &counts,
                              StoreNativeFocusClass classification);

// The phase labels must come from a controlled console diagnostic, not Store
// JavaScript. This only assesses whether the native signal separates the
// tested screens; it never authorizes an install.
struct StoreNativeFocusWindows {
  StoreNativeFocusCounts home_before;
  StoreNativeFocusCounts store_catalog;
  StoreNativeFocusCounts store_detail;
  StoreNativeFocusCounts home_after;
  StoreNativeFocusCounts other_rnps;
};

enum class StoreNativeFocusAssessment : std::uint8_t {
  inconclusive,
  contradicted,
  distinct_in_tested_windows,
};

StoreNativeFocusAssessment assess_store_native_focus_windows(
    const StoreNativeFocusWindows &windows);

// Accept one exact, generation-bound diagnostic phase request. This format
// carries no title, account, or install data.
bool store_native_focus_phase_request(std::string_view contents,
                                      std::uint64_t generation,
                                      std::uint8_t expected_phase);

// Diagnostic only. A focused app ID has not yet been shown to distinguish
// NPXS40047 from Home on this console. Do not use this result to arm installs.
StoreNativeFocusSample sample_store_native_focus(StoreFocusStatusFn focus,
                                                 StoreAppIdFn app_id);

// PS5 SystemService adapter. Link only in a read-only console diagnostic build.
StoreNativeFocusSample sample_store_native_focus_ps5();
// Prefer this entry point for count-only console reports.
StoreNativeFocusClass classify_store_native_focus_ps5();

} // namespace homebrew_tab
