#pragma once

#include "store_install_bridge.hpp"
#include "store_native_install_confirmation.hpp"

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StoreInstallUiState : unsigned {
  unavailable = 0,
  ready = 1,
  accepted = 2,
  uncertain = 3,
  completed = 4,
  failed = 5,
  transferring = 6,
  finalizing = 7,
  dispatching = 8,
};

// Native-only presentation and reconciliation for a single Store press.
// KFCQS is read on the worker; only fixed state names and a synthetic Store
// product ID may enter JavaScript. A backend HTTP transfer is never accepted
// as native completion. An uncertain KFCQI result remains pending until the
// broker proves the exact active synthetic product through native status;
// a bare terminal state never resolves an uncertain request.
class StoreInstallStatusModel final {
public:
  void activated(const StoreInstallBridge &bridge,
                 StoreInstallForeground &foreground);
  void observer_captured(const StoreInstallBridge &bridge,
                         const StorePressMessageChannel &channel,
                         StoreInstallForeground &foreground,
                         bool observer_reports_ready);
  // For a coordinator whose dedicated dispatcher owns the mutable bridge.
  // The caller supplies the immutable activation epoch and independently
  // verified channel, native scene, and observer facts without racing bridge.
  void observer_captured_verified_epoch(std::uint64_t activation_epoch,
      bool channel_armed, bool current_store_scene,
      bool observer_reports_ready);
  void submitted(std::string_view synthetic_product_id,
                 StoreInstallOutcome outcome, const StoreInstallBridge &bridge);
  // The verified press has entered native dispatch, but KFCQI has not yet
  // accepted an install. This is presentation only and grants no install right.
  bool begin_dispatch(std::string_view synthetic_product_id,
                      const StoreInstallBridge &bridge);
  // A later queued job shares the enabled helper. A repeated terminal state
  // needs a fresh nonterminal KFCQS transition before it proves this job.
  bool begin_next_job(const StoreInstallBridge &bridge);
  // An explicit pre-acceptance rejection has no native job to reconcile.
  // Keep the failed product visible for Retry until a fresh press is admitted.
  bool begin_retry_job(const StoreInstallBridge &bridge);
  bool refresh_from_helper(StoreResidentIo &io, StoreInstallBridge &bridge);
  void observe_status(const StoreResidentStatus &status,
                      StoreInstallBridge &bridge);

  StoreInstallUiState state() const { return state_; }
  bool idle_baseline_seen() const { return baseline_idle_seen_; }
  bool native_terminal_proven() const { return native_terminal_proven_; }
  bool reconciled_from_status() const { return reconciled_from_status_; }
  bool retryable_rejection() const { return retryable_rejection_; }
  int native_result() const { return native_result_; }
  std::string_view broker_state() const { return broker_state_; }
  std::string script(bool signed_in, bool current_store_scene) const;
  std::string status_json(bool signed_in, bool current_store_scene) const;
  std::string numeric_report(const StoreInstallBridge &bridge) const;

private:
  std::uint64_t epoch_ = 0;
  std::string product_id_;
  StoreInstallUiState state_ = StoreInstallUiState::unavailable;
  StoreResidentResult last_result_ = StoreResidentResult::unavailable;
  std::string broker_state_;
  std::uint64_t downloaded_bytes_ = 0;
  std::uint64_t total_bytes_ = 0;
  bool native_acknowledged_ = false;
  bool reconciled_from_status_ = false;
  bool native_terminal_proven_ = false;
  bool observer_ready_ = false;
  bool baseline_idle_seen_ = false;
  bool kfcqi_accepted_ = false;
  bool kfcqs_completed_seen_ = false;
  bool require_running_transition_ = false;
  bool running_transition_seen_ = false;
  std::string prior_terminal_state_;
  bool retryable_rejection_ = false;
  int native_result_ = 0;
  std::chrono::steady_clock::time_point status_at_{};
};

} // namespace homebrew_tab
