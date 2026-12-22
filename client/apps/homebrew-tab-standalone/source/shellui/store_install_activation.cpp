#include "store_install_activation.hpp"
#include "store_executor_name.hpp"

#include "../../../kfc-store-broker/include/session_handoff_protocol.h"

#include <array>
#include <vector>

namespace homebrew_tab {
namespace {

struct KeyGuard {
  std::array<std::uint8_t, 32> &key;
  ~KeyGuard() { kfc_handoff_scrub(key.data(), key.size()); }
};

} // namespace

StoreInstallActivationOutcome activate_store_install_candidate(
    StoreResidentIo &io, StoreResidentPrivateKey &private_key,
    std::uint64_t expected_launch_epoch, StoreInstallForeground &foreground,
    const StoreDeviceEnableEvidence &evidence,
    std::string_view executor_name, StoreInstallBridge &bridge,
    StorePressMessageChannel &channel, StoreInstallActivationPolicy policy) {
  // Never replace a bridge whose submission needs native reconciliation.
  if (bridge.pending_reconciliation())
    return StoreInstallActivationOutcome::reconciliation_required;
  channel.disarm();
  bridge.disarm();
  if (!policy.enable_live_install)
    return StoreInstallActivationOutcome::disabled;
  if (!valid_store_device_enable_evidence(evidence))
    return StoreInstallActivationOutcome::invalid_evidence;
  if (!foreground.is_current_store())
    return StoreInstallActivationOutcome::missing_foreground;
  // A display name is insufficient for the one-use KFS2 key. The bridge and
  // later presses must bind to this exact original Store executor instance.
  if (!is_store_executor(executor_name))
    return StoreInstallActivationOutcome::bridge_unavailable;
  if (!private_key.pending() ||
      private_key.epoch() != expected_launch_epoch)
    return StoreInstallActivationOutcome::missing_private_key;
  // A pinned helper lacking authenticated-only KFCQR cannot be enabled by
  // KFS2. Guest KFCQP visuals never satisfy this preflight.
  const StoreResidentReply projection = fetch_store_authenticated_projection(io);
  std::vector<std::string> ids;
  if (!StoreInstallBridge::parse_native_projection(projection, ids))
    return StoreInstallActivationOutcome::private_projection_unavailable;
  if (!foreground.is_current_store())
    return StoreInstallActivationOutcome::missing_foreground;
  std::array<std::uint8_t, 32> key{};
  KeyGuard key_guard{key};
  if (!private_key.take(expected_launch_epoch, key))
    return StoreInstallActivationOutcome::missing_private_key;

  const auto enabled = enable_store_device_install(io, key, evidence);
  if (enabled != StoreDeviceEnableOutcome::ready) {
    if (enabled == StoreDeviceEnableOutcome::helper_refused)
      return StoreInstallActivationOutcome::helper_refused;
    if (enabled == StoreDeviceEnableOutcome::uncertain)
      return StoreInstallActivationOutcome::helper_uncertain;
    return StoreInstallActivationOutcome::helper_error;
  }
  if (!foreground.is_current_store())
    return StoreInstallActivationOutcome::missing_foreground;
  if (bridge.arm_from_native_device_key(io, key, executor_name, evidence) !=
      StoreBridgeArmResult::ready)
    return StoreInstallActivationOutcome::bridge_unavailable;
  if (!foreground.is_current_store()) {
    bridge.disarm();
    return StoreInstallActivationOutcome::missing_foreground;
  }
  if (!channel.arm(bridge, executor_name)) {
    bridge.disarm();
    return StoreInstallActivationOutcome::channel_unavailable;
  }
  if (!foreground.is_current_store()) {
    channel.disarm();
    bridge.disarm();
    return StoreInstallActivationOutcome::missing_foreground;
  }
  return StoreInstallActivationOutcome::ready;
}

} // namespace homebrew_tab
