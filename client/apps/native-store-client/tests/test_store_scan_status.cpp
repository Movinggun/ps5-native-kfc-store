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
                      homebrew_tab::kRuntimeFamilyScanFields> &out) {
  std::vector<std::uint16_t> characters(text.begin(), text.end());
  return homebrew_tab::parse_runtime_family_scan_status(
      characters.data(), static_cast<int>(characters.size()), out);
}
}

int main() {
  std::array<std::uint32_t, homebrew_tab::kRuntimeFamilyScanFields> values{};
  assert(parse("kfcsn1|435|250|3", values));
  assert(values[0] == 435 && values[1] == 250 && values[2] == 3);
  assert(!parse("kfcsn1|1|60001|1", values));
  assert(!parse("kfcsn1|1|1|33", values));
  assert(!parse("kfcsn1|1|1|1|url", values));
  assert(!parse("kfcsn1|1|1|-1", values));
  assert(!parse("kfcsn1|65536|1|1", values));
}
