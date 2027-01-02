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
                      homebrew_tab::kRuntimeFamilyImageFields> &out) {
  std::vector<std::uint16_t> characters(text.begin(), text.end());
  return homebrew_tab::parse_runtime_family_image_status(
      characters.data(), static_cast<int>(characters.size()), out);
}
}

int main() {
  std::array<std::uint32_t, homebrew_tab::kRuntimeFamilyImageFields> values{};
  assert(parse("kfcimg1|1|3|2|0|250|1", values));
  assert(values[0] == 1 && values[1] == 3 && values[4] == 250);
  assert(!parse("kfcimg1|4097|0|0|0|0|1", values));
  assert(!parse("kfcimg1|1|0|0|2|0|1", values));
  assert(!parse("kfcimg1|1|0|0|1|4001|1", values));
  assert(!parse("kfcimg1|1|0|0|1|20|9", values));
  assert(!parse("kfcimg1|1|0|0|1|20|1|url", values));
  assert(!parse("kfcimg1|1|0|0|1|20|999999", values));
}
