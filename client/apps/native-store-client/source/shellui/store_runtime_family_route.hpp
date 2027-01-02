// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {

// This trial is selected by an exact Store prelude and a fresh, validated
// projection. Firmware numbers and Webpack module indices have no authority.
inline bool runtime_family_visual_preflight(bool store_prelude,
                                            bool has_bundle,
                                            bool has_projection,
                                            std::size_t stages,
                                            std::size_t category_length) {
  return store_prelude && has_bundle && has_projection &&
      stages >= 4 && stages <= 256 && category_length == 36;
}

constexpr std::size_t kRuntimeFamilyStatusFields = 50;
constexpr std::size_t kRuntimeFamilyActionFields = 24;
constexpr std::size_t kRuntimeFamilyRouteLatencyFields = 8;
constexpr std::size_t kRuntimeFamilyPageFields = 11;
constexpr std::size_t kRuntimeFamilyImageFields = 6;
constexpr std::size_t kRuntimeFamilyScanFields = 3;
constexpr std::size_t kRuntimeFamilyInstallFields = 15;
constexpr std::size_t kRuntimeNativeHandoffFields = 9;

// Numeric-only handoff telemetry. This never carries a nonce, product ID,
// account value, URL, or arbitrary Store text.
inline bool parse_runtime_native_handoff_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeNativeHandoffFields> &out) {
  constexpr char prefix[] = "kfcnh1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeNativeHandoffFields * 2 - 1) ||
      length > 64) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeNativeHandoffFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[3] > 1 || parsed[5] > 1 ||
      parsed[7] > 1 || parsed[8] > 1) return false;
  out = parsed;
  return true;
}

// A bounded, numeric-only Install marker distinguishes a native-ready UI
// state from a missing or rejected JS status poll. No account or product data.
inline bool parse_runtime_family_install_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyInstallFields> &out) {
  constexpr char prefix[] = "kfcinst1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyInstallFields * 2 - 1) ||
      length > 115) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyInstallFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[0] > 255 || parsed[9] > 9 ||
      parsed[10] > 1 || parsed[11] > 1) return false;
  out = parsed;
  return true;
}

// A separate short marker lets the icon handlers report after the bounded
// startup sampler ends. It carries only counters and one readiness bit.
inline bool parse_runtime_family_action_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyActionFields> &out) {
  constexpr char prefix[] = "kfcact1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyActionFields * 2 - 1) ||
      length > 164) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyActionFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[14] > 1 || parsed[19] > 511 ||
      parsed[20] > 4096) return false;
  out = parsed;
  return true;
}

// Optional, numeric-only navigation timing. The marker carries elapsed
// milliseconds and counts, never a route name, link, query, or clock value.
inline bool parse_runtime_family_route_latency_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyRouteLatencyFields> &out) {
  constexpr char prefix[] = "kfcrtl1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyRouteLatencyFields * 2 - 1) ||
      length > 80) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyRouteLatencyFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[1] > 2) return false;
  for (std::size_t i = 2; i <= 6; ++i)
    if (parsed[i] > 60000) return false;
  out = parsed;
  return true;
}

// Aggregated category-page geometry. It identifies which Store seam served a
// grid without carrying category IDs, titles, product IDs, URLs or search text.
inline bool parse_runtime_family_page_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyPageFields> &out) {
  constexpr char prefix[] = "kfcpg1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyPageFields * 2 - 1) ||
      length > 82) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyPageFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[0] > 31 || parsed[3] > parsed[1] ||
      parsed[4] > 1000 || parsed[5] > 1000 || parsed[6] > 1000 ||
      parsed[7] > 1000 || parsed[8] > 60000 || parsed[10] > 32)
    return false;
  out = parsed;
  return true;
}

// Counts only cached image-export shapes and the already attached image role.
// No module name, artwork URL, product ID, or other Store text crosses here.
inline bool parse_runtime_family_image_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyImageFields> &out) {
  constexpr char prefix[] = "kfcimg1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyImageFields * 2 - 1) ||
      length > 49) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyImageFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[0] > 4096 || parsed[1] > 4096 ||
      parsed[2] > 4096 || parsed[3] > 1 || parsed[4] > 4000 ||
      parsed[5] > 8) return false;
  out = parsed;
  return true;
}

// Bounded counts for naturally triggered cached-module scans. No module IDs,
// routes, account values, or Store text cross the diagnostic bridge.
inline bool parse_runtime_family_scan_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyScanFields> &out) {
  constexpr char prefix[] = "kfcsn1|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyScanFields * 2 - 1) ||
      length > 24) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyScanFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (65535u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  if (pos != length || parsed[1] > 60000 || parsed[2] > 32)
    return false;
  out = parsed;
  return true;
}

// Bounded, numeric-only JS status. Never accept arbitrary console text into a
// support file. Unknown module IDs use the numeric sentinel 99999.
inline bool parse_runtime_family_status(
    const std::uint16_t *chars, int length,
    std::array<std::uint32_t, kRuntimeFamilyStatusFields> &out) {
  constexpr char prefix[] = "kfcfam2|";
  constexpr int prefix_length = static_cast<int>(sizeof(prefix) - 1);
  if (!chars || length < prefix_length +
          static_cast<int>(kRuntimeFamilyStatusFields * 2 - 1) ||
      length > 307) return false;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kRuntimeFamilyStatusFields> parsed{};
  int pos = prefix_length;
  for (std::size_t slot = 0; slot < parsed.size(); ++slot) {
    if (pos >= length || chars[pos] < '0' || chars[pos] > '9') return false;
    std::uint32_t value = 0;
    do {
      const auto digit = static_cast<std::uint32_t>(chars[pos] - '0');
      if (value > (99999u - digit) / 10u) return false;
      value = value * 10u + digit;
      ++pos;
    } while (pos < length && chars[pos] >= '0' && chars[pos] <= '9');
    parsed[slot] = value;
    if (slot + 1 < parsed.size()) {
      if (pos >= length || chars[pos] != '|') return false;
      ++pos;
    }
  }
  // Before the natural Store entry is captured, moduleCount is unknown. The
  // JS observer uses 99999 for that state; retain those early status samples.
  if (pos != length || parsed[0] > 6 || parsed[2] > 3 ||
      (parsed[4] > 4096 && parsed[4] != 99999) ||
      parsed[7] > 8 || parsed[13] > 9 ||
      parsed[17] > 1 || parsed[18] > 5 || parsed[19] > 1 ||
      parsed[23] > 31 || parsed[24] > 15 || parsed[25] > 15 ||
      parsed[26] > 65535 || parsed[27] > 1 || parsed[28] > 1 ||
      parsed[29] > 1 || parsed[30] > 1 || parsed[37] > 2 ||
      parsed[47] > 2 || parsed[48] > 255 || parsed[49] > 7200)
    return false;
  out = parsed;
  return true;
}

} // namespace homebrew_tab
