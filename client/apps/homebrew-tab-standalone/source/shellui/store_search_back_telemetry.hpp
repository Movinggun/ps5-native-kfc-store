// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace homebrew_tab {

struct StoreSearchBackTelemetry {
  unsigned state = 0;
  unsigned eligible = 0;
  unsigned handled = 0;
  unsigned delegated = 0;
  unsigned errors = 0;
};

enum class StoreSearchBackParse {
  no_match,
  accepted,
  rejected,
};

// Accepts only a fixed ASCII, count-only marker. The Store never supplies a
// game title, query, account data, route, or arbitrary text to this channel.
inline StoreSearchBackParse parse_store_search_back_telemetry(
    const std::uint16_t *chars, int length, StoreSearchBackTelemetry &out) {
  constexpr char prefix[] = "kfcsback1|";
  constexpr int prefix_length = sizeof(prefix) - 1;
  if (!chars || length < prefix_length) return StoreSearchBackParse::no_match;
  for (int i = 0; i < prefix_length; ++i)
    if (chars[i] != static_cast<std::uint16_t>(prefix[i]))
      return StoreSearchBackParse::no_match;
  if (length > 64) return StoreSearchBackParse::rejected;

  unsigned values[5]{};
  int cursor = prefix_length;
  for (unsigned field = 0; field < 5; ++field) {
    unsigned value = 0;
    unsigned digits = 0;
    while (cursor < length && chars[cursor] >= '0' && chars[cursor] <= '9') {
      if (++digits > 5) return StoreSearchBackParse::rejected;
      value = value * 10 + (chars[cursor++] - '0');
      if (value > 65535) return StoreSearchBackParse::rejected;
    }
    if (!digits || (field < 4 &&
        (cursor >= length || chars[cursor++] != '|')) ||
        (field == 4 && cursor != length))
      return StoreSearchBackParse::rejected;
    values[field] = value;
  }
  if (values[0] > 5) return StoreSearchBackParse::rejected;
  out = {values[0], values[1], values[2], values[3], values[4]};
  return StoreSearchBackParse::accepted;
}

}  // namespace homebrew_tab
