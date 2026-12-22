#pragma once

#include "store_resident_client.hpp"

#include <array>
#include <cstdint>
#include <span>

namespace homebrew_tab {

enum class StoreDeviceEnableOutcome {
  invalid_gate,
  invalid_key,
  helper_unavailable,
  helper_refused,
  io_error,
  invalid_frame,
  uncertain,
  ready,
};

// Native-only, worker-thread candidate. The action key is derived from the
// same fresh nonce used to patch and launch the pinned resident helper; it
// must never be copied into Store JS, logs, or persistent storage.
struct StoreDeviceEnableEvidence {
  std::uint8_t mode = 0;
  std::array<std::uint8_t, 32> active_hbc_sha256{};
  bool native_confirmation_verified = false;
  bool native_store_foreground_verified = false;
  bool shape_mode_opted_in = false;
};

bool valid_store_device_enable_evidence(
    const StoreDeviceEnableEvidence &evidence);

// An uncertain result means a proof may have reached the helper; query status
// and reconcile before any new attempt. This function never retries.
StoreDeviceEnableOutcome enable_store_device_install(
    StoreResidentIo &io, std::span<const std::uint8_t, 32> action_key,
    const StoreDeviceEnableEvidence &evidence);

} // namespace homebrew_tab
