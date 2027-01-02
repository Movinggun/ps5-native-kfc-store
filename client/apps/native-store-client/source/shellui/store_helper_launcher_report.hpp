// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace homebrew_tab {

inline bool store_launcher_report_matches_ready(const char *report,
                                                long shellui_pid,
                                                std::uint64_t generation,
                                                long *launcher_pid) {
  if (!report || !launcher_pid || shellui_pid <= 1 || !generation) return false;
  unsigned version = 0, broker = 0;
  long sender = 0, target = 0;
  unsigned long long target_generation = 0;
  int error = -1, consumed = 0;
  char phase[32] = {};
  const int fields = std::sscanf(
      report,
      "version=%u\nlauncher_pid=%ld\nshellui_pid=%ld\n"
      "shellui_generation=%llu\nphase=%31[^\n]\nbroker=%u\nerror=%d\n%n",
      &version, &sender, &target, &target_generation, phase, &broker,
      &error, &consumed);
  if (fields != 7 || consumed <= 0 || report[consumed] != '\0' ||
      version != 1 || sender <= 1 || sender == target ||
      target != shellui_pid || target_generation != generation ||
      std::strcmp(phase, "ready") != 0 || broker != 0 || error != 0)
    return false;
  *launcher_pid = sender;
  return true;
}

} // namespace homebrew_tab
