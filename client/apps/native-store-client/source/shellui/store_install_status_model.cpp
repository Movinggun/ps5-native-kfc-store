#include "store_install_status_model.hpp"

#include <string>

namespace homebrew_tab {
namespace {

bool valid_product(std::string_view id) {
  return !StoreInstallBridge::detail_view_id(id).empty();
}

unsigned broker_state_code(std::string_view value) {
  if (value == "idle") return 1;
  if (value == "accepted") return 2;
  if (value == "uncertain") return 3;
  if (value == "completed") return 4;
  if (value == "failed") return 5;
  if (value == "canceled") return 6;
  if (value == "not_signed_in") return 7;
  if (value == "busy") return 8;
  return 0;
}

const char *ui_name(StoreInstallUiState state) {
  switch (state) {
  case StoreInstallUiState::ready: return "ready";
  case StoreInstallUiState::accepted: return "accepted";
  case StoreInstallUiState::uncertain: return "uncertain";
  case StoreInstallUiState::completed: return "completed";
  case StoreInstallUiState::failed: return "failed";
  case StoreInstallUiState::transferring: return "transferring";
  case StoreInstallUiState::finalizing: return "finalizing";
  case StoreInstallUiState::dispatching: return "dispatching";
  default: return "unavailable";
  }
}

unsigned progress_percent(std::uint64_t downloaded, std::uint64_t total) {
  if (!total || downloaded > total) return 0;
  return static_cast<unsigned>(
      100.0 * static_cast<double>(downloaded) /
      static_cast<double>(total));
}

} // namespace

void StoreInstallStatusModel::activated(const StoreInstallBridge &bridge,
                                        StoreInstallForeground &foreground) {
  epoch_ = bridge.epoch();
  product_id_.clear();
  native_result_ = 0;
  native_acknowledged_ = false;
  reconciled_from_status_ = false;
  native_terminal_proven_ = false;
  observer_ready_ = false;
  baseline_idle_seen_ = false;
  kfcqi_accepted_ = false;
  kfcqs_completed_seen_ = false;
  require_running_transition_ = false;
  running_transition_seen_ = false;
  prior_terminal_state_.clear();
  retryable_rejection_ = false;
  last_result_ = StoreResidentResult::unavailable;
  broker_state_.clear();
  downloaded_bytes_ = total_bytes_ = 0;
  status_at_ = std::chrono::steady_clock::now();
  state_ = StoreInstallUiState::unavailable;
  if (!foreground.is_current_store()) epoch_ = 0;
}

void StoreInstallStatusModel::observer_captured(
    const StoreInstallBridge &bridge, const StorePressMessageChannel &channel,
    StoreInstallForeground &foreground, bool observer_reports_ready) {
  observer_captured_verified_epoch(bridge.epoch(),
      channel.armed_for_epoch(epoch_) && !bridge.pending_reconciliation(),
      foreground.is_current_store(),
      observer_reports_ready);
}

void StoreInstallStatusModel::observer_captured_verified_epoch(
    std::uint64_t activation_epoch, bool channel_armed,
    bool current_store_scene, bool observer_reports_ready) {
  observer_ready_ = observer_reports_ready && epoch_ &&
      activation_epoch == epoch_ && channel_armed && current_store_scene;
  if (!observer_ready_) {
    if (state_ != StoreInstallUiState::accepted &&
        state_ != StoreInstallUiState::uncertain &&
        state_ != StoreInstallUiState::completed &&
        state_ != StoreInstallUiState::failed &&
        state_ != StoreInstallUiState::transferring &&
        state_ != StoreInstallUiState::finalizing &&
        state_ != StoreInstallUiState::dispatching)
      state_ = StoreInstallUiState::unavailable;
    return;
  }
  if (state_ == StoreInstallUiState::unavailable && baseline_idle_seen_ &&
      last_result_ == StoreResidentResult::ready &&
      broker_state_ == "idle")
    state_ = StoreInstallUiState::ready;
}

bool StoreInstallStatusModel::begin_dispatch(
    std::string_view synthetic_product_id,
    const StoreInstallBridge &bridge) {
  if (!epoch_ || bridge.epoch() != epoch_ ||
      bridge.pending_reconciliation() ||
      !valid_product(synthetic_product_id)) return false;
  product_id_ = synthetic_product_id;
  state_ = StoreInstallUiState::dispatching;
  native_result_ = 0;
  native_acknowledged_ = false;
  reconciled_from_status_ = false;
  native_terminal_proven_ = false;
  kfcqi_accepted_ = false;
  retryable_rejection_ = false;
  downloaded_bytes_ = total_bytes_ = 0;
  status_at_ = std::chrono::steady_clock::now();
  return true;
}

void StoreInstallStatusModel::submitted(std::string_view synthetic_product_id,
                                        StoreInstallOutcome outcome,
                                        const StoreInstallBridge &bridge) {
  if (!epoch_ || bridge.epoch() != epoch_ ||
      !valid_product(synthetic_product_id)) return;
  if (outcome == StoreInstallOutcome::accepted &&
      bridge.pending_reconciliation()) {
    retryable_rejection_ = false;
    product_id_ = synthetic_product_id;
    native_acknowledged_ = true;
    reconciled_from_status_ = false;
    kfcqi_accepted_ = true;
    state_ = StoreInstallUiState::accepted;
  } else if (outcome == StoreInstallOutcome::uncertain &&
             bridge.pending_reconciliation()) {
    retryable_rejection_ = false;
    product_id_ = synthetic_product_id;
    native_acknowledged_ = false;
    reconciled_from_status_ = false;
    state_ = StoreInstallUiState::uncertain;
  } else if (outcome == StoreInstallOutcome::busy &&
             bridge.pending_reconciliation()) {
    retryable_rejection_ = false;
    // A busy response may refer to another product; do not attribute it.
    product_id_.clear();
    native_acknowledged_ = false;
    state_ = StoreInstallUiState::uncertain;
  } else if (outcome == StoreInstallOutcome::rejected) {
    product_id_ = synthetic_product_id;
    native_acknowledged_ = false;
    native_terminal_proven_ = false;
    retryable_rejection_ = true;
    state_ = StoreInstallUiState::failed;
  } else if (outcome == StoreInstallOutcome::failed) {
    retryable_rejection_ = false;
    product_id_ = synthetic_product_id;
    state_ = StoreInstallUiState::failed;
  }
  status_at_ = std::chrono::steady_clock::now();
}

bool StoreInstallStatusModel::begin_next_job(const StoreInstallBridge &bridge) {
  if (!epoch_ || bridge.epoch() != epoch_ ||
      !native_terminal_proven_ || bridge.pending_reconciliation() ||
      (state_ != StoreInstallUiState::completed &&
       state_ != StoreInstallUiState::failed)) return false;
  prior_terminal_state_ = broker_state_;
  product_id_.clear();
  state_ = StoreInstallUiState::ready;
  native_acknowledged_ = false;
  reconciled_from_status_ = false;
  native_terminal_proven_ = false;
  kfcqi_accepted_ = false;
  kfcqs_completed_seen_ = false;
  require_running_transition_ = true;
  running_transition_seen_ = false;
  retryable_rejection_ = false;
  downloaded_bytes_ = total_bytes_ = 0;
  status_at_ = std::chrono::steady_clock::now();
  return true;
}

bool StoreInstallStatusModel::begin_retry_job(const StoreInstallBridge &bridge) {
  if (!epoch_ || bridge.epoch() != epoch_ ||
      bridge.pending_reconciliation() ||
      state_ != StoreInstallUiState::failed || !retryable_rejection_)
    return false;
  prior_terminal_state_ = broker_state_;
  require_running_transition_ = prior_terminal_state_ == "completed" ||
      prior_terminal_state_ == "failed" ||
      prior_terminal_state_ == "canceled";
  product_id_.clear();
  state_ = StoreInstallUiState::ready;
  native_acknowledged_ = false;
  reconciled_from_status_ = false;
  native_terminal_proven_ = false;
  kfcqi_accepted_ = false;
  kfcqs_completed_seen_ = false;
  retryable_rejection_ = false;
  running_transition_seen_ = false;
  downloaded_bytes_ = total_bytes_ = 0;
  status_at_ = std::chrono::steady_clock::now();
  return true;
}

bool StoreInstallStatusModel::refresh_from_helper(StoreResidentIo &io,
                                                  StoreInstallBridge &bridge) {
  const StoreResidentStatus status = fetch_store_resident_status(io);
  observe_status(status, bridge);
  return status.result == StoreResidentResult::ready;
}

void StoreInstallStatusModel::observe_status(const StoreResidentStatus &status,
                                             StoreInstallBridge &bridge) {
  last_result_ = status.result;
  status_at_ = std::chrono::steady_clock::now();
  broker_state_ = status.result == StoreResidentResult::ready ?
      status.state : "";
  downloaded_bytes_ = status.downloaded_bytes;
  total_bytes_ = status.total_bytes;
  if (!epoch_ || bridge.epoch() != epoch_) {
    state_ = StoreInstallUiState::unavailable;
    return;
  }
  if (status.result != StoreResidentResult::ready || !status.ready ||
      !status.install_enabled) {
    state_ = bridge.pending_reconciliation() ?
        StoreInstallUiState::uncertain : StoreInstallUiState::unavailable;
    return;
  }
  if (!bridge.pending_reconciliation() && status.state == "idle")
    baseline_idle_seen_ = true;
  if (bridge.pending_reconciliation()) {
    // A lost KFCQI reply alone cannot identify a native install. The broker
    // may recover it from the helper's exact content-ID match and report only
    // the corresponding public synthetic product in a fresh KFCQS. The
    // pre-dispatch idle baseline and current epoch rule out a stale job.
    const bool exact_terminal = status.state == "completed" ||
        status.state == "failed" || status.state == "canceled";
    if (!native_acknowledged_ && baseline_idle_seen_ &&
        state_ == StoreInstallUiState::uncertain &&
        (status.state == "accepted" || exact_terminal) &&
        valid_product(product_id_) &&
        status.active_store_product_id == product_id_) {
      native_acknowledged_ = true;
      reconciled_from_status_ = true;
      // The per-attempt native helper token makes a direct terminal KFCQS
      // distinguishable from the preceding job even if no running poll was
      // observed between submissions.
      if (exact_terminal) running_transition_seen_ = true;
    }
    if (!native_acknowledged_ || !baseline_idle_seen_) {
      state_ = StoreInstallUiState::uncertain;
      return;
    }
    if (status.state == "completed") {
      if (require_running_transition_ && !running_transition_seen_ &&
          (prior_terminal_state_.empty() ||
           status.state == prior_terminal_state_)) {
        // A repeated terminal can still belong to the previous job.
        // Without a new accepted KFCQS transition it is ambiguous.
        state_ = StoreInstallUiState::uncertain;
        return;
      }
      state_ = StoreInstallUiState::completed;
      native_terminal_proven_ = true;
      kfcqs_completed_seen_ = true;
      bridge.release_after_native_reconciliation();
    } else if (status.state == "failed" || status.state == "canceled") {
      if (require_running_transition_ && !running_transition_seen_ &&
          (prior_terminal_state_.empty() ||
           status.state == prior_terminal_state_)) {
        state_ = StoreInstallUiState::uncertain;
        return;
      }
      state_ = StoreInstallUiState::failed;
      native_terminal_proven_ = true;
      native_result_ = status.native_result;
      bridge.release_after_native_reconciliation();
    } else if (status.state == "accepted") {
      running_transition_seen_ = true;
      // KFCQS has one accepted state while reporting transfer bytes. It
      // does not expose the native installer phase. Never claim completion
      // from byte counts alone; only the terminal state proves that.
      state_ = status.total_bytes > 0 &&
          status.downloaded_bytes == status.total_bytes ?
          StoreInstallUiState::finalizing :
          status.downloaded_bytes > 0 ?
          StoreInstallUiState::transferring :
          StoreInstallUiState::accepted;
    } else {
      state_ = StoreInstallUiState::uncertain;
    }
    return;
  }
  if (state_ == StoreInstallUiState::completed ||
      state_ == StoreInstallUiState::failed) return;
  state_ = observer_ready_ && baseline_idle_seen_ && status.state == "idle" ?
      StoreInstallUiState::ready : StoreInstallUiState::unavailable;
}

std::string StoreInstallStatusModel::script(bool signed_in,
                                            bool current_store_scene) const {
  StoreInstallUiState visible = state_;
  if (!signed_in || !current_store_scene || !epoch_)
    visible = StoreInstallUiState::unavailable;
  if (visible == StoreInstallUiState::ready &&
      !observer_ready_)
    visible = StoreInstallUiState::unavailable;
  if (visible == StoreInstallUiState::ready &&
      (status_at_ == std::chrono::steady_clock::time_point{} ||
       std::chrono::steady_clock::now() - status_at_ >
           std::chrono::seconds(5)))
    visible = StoreInstallUiState::unavailable;
  // BGS can assemble detail views before #1457 has loaded. Publish a short,
  // display-only hint from the fresh native idle baseline; the overlay shows
  // Install only if the pinned observer later reports ready on a detail fetch.
  // This hint does not authorize KFCQI and is never used by native gates.
  if (visible == StoreInstallUiState::unavailable && signed_in &&
      current_store_scene && epoch_ && !observer_ready_ &&
      baseline_idle_seen_ && last_result_ == StoreResidentResult::ready &&
      broker_state_ == "idle" &&
      status_at_ != std::chrono::steady_clock::time_point{} &&
      std::chrono::steady_clock::now() - status_at_ <=
          std::chrono::seconds(5))
    return "globalThis.__kfcStoreInstallStateV1="
           "{state:'armed',untilMs:Date.now()+120000};";
  if (visible == StoreInstallUiState::ready)
    return "globalThis.__kfcStoreInstallStateV1="
           "{state:'ready',untilMs:Date.now()+120000};";
  std::string result = "globalThis.__kfcStoreInstallStateV1={state:'";
  // The Store may show immediate pending feedback, but only the read-only
  // status endpoint exposes the distinct unacknowledged dispatching state.
  result += visible == StoreInstallUiState::dispatching ?
      "submitting" : ui_name(visible);
  result += '\'';
  if (visible != StoreInstallUiState::ready &&
      visible != StoreInstallUiState::unavailable &&
      valid_product(product_id_)) {
    result += ",productId:'";
    result += product_id_;
    result += '\'';
  }
  if (visible == StoreInstallUiState::transferring && total_bytes_ > 0 &&
      downloaded_bytes_ <= total_bytes_) {
    result += ",progress:" + std::to_string(
        progress_percent(downloaded_bytes_, total_bytes_));
  }
  result += "};";
  return result;
}

std::string StoreInstallStatusModel::status_json(
    bool signed_in, bool current_store_scene) const {
  StoreInstallUiState visible = state_;
  if (!signed_in || !current_store_scene || !epoch_)
    visible = StoreInstallUiState::unavailable;
  if (visible == StoreInstallUiState::ready && !observer_ready_)
    visible = StoreInstallUiState::unavailable;
  if (visible == StoreInstallUiState::ready &&
      (status_at_ == std::chrono::steady_clock::time_point{} ||
       std::chrono::steady_clock::now() - status_at_ >
           std::chrono::seconds(5)))
    visible = StoreInstallUiState::unavailable;
  const bool matched = visible != StoreInstallUiState::unavailable &&
      visible != StoreInstallUiState::ready && valid_product(product_id_);
  // The only variable text is an already-validated synthetic product ID.
  // This read-only status never carries a helper key, ticket, or URL.
  const unsigned progress =
      matched && total_bytes_ > 0 && downloaded_bytes_ <= total_bytes_ ?
      progress_percent(downloaded_bytes_, total_bytes_) : 0;
  return "{\"v\":1,\"state\":\"" + std::string(ui_name(visible)) +
      "\",\"productId\":\"" + (matched ? product_id_ : "") +
      "\",\"progress\":" + std::to_string(progress) +
      ",\"bytes\":" + std::to_string(matched ? downloaded_bytes_ : 0) +
      ",\"total\":" + std::to_string(matched ? total_bytes_ : 0) + "}";
}

std::string StoreInstallStatusModel::numeric_report(
    const StoreInstallBridge &bridge) const {
  return "bridge_epoch=" + std::to_string(epoch_) +
      "\nui_state=" + std::to_string(static_cast<unsigned>(state_)) +
      "\nkfcqs_result=" + std::to_string(static_cast<unsigned>(last_result_)) +
      "\nbroker_state=" + std::to_string(broker_state_code(broker_state_)) +
      "\nnative_acknowledged=" + std::to_string(native_acknowledged_ ? 1 : 0) +
      "\nreconciled_from_status=" +
          std::to_string(reconciled_from_status_ ? 1 : 0) +
      "\nnative_terminal_proven=" +
          std::to_string(native_terminal_proven_ ? 1 : 0) +
      "\nbaseline_idle_seen=" +
          std::to_string(baseline_idle_seen_ ? 1 : 0) +
      "\nkfcqi_accepted=" + std::to_string(kfcqi_accepted_ ? 1 : 0) +
      "\nkfcqs_completed_seen=" +
          std::to_string(kfcqs_completed_seen_ ? 1 : 0) +
      "\nrequire_running_transition=" +
          std::to_string(require_running_transition_ ? 1 : 0) +
      "\nrunning_transition_seen=" +
          std::to_string(running_transition_seen_ ? 1 : 0) +
      "\nretryable_rejection=" +
          std::to_string(retryable_rejection_ ? 1 : 0) +
      "\nobserver_ready=" + std::to_string(observer_ready_ ? 1 : 0) +
      "\npending_reconciliation=" +
          std::to_string(bridge.pending_reconciliation() ? 1 : 0) +
      "\ndownloaded_bytes=" + std::to_string(downloaded_bytes_) +
      "\ntotal_bytes=" + std::to_string(total_bytes_) + "\n";
}

} // namespace homebrew_tab
