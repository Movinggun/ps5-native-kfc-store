#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {

inline constexpr std::size_t kStoreVisualStatusFields = 8;

// Accept one Store-only ConsoleLog sample with eight decimal counters. The
// bridge never copies free-form text, URLs, JSON, or exception messages.
inline bool parse_store_visual_status(
    const std::uint16_t *text, int length,
    std::array<std::uint32_t, kStoreVisualStatusFields> &values) {
  static constexpr char prefix[] = "kfcv1|";
  if (!text || length < 21 || length > 96) return false;
  std::size_t pos = 0;
  for (std::size_t i = 0; i < sizeof(prefix) - 1; ++i, ++pos)
    if (text[pos] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, kStoreVisualStatusFields> parsed{};
  for (std::size_t field = 0; field < parsed.size(); ++field) {
    std::uint32_t value = 0;
    std::size_t digits = 0;
    while (pos < static_cast<std::size_t>(length) &&
           text[pos] >= '0' && text[pos] <= '9') {
      if (++digits > 6) return false;
      value = value * 10 + (text[pos++] - '0');
    }
    if (digits == 0 || value > 999999) return false;
    parsed[field] = value;
    if (field + 1 < parsed.size()) {
      if (pos >= static_cast<std::size_t>(length) || text[pos++] != '|')
        return false;
    }
  }
  if (pos != static_cast<std::size_t>(length) || parsed[0] > 1)
    return false;
  values = parsed;
  return true;
}

inline bool parse_store_visual_canary(
    const std::uint16_t *text, int length, std::array<std::uint32_t, 4> &flags) {
  static constexpr char prefix[] = "kfcc1|";
  if (!text || length != 13) return false;
  for (std::size_t i = 0; i < sizeof(prefix) - 1; ++i)
    if (text[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, 4> parsed{};
  for (std::size_t i = 0; i < parsed.size(); ++i) {
    const std::size_t position = 6 + i * 2;
    if (text[position] != '0' && text[position] != '1') return false;
    parsed[i] = text[position] - '0';
    if (i + 1 < parsed.size() && text[position + 1] != '|') return false;
  }
  flags = parsed;
  return true;
}

// Fixed one-shot BGS observer sample: state, entry, table, factory, restored.
// The observer does not access or serialize the BGS cache or module bodies.
inline bool parse_store_bgs_observer(
    const std::uint16_t *text, int length,
    std::array<std::uint32_t, 5> &values) {
  static constexpr char prefix[] = "kfcb1|";
  if (!text || length != 15) return false;
  for (std::size_t i = 0; i < sizeof(prefix) - 1; ++i)
    if (text[i] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, 5> parsed{};
  for (std::size_t i = 0; i < parsed.size(); ++i) {
    const std::size_t pos = 6 + i * 2;
    if (text[pos] < '0' || text[pos] > (i == 0 ? '3' : '1')) return false;
    parsed[i] = text[pos] - '0';
    if (i + 1 < parsed.size() && text[pos + 1] != '|') return false;
  }
  values = parsed;
  return true;
}

// Numeric status from the exact-hash-gated BGS shim. No cache content passes
// through this bridge. State is 0..8; the other counters saturate at 65535.
inline bool parse_store_bgs_shim(
    const std::uint16_t *text, int length,
    std::array<std::uint32_t, 7> &values) {
  static constexpr char prefix[] = "kfcm1|";
  if (!text || length < 19 || length > 48) return false;
  std::size_t pos = 0;
  for (std::size_t i = 0; i < sizeof(prefix) - 1; ++i, ++pos)
    if (text[pos] != static_cast<std::uint16_t>(prefix[i])) return false;
  std::array<std::uint32_t, 7> parsed{};
  for (std::size_t field = 0; field < parsed.size(); ++field) {
    std::uint32_t value = 0;
    std::size_t digits = 0;
    while (pos < static_cast<std::size_t>(length) &&
           text[pos] >= '0' && text[pos] <= '9') {
      if (++digits > 5) return false;
      value = value * 10 + (text[pos++] - '0');
    }
    if (digits == 0 || value > (field == 0 ? 8u : 65535u)) return false;
    parsed[field] = value;
    if (field + 1 < parsed.size()) {
      if (pos >= static_cast<std::size_t>(length) || text[pos++] != '|')
        return false;
    }
  }
  if (pos != static_cast<std::size_t>(length)) return false;
  values = parsed;
  return true;
}

} // namespace homebrew_tab
