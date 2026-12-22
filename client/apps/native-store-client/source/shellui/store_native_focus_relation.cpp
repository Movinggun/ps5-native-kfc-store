#include "store_native_focus_relation.hpp"

#include <cstdint>

namespace homebrew_tab {
namespace {

bool stable_id(const std::array<StoreNativeFocusSample, 3> &samples,
               std::int32_t &id) {
  id = 0;
  for (const auto &sample : samples) {
    if (sample.focus_status != 0 || !sample.focused_id_valid ||
        sample.focused_app_id <= 0) return false;
    if (!id) id = sample.focused_app_id;
    else if (sample.focused_app_id != id) return false;
  }
  return id > 0;
}

bool stable_prefix(const std::array<StoreNativeFocusSample, 3> &samples,
                   StoreNativeFocusBuffer buffer,
                   std::array<std::uint8_t, 48> &value) {
  for (unsigned i = 0; i < samples.size(); ++i) {
    const auto &sample = samples[i];
    if (sample.focus_status != 0 || !sample.prefixes_valid) return false;
    const auto &current = buffer == StoreNativeFocusBuffer::first
        ? sample.first_prefix : sample.second_prefix;
    if (i == 0) value = current;
    else if (current != value) return false;
  }
  return true;
}

} // namespace

StoreNativeFocusSample *store_native_focus_relation_slot(
    StoreNativeFocusRelationWindows &windows, unsigned phase,
    unsigned sample_index) {
  if (sample_index >= 3) return nullptr;
  switch (phase) {
    case 1: return &windows.home_before[sample_index];
    case 2: return &windows.store_catalog[sample_index];
    case 3: return &windows.store_detail[sample_index];
    case 4: return &windows.home_after[sample_index];
    case 5: return &windows.other_rnps[sample_index];
    default: return nullptr;
  }
}

StoreNativeFocusRelationAssessment assess_store_native_focus_relation(
    const StoreNativeFocusRelationWindows &windows) {
  std::int32_t before = 0, catalog = 0, detail = 0, after = 0, other = 0;
  if (!stable_id(windows.home_before, before) ||
      !stable_id(windows.store_catalog, catalog) ||
      !stable_id(windows.store_detail, detail) ||
      !stable_id(windows.home_after, after) ||
      !stable_id(windows.other_rnps, other) ||
      before != after || catalog != detail)
    return StoreNativeFocusRelationAssessment::inconclusive;
  if (catalog == before || catalog == other)
    return StoreNativeFocusRelationAssessment::contradicted;
  return StoreNativeFocusRelationAssessment::distinct_in_tested_windows;
}

StoreNativeFocusRelationAssessment assess_store_native_focus_prefix_relation(
    const StoreNativeFocusRelationWindows &windows,
    StoreNativeFocusBuffer buffer) {
  std::array<std::uint8_t, 48> before{}, catalog{}, detail{}, after{}, other{};
  if (!stable_prefix(windows.home_before, buffer, before) ||
      !stable_prefix(windows.store_catalog, buffer, catalog) ||
      !stable_prefix(windows.store_detail, buffer, detail) ||
      !stable_prefix(windows.home_after, buffer, after) ||
      !stable_prefix(windows.other_rnps, buffer, other) ||
      before != after || catalog != detail)
    return StoreNativeFocusRelationAssessment::inconclusive;
  if (catalog == before || catalog == other)
    return StoreNativeFocusRelationAssessment::contradicted;
  return StoreNativeFocusRelationAssessment::distinct_in_tested_windows;
}

} // namespace homebrew_tab
