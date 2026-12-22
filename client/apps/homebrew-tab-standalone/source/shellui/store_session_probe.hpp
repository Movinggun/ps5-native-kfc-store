#pragma once

namespace homebrew_tab {

struct StoreSessionProbeResult {
  bool sandbox_listed = false;
  unsigned kfc_slots = 0;
  bool config_openable = false;
  bool session_openable = false;
  bool authenticated = false;
  bool projection_valid = false;
  unsigned store_safe_bytes = 0;

  bool operator==(const StoreSessionProbeResult &) const = default;
};

// Run only on the native worker. The bearer is parsed and checked by the
// broker in process memory, then cleared before returning. No install is sent.
StoreSessionProbeResult run_store_session_probe();

// The direct-install build uses console identity, not the legacy KFC Shop
// sandbox session. One failed read-only probe is sufficient to record whether
// that old session is visible; keep legacy diagnostic builds retrying until
// they authenticate.
inline bool store_session_probe_complete_after_attempt(
    bool direct_install_live, const StoreSessionProbeResult &result) {
  return direct_install_live || result.authenticated;
}

} // namespace homebrew_tab
