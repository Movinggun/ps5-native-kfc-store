#include "../source/shellui/store_diagnostic_log.hpp"
#include <cassert>
#include <vector>

int main() {
  StoreDiagnosticLog log;
  unsigned revision = 99;
  auto send = [&](const std::string &s) {
    std::vector<std::uint16_t> text(s.begin(), s.end());
    return log.accept(text.data(), static_cast<int>(text.size()));
  };
  assert(!log.accept(nullptr, 12));
  assert(!send("ordinary log"));
  assert(!send("kfcdiag1|{\n}"));
  assert(log.snapshot(revision).empty() && revision == 0);
  assert(send("kfcdiag1|{}"));
  assert(log.snapshot(revision) == "{}\n" && revision == 1);
  const std::string line = "kfcdiag1|{\"message\":\"" + std::string(2900, 'a') + "\"}";
  for (int i = 0; i < 100; ++i) assert(send(line));
  auto report = log.snapshot(revision);
  assert(report.size() <= 32768 && report.back() == '\n');
  unsigned unchanged;
  assert(send(line));
  assert(log.snapshot(unchanged) == report && unchanged == revision);
}
