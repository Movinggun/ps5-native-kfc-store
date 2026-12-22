#pragma once

#include "store_native_focus_probe.hpp"

#include <array>

namespace homebrew_tab {

// Diagnostic samples from five operator-labelled windows. The raw focused ID
// must stay in native memory; a report should expose only the assessment.
struct StoreNativeFocusRelationWindows {
  std::array<StoreNativeFocusSample, 3> home_before{};
  std::array<StoreNativeFocusSample, 3> store_catalog{};
  std::array<StoreNativeFocusSample, 3> store_detail{};
  std::array<StoreNativeFocusSample, 3> home_after{};
  std::array<StoreNativeFocusSample, 3> other_rnps{};
};

// Select the slot for one generation-bound, operator-labelled phase sample.
// Invalid phases or indices cannot write outside the five fixed windows.
StoreNativeFocusSample *store_native_focus_relation_slot(
    StoreNativeFocusRelationWindows &windows, unsigned phase,
    unsigned sample_index);

enum class StoreNativeFocusRelationAssessment {
  inconclusive,
  contradicted,
  distinct_in_tested_windows,
};

enum class StoreNativeFocusBuffer { first, second };

// Compare focused IDs even when sceSystemServiceGetAppId cannot map the
// Store/Home title IDs on this firmware. A distinct result is only a candidate
// for a later foreground adapter; it never authorizes an install.
StoreNativeFocusRelationAssessment assess_store_native_focus_relation(
    const StoreNativeFocusRelationWindows &windows);

// A separate, read-only comparison of the first 48 bytes from either existing
// SystemService output buffer. The raw bytes remain in native memory; an
// assessment is only a visibility candidate, never an install predicate.
StoreNativeFocusRelationAssessment assess_store_native_focus_prefix_relation(
    const StoreNativeFocusRelationWindows &windows,
    StoreNativeFocusBuffer buffer);

} // namespace homebrew_tab
