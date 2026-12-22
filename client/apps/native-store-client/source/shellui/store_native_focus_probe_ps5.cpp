#include "store_native_focus_probe.hpp"

extern "C" int sceSystemServiceGetAppFocusedAppStatus(void *, void *);
extern "C" int sceSystemServiceGetAppId(const char *);

namespace homebrew_tab {

StoreNativeFocusSample sample_store_native_focus_ps5() {
  return sample_store_native_focus(
      sceSystemServiceGetAppFocusedAppStatus, sceSystemServiceGetAppId);
}

StoreNativeFocusClass classify_store_native_focus_ps5() {
  return classify_store_native_focus(sample_store_native_focus_ps5());
}

} // namespace homebrew_tab
