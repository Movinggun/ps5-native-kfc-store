#pragma once

#include <string_view>

namespace homebrew_tab {

// The live Mono GetName value includes the RNPS title and an instance UUID.
// Match that complete shape so only the original Store executor is probed.
inline bool is_store_executor(std::string_view name) {
  constexpr std::string_view prefix = "elysion (NPXS40047) [";
  if (!name.starts_with(prefix) || name.size() != prefix.size() + 37 ||
      name.back() != ']') return false;
  const std::string_view id = name.substr(prefix.size(), 36);
  for (std::size_t i = 0; i < id.size(); ++i) {
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (id[i] != '-') return false;
    } else if (!((id[i] >= '0' && id[i] <= '9') ||
                 (id[i] >= 'a' && id[i] <= 'f') ||
                 (id[i] >= 'A' && id[i] <= 'F'))) {
      return false;
    }
  }
  return true;
}

} // namespace homebrew_tab
