#pragma once

#include "store_native_install_confirmation.hpp"
#include "store_resident_private_key.hpp"

#include <cstdint>
#include <string_view>

namespace homebrew_tab {

enum class StoreInstallActivationOutcome {
  disabled,
  ready,
  invalid_evidence,
  missing_foreground,
  missing_private_key,
  private_projection_unavailable,
  helper_refused,
  helper_uncertain,
  helper_error,
  bridge_unavailable,
  channel_unavailable,
  reconciliation_required,
};

// A source-only opt-in. The current Store build never passes this flag.
struct StoreInstallActivationPolicy {
  bool enable_live_install = false;
};

// Worker-thread-only opt-in candidate. The caller must supply a native Store
// foreground predicate established by console measurement and a working
// title-specific native consent route for each later press. A Store JS state,
// ConsoleLog marker, or account session cannot supply those facts.
//
// This consumes a fresh helper key exactly once, enables KFS2, and arms the
// precise Store press channel only after the helper confirms installEnabled.
// The caller may show an Install CTA only for `ready`. Every later press must
// still pass StoreNativeInstallCorroborator before KFCQI is sent.
StoreInstallActivationOutcome activate_store_install_candidate(
    StoreResidentIo &io, StoreResidentPrivateKey &private_key,
    std::uint64_t expected_launch_epoch, StoreInstallForeground &foreground,
    const StoreDeviceEnableEvidence &evidence,
    std::string_view executor_name, StoreInstallBridge &bridge,
    StorePressMessageChannel &channel,
    StoreInstallActivationPolicy policy = {});

} // namespace homebrew_tab
