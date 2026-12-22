#include "store_native_focus_probe.hpp"

#include <cstring>
#include <cstdio>
#include <limits>

namespace homebrew_tab {

StoreNativeFocusSample sample_store_native_focus(StoreFocusStatusFn focus,
                                                 StoreAppIdFn app_id) {
  StoreNativeFocusSample out;
  if (!focus || !app_id) return out;
  // FW 11.60 diagnostic evidence reports an int32 focused app ID at the
  // beginning of the first buffer. Keep both buffers generously sized and
  // aligned while firmware 13.20 is measured independently.
  alignas(16) unsigned char first[1024]{};
  alignas(16) unsigned char second[1024]{};
  out.focus_status = focus(first, second);
  if (out.focus_status == 0) {
    std::memcpy(&out.focused_app_id, first, sizeof(out.focused_app_id));
    out.focused_id_valid = out.focused_app_id > 0;
    std::memcpy(out.first_prefix.data(), first, out.first_prefix.size());
    std::memcpy(out.second_prefix.data(), second, out.second_prefix.size());
    out.prefixes_valid = true;
  }
  out.store_app_id = app_id("NPXS40047");
  out.home_app_id = app_id("NPXS40002");
  return out;
}

StoreNativeFocusClass classify_store_native_focus(
    const StoreNativeFocusSample &sample) {
  if (sample.focus_status != 0 || !sample.focused_id_valid ||
      sample.focused_app_id <= 0) return StoreNativeFocusClass::unavailable;
  if (sample.store_app_id <= 0 || sample.home_app_id <= 0)
    return StoreNativeFocusClass::invalid_app_mapping;
  if (sample.store_app_id == sample.home_app_id)
    return StoreNativeFocusClass::aliased_app_mapping;
  if (sample.focused_app_id == sample.store_app_id)
    return StoreNativeFocusClass::store_candidate;
  if (sample.focused_app_id == sample.home_app_id)
    return StoreNativeFocusClass::home;
  return StoreNativeFocusClass::other;
}

void count_store_native_focus(StoreNativeFocusCounts &counts,
                              StoreNativeFocusClass classification) {
  std::uint32_t *counter = nullptr;
  switch (classification) {
    case StoreNativeFocusClass::unavailable: counter = &counts.unavailable; break;
    case StoreNativeFocusClass::invalid_app_mapping:
      counter = &counts.invalid_app_mapping; break;
    case StoreNativeFocusClass::aliased_app_mapping:
      counter = &counts.aliased_app_mapping; break;
    case StoreNativeFocusClass::store_candidate:
      counter = &counts.store_candidate; break;
    case StoreNativeFocusClass::home: counter = &counts.home; break;
    case StoreNativeFocusClass::other: counter = &counts.other; break;
  }
  if (counter && *counter != std::numeric_limits<std::uint32_t>::max())
    ++*counter;
}

namespace {

std::uint64_t total(const StoreNativeFocusCounts &counts) {
  return static_cast<std::uint64_t>(counts.unavailable) +
         counts.invalid_app_mapping + counts.aliased_app_mapping +
         counts.store_candidate + counts.home + counts.other;
}

bool usable(const StoreNativeFocusCounts &counts) {
  return total(counts) >= 3 && counts.unavailable == 0 &&
         counts.invalid_app_mapping == 0 && counts.aliased_app_mapping == 0;
}

} // namespace

StoreNativeFocusAssessment assess_store_native_focus_windows(
    const StoreNativeFocusWindows &windows) {
  const auto &before = windows.home_before;
  const auto &catalog = windows.store_catalog;
  const auto &detail = windows.store_detail;
  const auto &after = windows.home_after;
  const auto &other = windows.other_rnps;
  if (!usable(before) || !usable(catalog) || !usable(detail) ||
      !usable(after) || !usable(other))
    return StoreNativeFocusAssessment::inconclusive;
  if (before.store_candidate || after.store_candidate ||
      other.store_candidate || !catalog.store_candidate ||
      !detail.store_candidate)
    return StoreNativeFocusAssessment::contradicted;
  if (catalog.store_candidate != total(catalog) ||
      detail.store_candidate != total(detail))
    return StoreNativeFocusAssessment::inconclusive;
  return StoreNativeFocusAssessment::distinct_in_tested_windows;
}

bool store_native_focus_phase_request(std::string_view contents,
                                      std::uint64_t generation,
                                      std::uint8_t expected_phase) {
  if (!generation || expected_phase < 1 || expected_phase > 5)
    return false;
  char expected[64]{};
  const int length = std::snprintf(expected, sizeof(expected),
      "generation=%llu\nphase=%u\n",
      static_cast<unsigned long long>(generation), expected_phase);
  return length > 0 && length < static_cast<int>(sizeof(expected)) &&
      contents == std::string_view(expected, static_cast<std::size_t>(length));
}

} // namespace homebrew_tab
