#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace homebrew_tab {

struct StoreRunArg {
  std::array<char, 96> name{};
  bool byte_array = false;
};

inline StoreRunArg describe_store_run_arg(std::string_view observed) {
  StoreRunArg out;
  out.byte_array = observed == "System.Byte[]";
  if (observed.empty() || observed.size() >= out.name.size()) {
    constexpr std::string_view label = "(unavailable_or_overlong)";
    for (std::size_t i = 0; i < label.size(); ++i) out.name[i] = label[i];
    return out;
  }
  for (std::size_t i = 0; i < observed.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(observed[i]);
    out.name[i] = c >= 0x20 && c <= 0x7e ? static_cast<char>(c) : '?';
  }
  return out;
}

} // namespace homebrew_tab
