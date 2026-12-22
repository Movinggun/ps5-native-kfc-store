#pragma once

#include "store_native_install_confirmation.hpp"
#include "store_press_message_channel.hpp"

#include <cstdint>
#include <string>

namespace homebrew_tab {

struct StoreInstallObserverArmScript {
  std::uint64_t bridge_epoch = 0;
  std::string js;
  std::string json;
  explicit operator bool() const {
    return bridge_epoch != 0 && !js.empty() && !json.empty();
  }
};

// Build on the native worker after activation and before the *next* Store
// RunScript. The hook may evaluate this immutable script only after verifying
// the same bridge epoch and current native Store scene, and before BGS #606.
// This does not enable KFS2 or authorize KFCQI. A late capture on a bundle
// whose #1457 module is already loaded is deliberately unsupported.
StoreInstallObserverArmScript make_store_install_observer_arm_script(
    const StoreInstallBridge &bridge, const StorePressMessageChannel &channel,
    StoreInstallForeground &foreground);

} // namespace homebrew_tab
