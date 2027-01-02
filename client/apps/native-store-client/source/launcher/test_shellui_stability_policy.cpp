#include "shellui_stability_policy.hpp"

#include <cassert>
#include <cstdint>

int main() {
  using homebrew_tab::shellui_stability_samples;
  constexpr std::uint64_t start = 1798843658;
  constexpr std::uint64_t generation = (start << 32) | 123456u;
  assert(shellui_stability_samples(generation, start + 29) == 40);
  assert(shellui_stability_samples(generation, start + 30) == 4);
  assert(shellui_stability_samples(generation, start + 600) == 4);
  assert(shellui_stability_samples(0, start + 600) == 40);
  assert(shellui_stability_samples((start << 32) | 1000000u,
                                   start + 600) == 40);
  assert(shellui_stability_samples(generation, start - 1) == 40);
  assert(shellui_stability_samples((1ull << 32) | 123456u,
                                   start + 600) == 40);
}
