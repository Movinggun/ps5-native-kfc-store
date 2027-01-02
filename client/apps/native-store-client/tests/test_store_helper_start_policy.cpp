#include "../source/shellui/store_helper_start_policy.hpp"
#include "../source/shellui/store_helper_launcher_report.hpp"

#include <cassert>

int main() {
  using homebrew_tab::store_helper_retry_ms;
  using homebrew_tab::store_helper_start_due_ms;
  using homebrew_tab::store_helper_can_start;

  assert(store_helper_start_due_ms(0, true) == 0);
  assert(store_helper_start_due_ms(1000, false) == 16000);
  assert(store_helper_start_due_ms(1000, true) == 3000);
  assert(!store_helper_can_start(1999, 1000, false, true));
  assert(store_helper_can_start(3000, 1000, false, true));
  assert(!store_helper_can_start(3000, 1000, false, false));
  assert(store_helper_can_start(16000, 1000, false, false));
  assert(store_helper_can_start(3000, 1000, true, false));
  assert(!store_helper_can_start(0, 1000, false, true));

  const char ready[] =
      "version=1\nlauncher_pid=42\nshellui_pid=96\n"
      "shellui_generation=1234\nphase=ready\nbroker=0\nerror=0\n";
  long launcher_pid = 0;
  assert(homebrew_tab::store_launcher_report_matches_ready(
      ready, 96, 1234, &launcher_pid));
  assert(launcher_pid == 42);
  assert(!homebrew_tab::store_launcher_report_matches_ready(
      ready, 96, 1235, &launcher_pid));
  assert(!homebrew_tab::store_launcher_report_matches_ready(
      ready, 97, 1234, &launcher_pid));
  const char unfinished[] =
      "version=1\nlauncher_pid=42\nshellui_pid=96\n"
      "shellui_generation=1234\nphase=inject_returned\nbroker=0\nerror=0\n";
  assert(!homebrew_tab::store_launcher_report_matches_ready(
      unfinished, 96, 1234, &launcher_pid));
  const char broker_report[] =
      "version=1\nlauncher_pid=42\nshellui_pid=96\n"
      "shellui_generation=1234\nphase=ready\nbroker=1\nerror=0\n";
  assert(!homebrew_tab::store_launcher_report_matches_ready(
      broker_report, 96, 1234, &launcher_pid));
  const char trailing_report[] =
      "version=1\nlauncher_pid=42\nshellui_pid=96\n"
      "shellui_generation=1234\nphase=ready\nbroker=0\nerror=0\nextra=1\n";
  assert(!homebrew_tab::store_launcher_report_matches_ready(
      trailing_report, 96, 1234, &launcher_pid));

  // The direct path retains its established retry policy.
  assert(store_helper_retry_ms(false, false, 1) == 15000);
  assert(store_helper_retry_ms(false, true, 1) == 3000);

  // The fast path gets two bounded retries if the outer loader has not yet
  // unwound. It then returns to the established slower cadence.
  assert(store_helper_retry_ms(true, false, 1) == 3000);
  assert(store_helper_retry_ms(true, false, 2) == 3000);
  assert(store_helper_retry_ms(true, false, 3) == 15000);
  assert(store_helper_retry_ms(true, true, 3) == 3000);
}
