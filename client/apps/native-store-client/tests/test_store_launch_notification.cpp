#include "store_launch_notification.hpp"

#include <cassert>
#include <cstring>

int main() {
  homebrew_tab::StoreLaunchNotification notices;
  assert(notices.hook_armed());
  assert(!notices.hook_armed());
  assert(notices.catalog_ready());
  assert(!notices.catalog_ready());
  assert(!notices.family_detected(0));
  assert(!notices.family_detected(1));
  assert(!notices.family_detected(4));
  assert(notices.family_detected(3));
  assert(!notices.family_detected(3));
  assert(!notices.family_detected(2));
  assert(notices.install_helper_ready());
  assert(!notices.install_helper_ready());
  assert(notices.install_activation_result());
  assert(!notices.install_activation_result());
  assert(notices.install_js_arm_ready());
  assert(!notices.install_js_arm_ready());
  assert(notices.install_js_status_ready());
  assert(!notices.install_js_status_ready());
  assert(notices.install_wait_diagnostic());
  assert(!notices.install_wait_diagnostic());
  assert(notices.install_activation_ready());
  assert(!notices.install_activation_ready());
  assert(notices.install_wait_followup());
  assert(!notices.install_wait_followup());
  assert(notices.install_ui_ready());
  assert(!notices.install_ui_ready());
  assert(std::strcmp(notices.claim_startup_failure_message(true),
                     "KFC Store: RunScript already hooked; Store hook not armed.") == 0);
  assert(!notices.claim_startup_failure_message(false));

  homebrew_tab::StoreLaunchNotification native_notices;
  assert(native_notices.family_detected(2));
  assert(!native_notices.family_detected(3));
  assert(std::strcmp(native_notices.claim_startup_failure_message(false),
                     "KFC Store: Startup failed. See /user/data/HomebrewTabRuntime/status.txt.") == 0);
  return 0;
}
