#pragma once

#include "store_resident_client.hpp"

#include <cstdint>
#include <string_view>

namespace homebrew_tab {

// A native Store observer must establish both facts. Neither field may be
// sourced from a Store page, URL, or arbitrary JavaScript call.
struct VerifiedStoreInstallAction {
  bool original_store_cta = false;
  bool id_in_native_projection = false;
};

enum class StoreInstallOutcome {
  unauthorized_action,
  invalid_id,
  invalid_key,
  helper_unavailable,
  helper_disabled,
  io_error,
  invalid_frame,
  helper_refused,
  accepted,
  busy,
  // A proof may have reached the helper without a trustworthy final reply.
  // Reconcile native status; never automatically retry this action.
  uncertain,
  completed,
  failed,
  // The helper gave a definite negative reply before AppInstUtil accepted a
  // package. The same or another product may be submitted with a fresh press.
  rejected,
};

enum class StoreInstallRejectionReason : unsigned {
  none = 0,
  invalid_ticket = 1,
  installer_unavailable = 2,
  installer_rejected = 3,
  package_unavailable = 4,
  // The helper replied after proof verification, before any native submit.
  catalog_unavailable = 5,
};

struct StoreInstallDiagnostic {
  StoreInstallRejectionReason rejection_reason =
      StoreInstallRejectionReason::none;
  bool native_result_present = false;
  int native_result = 0;
};

// Inert until an explicit native caller supplies a verified Store action and
// the private per-launch key. This module is not linked into HomebrewTabShell.
// It never receives a package ID, bearer, ticket URL, or Store JS callback.
StoreInstallOutcome request_store_install_from_verified_action(
    StoreResidentIo &io, VerifiedStoreInstallAction action,
    std::string_view synthetic_id, const std::uint8_t action_key[32],
    StoreInstallDiagnostic *diagnostic = nullptr);

} // namespace homebrew_tab
