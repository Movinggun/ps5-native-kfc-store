// SPDX-License-Identifier: GPL-3.0-or-later
#include "../source/shellui/store_runtime_family_route.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

namespace {
bool parse(const std::string &text,
           std::array<std::uint32_t,
                      homebrew_tab::kRuntimeFamilyPageFields> &out) {
  std::vector<std::uint16_t> characters(text.begin(), text.end());
  return homebrew_tab::parse_runtime_family_page_status(
      characters.data(), static_cast<int>(characters.size()), out);
}
}

int main() {
  std::array<std::uint32_t, homebrew_tab::kRuntimeFamilyPageFields> values{};
  assert(parse("kfcpg1|17|2|1|1|20|20|20|250|45|0|1", values));
  assert(values[0] == 17 && values[1] == 2 && values[7] == 250);
  assert(!parse("kfcpg1|32|2|1|1|20|20|20|250|45|0|1", values));
  assert(!parse("kfcpg1|17|2|1|3|20|20|20|250|45|0|1", values));
  assert(!parse("kfcpg1|17|2|1|1|20|20|20|250|45|0|1|id", values));
  assert(!parse("kfcpg1|17|2|1|1|20|20|20|250|65000|0|1", values));
}
