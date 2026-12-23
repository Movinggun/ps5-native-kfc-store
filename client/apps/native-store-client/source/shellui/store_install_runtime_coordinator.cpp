#include "store_install_runtime_coordinator.hpp"
#include "store_install_phase_journal.hpp"

#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include <utility>

namespace homebrew_tab {
namespace {

unsigned outcome_code(StoreInstallOutcome value) {
  return static_cast<unsigned>(value);
}

std::string press_sequence_hex(std::uint64_t sequence) {
  static constexpr char digits[] = "0123456789abcdef";
  std::string value(16, '0');
  for (unsigned i = 0; i < 16; ++i)
    value[15 - i] = digits[(sequence >> (i * 4)) & 15];
  return value;
}

bool transient_status_failure(const StoreResidentStatus &status) {
  if (status.result == StoreResidentResult::unavailable ||
      status.result == StoreResidentResult::io_error ||
      status.result == StoreResidentResult::service_error) return true;
  // KFCQS also returns a well-formed, not-ready idle frame when its fresh
  // /api/auth/me check cannot reach the server. That is indistinguishable
  // from revocation here, so permit only bounded read-only retries while
  // keeping Install unavailable. Revocation cannot pass an idle baseline.
  return status.result == StoreResidentResult::ready && !status.ready &&
      !status.install_enabled && status.state == "idle" &&
      !status.downloaded_bytes && !status.total_bytes;
}

bool transient_status_transport(const StoreResidentStatus &status) {
  return status.result == StoreResidentResult::unavailable ||
      status.result == StoreResidentResult::io_error ||
      status.result == StoreResidentResult::service_error;
}

bool idle_install_baseline(const StoreResidentStatus &status) {
  return status.result == StoreResidentResult::ready && status.ready &&
      status.install_enabled && status.state == "idle";
}

bool transient_account_failure(const StoreResidentAccount &account) {
  return account.result == StoreResidentResult::unavailable ||
      account.result == StoreResidentResult::io_error ||
      account.result == StoreResidentResult::service_error ||
      (account.result == StoreResidentResult::ready &&
       account.state == StoreAccountState::error &&
       account.reason == "console_unavailable");
}

} // namespace

StoreInstallHistorySnapshot store_install_history_snapshot(
    const std::vector<std::string> &completed_products,
    const std::vector<std::string> &reinstallable_products,
    std::string_view active_in_flight_product,
    const std::deque<StoreVerifiedInstallIntent> &waiting) {
  StoreInstallHistorySnapshot snapshot;
  // Keep the transport bounded even after a long session. Native admission
  // retains its full history; the display uses the most recent unique 32.
  for (auto it = completed_products.rbegin();
       it != completed_products.rend() &&
       snapshot.completed_product_ids.size() < 32; ++it)
    if (!it->empty() &&
        std::find(snapshot.completed_product_ids.begin(),
                  snapshot.completed_product_ids.end(), *it) ==
            snapshot.completed_product_ids.end())
      snapshot.completed_product_ids.push_back(*it);
  std::reverse(snapshot.completed_product_ids.begin(),
               snapshot.completed_product_ids.end());
  for (const auto &id : reinstallable_products) {
    if (id == active_in_flight_product ||
        std::find(snapshot.completed_product_ids.begin(),
                  snapshot.completed_product_ids.end(), id) ==
            snapshot.completed_product_ids.end() ||
        std::any_of(waiting.begin(), waiting.end(),
            [&id](const StoreVerifiedInstallIntent &item) {
              return item.product_id == id;
            }) ||
        std::find(snapshot.reinstallable_product_ids.begin(),
                  snapshot.reinstallable_product_ids.end(), id) !=
            snapshot.reinstallable_product_ids.end()) continue;
    snapshot.reinstallable_product_ids.push_back(id);
    if (snapshot.reinstallable_product_ids.size() == 32) break;
  }
  return snapshot;
}

StoreInstallRuntimeCoordinator::StoreInstallRuntimeCoordinator(
    StoreResidentIo &io, StoreInstallForeground &foreground,
    StoreInstallConsentDialog &consent, StoreInstallBridge &bridge,
    StorePressMessageChannel &channel,
    StoreInstallForeground *dispatch_foreground)
    : io_(io), foreground_(foreground),
      dispatch_foreground_(dispatch_foreground ? *dispatch_foreground : foreground),
      bridge_(bridge), channel_(channel),
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
      corroborator_(io, dispatch_foreground_, consent, pad_cross_)
#else
      corroborator_(io, dispatch_foreground_, consent)
#endif
      {}

StoreInstallRuntimeCoordinator::~StoreInstallRuntimeCoordinator() {
  before_helper_stop();
}

void StoreInstallRuntimeCoordinator::refresh_report_locked() {
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  refresh_report_unsafe();
}

void StoreInstallRuntimeCoordinator::refresh_report_unsafe() {
  report_base_ = status_.numeric_report(bridge_);
  refresh_status_script_unsafe();
}

void StoreInstallRuntimeCoordinator::refresh_status_script_unsafe() {
  if (dispatch_status_unavailable_) {
    status_script_ = "globalThis.__kfcStoreInstallStateV1="
                     "{state:'unavailable'};";
    status_script_.insert(status_script_.size() - 2,
                          queue_status_fields_unsafe(true, true));
    return;
  }
  const auto state = status_.state();
  const bool terminal_or_pending =
      state == StoreInstallUiState::accepted ||
      state == StoreInstallUiState::uncertain ||
      state == StoreInstallUiState::completed ||
      state == StoreInstallUiState::failed ||
      state == StoreInstallUiState::transferring ||
      state == StoreInstallUiState::finalizing;
  status_script_ = terminal_or_pending ||
      (active_epoch_ && channel_.armed_for_epoch(active_epoch_)) ?
      status_.script(true, true) :
      "globalThis.__kfcStoreInstallStateV1={state:'unavailable'};";
  // The pre-BGS hint and the HTTP status must expose the same queue gate.
  // Otherwise a newly opened Store detail briefly shows the old session
  // limit until the first read-only status fetch repaints it.
  if (status_script_.size() >= 2 &&
      status_script_.compare(status_script_.size() - 2, 2, "};") == 0)
    status_script_.insert(status_script_.size() - 2,
                          queue_status_fields_unsafe(true, true));
}

std::string StoreInstallRuntimeCoordinator::queue_status_fields_unsafe(
    bool signed_in, bool current_store_scene) const {
  const bool open = signed_in && current_store_scene &&
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
      pad_cross_.ready() &&
#endif
      observer_ready_.load(std::memory_order_acquire) &&
      channel_.armed_for_epoch(active_epoch_) &&
      (active_product_id_.empty() ?
          (waiting_.empty() || !waiting_.front().console_id.empty()) :
          !active_console_id_.empty()) &&
      !queue_frozen_ && !dispatch_status_unavailable_ &&
      waiting_.size() < max_waiting_installs_ &&
      (status_.state() == StoreInstallUiState::ready ||
       status_.state() == StoreInstallUiState::accepted ||
       status_.state() == StoreInstallUiState::transferring ||
       status_.state() == StoreInstallUiState::finalizing ||
       status_.state() == StoreInstallUiState::completed ||
       (status_.state() == StoreInstallUiState::failed &&
        (status_.retryable_rejection() ||
         status_.native_terminal_proven())));
  std::string fields = ",\"queueOpen\":";
  fields += open ? "true" : "false";
  fields += ",\"queue\":[";
  if (signed_in && current_store_scene) {
    for (std::size_t i = 0; i < waiting_.size(); ++i) {
      if (i) fields += ',';
      fields += "{\"productId\":\"" + waiting_[i].product_id +
          "\",\"position\":" + std::to_string(i + 1) + "}";
    }
  }
  fields += ']';
  StoreInstallHistorySnapshot history;
  if (signed_in && current_store_scene) {
    const auto state = status_.state();
    const bool active_in_flight =
        state == StoreInstallUiState::dispatching ||
        state == StoreInstallUiState::accepted ||
        state == StoreInstallUiState::transferring ||
        state == StoreInstallUiState::finalizing ||
        state == StoreInstallUiState::uncertain;
    history = store_install_history_snapshot(completed_products_,
        reinstallable_products_,
        active_in_flight ? std::string_view(active_product_id_) :
                           std::string_view{}, waiting_);
  }
  fields += ",\"completedProductIds\":[";
  for (const auto &id : history.completed_product_ids) {
    if (fields.back() != '[') fields += ',';
    fields += '\"' + id + '\"';
  }
  fields += ']';
  fields += ",\"reinstallableProductIds\":[";
  for (const auto &id : history.reinstallable_product_ids) {
    if (fields.back() != '[') fields += ',';
    fields += '\"' + id + '\"';
  }
  fields += ']';
  fields += ",\"pressReceipt\":";
  if (signed_in && current_store_scene && press_receipt_sequence_ &&
      press_receipt_state_ != PressReceiptState::none) {
    fields += "{\"sequence\":\"" +
        press_sequence_hex(press_receipt_sequence_) +
        "\",\"state\":\"" +
        (press_receipt_state_ == PressReceiptState::queued ? "queued" :
                                                       "rejected") + "\"}";
  } else {
    fields += "null";
  }
  return fields;
}

StoreInstallActivationOutcome StoreInstallRuntimeCoordinator::activate(
    const StoreDeviceEnableEvidence &evidence,
    std::string_view executor_name, StoreInstallActivationPolicy policy) {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  if (!policy.enable_live_install) return StoreInstallActivationOutcome::disabled;
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  // Do not spend the helper's one-use key or display Install while physical
  // controller corroboration is unavailable on this boot.
  if (!pad_cross_.ready())
    return StoreInstallActivationOutcome::channel_unavailable;
#endif
  if (manual_reconciliation_required_ || thread_started_ ||
      bridge_.pending_reconciliation())
    return StoreInstallActivationOutcome::reconciliation_required;
  const std::uint64_t key_epoch = private_key_.epoch();
  const auto outcome = activate_store_install_candidate(io_, private_key_,
      key_epoch, foreground_, evidence, executor_name, bridge_, channel_, policy);
  if (outcome != StoreInstallActivationOutcome::ready) return outcome;

  status_.activated(bridge_, foreground_);
  const auto initial_status = fetch_store_resident_status(io_);
  status_.observe_status(initial_status, bridge_);
  reinstallable_products_ = initial_status.result == StoreResidentResult::ready &&
      initial_status.ready && initial_status.install_enabled ?
      initial_status.reinstallable_product_ids : std::vector<std::string>{};
  const bool baseline_pending =
      transient_status_failure(initial_status);
  if (!idle_install_baseline(initial_status) && !baseline_pending) {
    channel_.disarm();
    bridge_.disarm();
    refresh_report_locked();
    return StoreInstallActivationOutcome::helper_error;
  }
  const StoreInstallObserverArmScript arm =
      make_store_install_observer_arm_script(bridge_, channel_, foreground_);
  if (!arm) {
    channel_.disarm();
    bridge_.disarm();
    refresh_report_locked();
    return StoreInstallActivationOutcome::missing_foreground;
  }
  StoreInstallRunScriptSnapshot prepared;
  prepared.bridge_epoch = arm.bridge_epoch;
  active_epoch_ = arm.bridge_epoch;
  prepared.status_js = status_.script(true, true);
  if (prepared.status_js.size() >= 2 &&
      prepared.status_js.compare(prepared.status_js.size() - 2, 2, "};") == 0)
    prepared.status_js.insert(prepared.status_js.size() - 2,
                              queue_status_fields_unsafe(true, true));
  prepared.observer_arm_js = arm.js;
  prepared.observer_arm_json = arm.json;
  if (prepared.status_js.find(baseline_pending ? "state:'unavailable'" :
                                   "state:'armed'") == std::string::npos) {
    channel_.disarm();
    bridge_.disarm();
    refresh_report_locked();
    return StoreInstallActivationOutcome::helper_error;
  }

  stop_.store(false, std::memory_order_release);
  thread_finished_.store(false, std::memory_order_release);
  observer_ready_.store(false, std::memory_order_release);
  refresh_report_locked(); // before the dispatcher can mutate the bridge
  if (pthread_create(&thread_, nullptr, &thread_entry, this) != 0) {
    channel_.disarm();
    bridge_.disarm();
    refresh_report_locked();
    return StoreInstallActivationOutcome::channel_unavailable;
  }
  thread_started_ = true;
  {
    std::lock_guard<std::mutex> report_lock(report_mutex_);
    event_ = {};
    pre_bgs_ = std::move(prepared);
    pre_bgs_at_ = std::chrono::steady_clock::now();
  }
  return StoreInstallActivationOutcome::ready;
}

StoreInstallRunScriptSnapshot
StoreInstallRuntimeCoordinator::pre_bgs_snapshot() const {
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  if (pre_bgs_at_ == std::chrono::steady_clock::time_point{} ||
      std::chrono::steady_clock::now() - pre_bgs_at_ >
          std::chrono::seconds(120)) return {};
  return pre_bgs_;
}

bool StoreInstallRuntimeCoordinator::has_active_install_or_queue() const {
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  const auto state = status_.state();
  return !waiting_.empty() ||
      state == StoreInstallUiState::dispatching ||
      state == StoreInstallUiState::accepted ||
      state == StoreInstallUiState::transferring ||
      state == StoreInstallUiState::finalizing ||
      state == StoreInstallUiState::uncertain;
}

void StoreInstallRuntimeCoordinator::note_observer_ready(bool ready) noexcept {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  const bool channel_armed = active_epoch_ &&
      channel_.armed_for_epoch(active_epoch_);
  const bool verified = ready && channel_armed &&
      foreground_.is_current_store();
  observer_ready_.store(verified, std::memory_order_release);
  if (channel_armed) {
    status_.observer_captured_verified_epoch(active_epoch_, true,
        verified, verified);
    // The dispatcher exclusively owns mutable bridge state after launch.
    // Publish the UI hint here; it refreshes the numeric bridge snapshot on
    // its next tick without racing a KFCQI or projection refresh.
    refresh_status_script_unsafe();
  }
}

bool StoreInstallRuntimeCoordinator::observer_arm_delivery_ready(
    std::uint64_t epoch) const {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  if (!pad_cross_.ready()) return false;
#endif
  if (!epoch || epoch != active_epoch_ ||
      manual_reconciliation_required_.load(std::memory_order_acquire) ||
      !channel_.armed_for_epoch(epoch)) return false;
  // Readiness from a later Store executor does not prove the original BGS
  // owner received its poll. Keep the grant available for the same bounded
  // 120-second activation window; every request still needs the native gates.
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  const auto now = std::chrono::steady_clock::now();
  return pre_bgs_.bridge_epoch == epoch &&
      pre_bgs_at_ != std::chrono::steady_clock::time_point{} &&
      pre_bgs_at_ <= now &&
      now - pre_bgs_at_ <= std::chrono::seconds(120);
}

std::string StoreInstallRuntimeCoordinator::status_only_script(
    bool signed_in, bool current_store_scene) const {
  if (!signed_in || !current_store_scene
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
      || !pad_cross_.ready()
#endif
      )
    return "globalThis.__kfcStoreInstallStateV1="
           "{state:'unavailable',queueOpen:false,queue:[],"
           "completedProductIds:[],reinstallableProductIds:[],"
           "pressReceipt:null};";
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  return status_script_;
}

std::string StoreInstallRuntimeCoordinator::status_only_json(
    bool signed_in, bool current_store_scene) const {
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  // The status poll drives the live detail CTA. Apply the same native pad
  // gate as status_only_script so a lost controller cannot repaint Install
  // or Add to queue while physical-Cross admission is unavailable.
  const bool pad_ready = pad_cross_.ready();
  signed_in = signed_in && pad_ready;
#endif
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  std::string json = dispatch_status_unavailable_ ?
      status_.status_json(false, false) :
      status_.status_json(signed_in, current_store_scene);
  json.pop_back();
  json += queue_status_fields_unsafe(signed_in, current_store_scene);
  json += '}';
  return json;
}

void *StoreInstallRuntimeCoordinator::thread_entry(void *value) noexcept {
  auto *self = static_cast<StoreInstallRuntimeCoordinator *>(value);
  write_store_install_phase(0); // dispatcher started; no action dequeued
  self->run_dispatch();
  self->thread_finished_.store(true, std::memory_order_release);
  return nullptr;
}

void StoreInstallRuntimeCoordinator::run_dispatch() noexcept {
  const auto epoch = bridge_.epoch();
  if (!epoch || !channel_.armed_for_epoch(epoch)) return;
  bool baseline_pending = false;
  {
    std::lock_guard<std::mutex> lock(report_mutex_);
    baseline_pending = !status_.idle_baseline_seen();
  }
  if (baseline_pending) {
    // KFS2 has already consumed this helper's one-use enable key. A single
    // failed KFCQS read must not strand the boot. Retry only the read-only
    // baseline on this dispatcher, keeping the CTA unavailable throughout.
    // No press is dequeued until a fresh enabled/idle reply is validated.
    for (unsigned attempt = 0; attempt < 3 &&
         !stop_.load(std::memory_order_acquire) &&
         channel_.armed_for_epoch(epoch); ++attempt) {
      std::this_thread::sleep_for(std::chrono::milliseconds(250));
      if (stop_.load(std::memory_order_acquire)) break;
      const auto reply = fetch_store_resident_status(io_);
      {
        std::lock_guard<std::mutex> lock(report_mutex_);
        status_.observe_status(reply, bridge_);
        reinstallable_products_ = reply.result == StoreResidentResult::ready &&
            reply.ready && reply.install_enabled ?
            reply.reinstallable_product_ids : std::vector<std::string>{};
        refresh_report_unsafe();
      }
      if (idle_install_baseline(reply)) {
        baseline_pending = false;
        break;
      }
      if (!transient_status_failure(reply)) break;
    }
    if (baseline_pending) {
      channel_.disarm();
      bridge_.disarm();
      std::lock_guard<std::mutex> lock(report_mutex_);
      queue_frozen_ = true;
      refresh_report_unsafe();
      return;
    }
  }
  auto last_status = std::chrono::steady_clock::time_point{};
  auto last_idle_status = std::chrono::steady_clock::now();
  unsigned consecutive_unpropagated_baselines = 0;
  const auto reconcile_status_failure = [&](const StoreResidentStatus &reply) {
    // A KFCQI acknowledgement proves the native request was submitted, but
    // KFCQS may briefly fail while the single-threaded helper is contacting
    // the backend. Preserve the in-flight job and retry read-only status.
    // No queued KFCQI can run while the bridge is pending reconciliation.
    if (status_.state() != StoreInstallUiState::uncertain) {
      consecutive_unpropagated_baselines = 0;
      return;
    }
    if (bridge_.pending_reconciliation() &&
        transient_status_failure(reply)) {
      // A transport outage has no authoritative terminal state. Keep the
      // accepted job pending for as long as necessary; later requests stay
      // gated and a fresh KFCQS may safely recover without another KFCQI.
      consecutive_unpropagated_baselines = 0;
      return;
    }
    if (bridge_.pending_reconciliation() &&
        reply.result == StoreResidentResult::ready && reply.ready &&
        reply.install_enabled && reply.state == "uncertain" &&
        reply.product_id == active_product_id_) {
      // The helper knows which job is uncertain, but has not yet observed
      // fresh native activity. Keep polling without resubmitting KFCQI.
      consecutive_unpropagated_baselines = 0;
      return;
    }
    // A newly accepted KFCQI can precede KFCQS's transition from the last
    // proven baseline (idle or a previous completed/failed job). The old
    // baseline is not proof of this job's outcome, but it is safe to wait
    // briefly for a fresh running transition without sending another action.
    const bool not_yet_propagated =
        reply.result == StoreResidentResult::ready && reply.ready &&
        reply.install_enabled &&
        reply.state == last_proven_terminal_state_;
    if (bridge_.pending_reconciliation() &&
        not_yet_propagated &&
        ++consecutive_unpropagated_baselines < 3) return;
    queue_frozen_ = true;
    manual_reconciliation_required_.store(true,
                                          std::memory_order_release);
  };
  while (!stop_.load(std::memory_order_acquire) &&
         channel_.armed_for_epoch(epoch)) {
    if (channel_.wait_for_pending(std::chrono::milliseconds(250))) {
      StoreVerifiedInstallIntent intent;
      std::uint64_t handled_sequence = 0;
      if (channel_.capture_pending_intent(io_, bridge_, corroborator_, intent,
                                          &handled_sequence)) {
        if (stop_.load(std::memory_order_acquire) ||
            !channel_.armed_for_epoch(epoch)) {
          bridge_.forget_admitted(intent.sequence);
          continue;
        }
        const auto account = fetch_store_account_state(io_);
        bool kept = false;
        const auto intent_sequence = intent.sequence;
        {
          std::lock_guard<std::mutex> dispatch_gate(dispatch_gate_mutex_);
          std::lock_guard<std::mutex> lock(report_mutex_);
          const bool active_failed_terminal =
              status_.state() == StoreInstallUiState::failed &&
              status_.native_terminal_proven();
          const bool active_completed_terminal =
              status_.state() == StoreInstallUiState::completed &&
              status_.native_terminal_proven();
          const bool previously_completed =
              std::find(completed_products_.begin(),
                        completed_products_.end(), intent.product_id) !=
                  completed_products_.end();
          const bool absence_observed = previously_completed &&
              std::find(reinstallable_products_.begin(),
                        reinstallable_products_.end(), intent.product_id) !=
                  reinstallable_products_.end();
          const bool duplicate =
              (intent.product_id == active_product_id_ &&
               !active_failed_terminal &&
               !(active_completed_terminal && absence_observed)) ||
              (previously_completed && !absence_observed) ||
              std::any_of(waiting_.begin(), waiting_.end(),
                  [&intent](const StoreVerifiedInstallIntent &queued) {
                    return queued.product_id == intent.product_id;
                  });
          // Manual pairings lack a stable public account identity. Their
          // first immediate press remains supported, but a deferred press
          // requires a console ID that can be rechecked at dispatch.
          const bool identity_ok = !account.console_id.empty() ||
              (active_product_id_.empty() && waiting_.empty());
          if (!stop_.load(std::memory_order_acquire) &&
              channel_.armed_for_epoch(epoch) &&
              !queue_frozen_ && !duplicate && identity_ok &&
              waiting_.size() < max_waiting_installs_ &&
              account.result == StoreResidentResult::ready &&
              account.state == StoreAccountState::signed_in &&
              bridge_.epoch() == epoch) {
            intent.console_id = account.console_id;
            waiting_.push_back(std::move(intent));
            kept = true;
          }
          press_receipt_sequence_ = intent_sequence;
          press_receipt_state_ = kept ? PressReceiptState::queued :
                                          PressReceiptState::rejected;
          refresh_report_unsafe();
        }
        if (!kept) bridge_.forget_admitted(intent.sequence);
      } else if (handled_sequence) {
        // The marker was well formed, but native corroboration or the fresh
        // authenticated admission check refused it before any KFCQI. This
        // read-only receipt lets the exact Store press release its UI pending
        // state without inferring rejection from a timeout.
        std::lock_guard<std::mutex> lock(report_mutex_);
        press_receipt_sequence_ = handled_sequence;
        press_receipt_state_ = PressReceiptState::rejected;
        refresh_report_unsafe();
      }
    }

    const auto now = std::chrono::steady_clock::now();
    {
      std::lock_guard<std::mutex> lock(report_mutex_);
      refresh_report_unsafe(); // only dispatcher reads mutable bridge state
    }
    const bool pending_reconciliation = bridge_.pending_reconciliation();
    bool idle_session = false;
    bool terminal_session = false;
    if (!pending_reconciliation &&
        observer_ready_.load(std::memory_order_acquire)) {
      std::lock_guard<std::mutex> lock(report_mutex_);
      idle_session = active_product_id_.empty() && !queue_frozen_;
      terminal_session = !active_product_id_.empty() && !queue_frozen_ &&
          status_.native_terminal_proven() &&
          (status_.state() == StoreInstallUiState::completed ||
           status_.state() == StoreInstallUiState::failed);
    }
    // The UI's ready status expires after five seconds. Keep an idle,
    // observer-ready session based on a fresh KFCQS sample even when no
    // install has been submitted yet. A failed read still closes the CTA.
    if ((pending_reconciliation &&
         (last_status == std::chrono::steady_clock::time_point{} ||
          now - last_status >= std::chrono::seconds(1))) ||
        ((idle_session || terminal_session) && now - last_idle_status >=
            std::chrono::seconds(2))) {
      if (pending_reconciliation) last_status = now;
      else last_idle_status = now;
      const auto helper = fetch_store_resident_status(io_);
      std::lock_guard<std::mutex> lock(report_mutex_);
      reinstallable_products_ = helper.result == StoreResidentResult::ready &&
          helper.ready && helper.install_enabled ?
          helper.reinstallable_product_ids : std::vector<std::string>{};
      if (!terminal_session || pending_reconciliation) {
        status_.observe_status(helper, bridge_);
        reconcile_status_failure(helper);
        if (status_.native_terminal_proven() &&
            !bridge_.pending_reconciliation()) {
          terminal_at_ = now;
          last_proven_terminal_state_ = status_.broker_state();
          if (status_.state() == StoreInstallUiState::completed) {
            completed_products_.push_back(active_product_id_);
          } else if (status_.state() != StoreInstallUiState::failed ||
                     (last_proven_terminal_state_ != "failed" &&
                      last_proven_terminal_state_ != "canceled")) {
            queue_frozen_ = true;
          }
        }
      }
      refresh_report_unsafe();
    }

    StoreVerifiedInstallIntent next;
    bool previous_terminal = false;
    bool retry_after_rejection = false;
    bool reinstall_retry = false;
    std::string expected_baseline;
    {
      std::lock_guard<std::mutex> lock(report_mutex_);
      previous_terminal = !active_product_id_.empty() &&
          (status_.state() == StoreInstallUiState::completed ||
           status_.state() == StoreInstallUiState::failed) &&
          status_.native_terminal_proven() &&
          !bridge_.pending_reconciliation() &&
          terminal_at_ != std::chrono::steady_clock::time_point{} &&
          now - terminal_at_ >= std::chrono::seconds(2);
      retry_after_rejection = active_product_id_.empty() &&
          status_.retryable_rejection();
      // A rejected request leaves KFCQS on the previous proven terminal
      // product. This is a valid dispatch baseline, but the next product
      // still needs its own fresh accepted transition before completion.
      expected_baseline = previous_terminal || retry_after_rejection ?
          last_proven_terminal_state_ : "idle";
      if (!queue_frozen_ && !waiting_.empty() &&
          !bridge_.pending_reconciliation() &&
          (active_product_id_.empty() || previous_terminal)) {
        next = waiting_.front();
        reinstall_retry = std::find(completed_products_.begin(),
            completed_products_.end(), next.product_id) !=
            completed_products_.end();
      }
    }
    if (next.product_id.empty() ||
        stop_.load(std::memory_order_acquire) ||
        !dispatch_foreground_.is_current_store()) continue;
    const auto account = fetch_store_account_state(io_);
    if (stop_.load(std::memory_order_acquire) ||
        !channel_.armed_for_epoch(epoch)) continue;
    if (account.result != StoreResidentResult::ready ||
        account.state != StoreAccountState::signed_in ||
        account.console_id != next.console_id) {
      // KFCQA can fail temporarily while the helper retains a valid pairing.
      // Keep the verified intent waiting and retry only the account read; a
      // fresh signed-in identity is still mandatory before KFCQI.
      if (transient_account_failure(account)) continue;
      std::lock_guard<std::mutex> lock(report_mutex_);
      queue_frozen_ = true;
      refresh_report_unsafe();
      continue;
    }
    const auto before = fetch_store_resident_status(io_);
    if (stop_.load(std::memory_order_acquire) ||
        !channel_.armed_for_epoch(epoch)) continue;
    if (transient_status_transport(before)) {
      // This read-only check happens before the next KFCQI. Preserve the
      // previously proven terminal baseline and retry it later. The helper
      // may recover without a new activation or any duplicate install.
      std::lock_guard<std::mutex> lock(report_mutex_);
      dispatch_status_unavailable_ = true;
      refresh_report_unsafe();
      continue;
    }
    if (before.result != StoreResidentResult::ready || !before.ready ||
        !before.install_enabled ||
        before.state != expected_baseline) {
      std::lock_guard<std::mutex> lock(report_mutex_);
      queue_frozen_ = true;
      refresh_report_unsafe();
      continue;
    }
    if (reinstall_retry &&
        std::find(before.reinstallable_product_ids.begin(),
                  before.reinstallable_product_ids.end(), next.product_id) ==
            before.reinstallable_product_ids.end()) {
      // The helper no longer proves this completed title absent. Drop this
      // one stale intent; later queued products keep their terminal baseline.
      std::lock_guard<std::mutex> lock(report_mutex_);
      if (!waiting_.empty() && waiting_.front().sequence == next.sequence) {
        waiting_.pop_front();
        bridge_.forget_admitted(next.sequence);
        if (press_receipt_sequence_ == next.sequence)
          press_receipt_state_ = PressReceiptState::rejected;
        reinstallable_products_ = before.reinstallable_product_ids;
        refresh_report_unsafe();
      }
      continue;
    }
    {
      std::lock_guard<std::mutex> lock(report_mutex_);
      dispatch_status_unavailable_ = false;
      refresh_report_unsafe();
    }
    // The bridge repeats the exact title, user, and Store scene proof after
    // acquiring the dispatch gate, immediately before KFCQI. A separate
    // projection read here only adds backend latency and can race that later
    // proof; its refusal path is handled below before native submission.
    if (stop_.load(std::memory_order_acquire) ||
        !channel_.armed_for_epoch(epoch)) continue;
    std::unique_lock<std::mutex> dispatch_gate(dispatch_gate_mutex_);
    if (stop_.load(std::memory_order_acquire) ||
        !channel_.armed_for_epoch(epoch) ||
        !dispatch_foreground_.is_current_store()) continue;
    if (reinstall_retry) {
      const auto absence = fetch_store_product_absence(io_, next.product_id);
      if (absence.result != StoreResidentResult::ready ||
          !absence.reinstallable) {
        std::lock_guard<std::mutex> lock(report_mutex_);
        if (!waiting_.empty() && waiting_.front().sequence == next.sequence) {
          waiting_.pop_front();
          bridge_.forget_admitted(next.sequence);
          if (press_receipt_sequence_ == next.sequence)
            press_receipt_state_ = PressReceiptState::rejected;
          reinstallable_products_.erase(
              std::remove(reinstallable_products_.begin(),
                          reinstallable_products_.end(), next.product_id),
              reinstallable_products_.end());
          refresh_report_unsafe();
        }
        continue;
      }
    }
    StoreInstallStatusModel status_before_dispatch;
    std::string active_product_before_dispatch;
    std::string active_console_before_dispatch;
    std::vector<std::string> reinstallable_before_dispatch;
    std::chrono::steady_clock::time_point terminal_before_dispatch;
    {
      std::lock_guard<std::mutex> lock(report_mutex_);
      if (waiting_.empty() || waiting_.front().sequence != next.sequence ||
          queue_frozen_) continue;
      status_before_dispatch = status_;
      active_product_before_dispatch = active_product_id_;
      active_console_before_dispatch = active_console_id_;
      reinstallable_before_dispatch = reinstallable_products_;
      terminal_before_dispatch = terminal_at_;
      waiting_.pop_front();
      if (previous_terminal && !status_.begin_next_job(bridge_)) {
        bridge_.forget_admitted(next.sequence);
        if (press_receipt_sequence_ == next.sequence)
          press_receipt_state_ = PressReceiptState::rejected;
        queue_frozen_ = true;
        refresh_report_unsafe();
        continue;
      }
      if (retry_after_rejection && !status_.begin_retry_job(bridge_)) {
        bridge_.forget_admitted(next.sequence);
        if (press_receipt_sequence_ == next.sequence)
          press_receipt_state_ = PressReceiptState::rejected;
        queue_frozen_ = true;
        refresh_report_unsafe();
        continue;
      }
      if (!status_.begin_dispatch(next.product_id, bridge_)) {
        bridge_.forget_admitted(next.sequence);
        if (press_receipt_sequence_ == next.sequence)
          press_receipt_state_ = PressReceiptState::rejected;
        queue_frozen_ = true;
        refresh_report_unsafe();
        continue;
      }
      active_product_id_ = next.product_id;
      active_console_id_ = next.console_id;
      reinstallable_products_.erase(
          std::remove(reinstallable_products_.begin(),
                      reinstallable_products_.end(), next.product_id),
          reinstallable_products_.end());
      terminal_at_ = {};
      refresh_report_unsafe();
    }
    write_store_install_phase(6);
    StoreInstallDiagnostic diagnostic;
    const auto outcome = bridge_.request_admitted_install(io_, next,
                                                           corroborator_,
                                                           &diagnostic);
    write_store_install_phase(7);
    if (!bridge_.epoch()) channel_.disarm();
    dispatch_gate.unlock();
    const auto immediate = outcome == StoreInstallOutcome::accepted ?
        fetch_store_resident_status(io_) : StoreResidentStatus{};
    {
      std::lock_guard<std::mutex> lock(report_mutex_);
      event_ = {};
      event_.valid = true;
      event_.outcome = outcome;
      event_.diagnostic = diagnostic;
      event_.epoch = epoch;
      std::memcpy(event_.product_id.data(), next.product_id.data(), 36);
      // A changed title, lost scene, or vanished product can fail the final
      // authenticated preflight in the bridge before it sends KFCQI. Drop
      // only that stale intent. Restore the prior terminal baseline so later
      // queued presses remain eligible without replaying this one.
      const bool refused_before_submission =
          outcome == StoreInstallOutcome::unauthorized_action &&
          bridge_.epoch() == epoch && !bridge_.pending_reconciliation() &&
          channel_.armed_for_epoch(epoch);
      if (refused_before_submission) {
        bridge_.forget_admitted(next.sequence);
        if (press_receipt_sequence_ == next.sequence)
          press_receipt_state_ = PressReceiptState::rejected;
        status_ = std::move(status_before_dispatch);
        active_product_id_ = std::move(active_product_before_dispatch);
        active_console_id_ = std::move(active_console_before_dispatch);
        reinstallable_products_ = std::move(reinstallable_before_dispatch);
        terminal_at_ = terminal_before_dispatch;
      } else {
        status_.submitted(next.product_id, outcome, bridge_);
      }
      if (outcome == StoreInstallOutcome::accepted) {
        status_.observe_status(immediate, bridge_);
        reconcile_status_failure(immediate);
      } else if (refused_before_submission) {
        // No native submission occurred. Preserve the recovered display
        // state and let the next verified intent proceed.
      } else if (outcome == StoreInstallOutcome::rejected) {
        // The helper explicitly rejected this action before accepting a
        // native install. Its one-use challenge is spent, but the session
        // key and observer remain valid for a fresh user press.
        active_product_id_.clear();
        active_console_id_.clear();
        terminal_at_ = {};
      }
      else if (outcome != StoreInstallOutcome::uncertain) {
        queue_frozen_ = true;
        manual_reconciliation_required_.store(true,
                                              std::memory_order_release);
      }
      if (outcome != StoreInstallOutcome::accepted &&
          outcome != StoreInstallOutcome::uncertain &&
          status_.state() == StoreInstallUiState::uncertain) {
        queue_frozen_ = true;
        manual_reconciliation_required_.store(true,
                                              std::memory_order_release);
      }
      if (status_.native_terminal_proven() &&
          !bridge_.pending_reconciliation()) {
        terminal_at_ = std::chrono::steady_clock::now();
        last_proven_terminal_state_ = status_.broker_state();
        if (status_.state() == StoreInstallUiState::completed)
          completed_products_.push_back(active_product_id_);
        else if (status_.state() != StoreInstallUiState::failed ||
                 (last_proven_terminal_state_ != "failed" &&
                  last_proven_terminal_state_ != "canceled"))
          queue_frozen_ = true;
      }
      refresh_report_unsafe();
    }
    last_status = now;
  }
}

bool StoreInstallRuntimeCoordinator::reconcile_once() {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  if (thread_started_) {
    if (!thread_finished_.load(std::memory_order_acquire)) return true;
    (void)pthread_join(thread_, nullptr);
    thread_started_ = false;
    manual_reconciliation_required_.store(true,
                                          std::memory_order_release);
  }
  refresh_report_locked();
  return true;
}

std::string StoreInstallRuntimeCoordinator::numeric_report() const {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  std::lock_guard<std::mutex> report_lock(report_mutex_);
  const bool channel_armed = channel_.armed_for_epoch(active_epoch_);
  const bool active_console_id_present = !active_console_id_.empty();
  // The report has no caller sign-in or current-scene inputs. Name the
  // remaining gate explicitly so it cannot be mistaken for the HTTP result.
  const auto state = status_.state();
  const bool queue_open_if_signed_in_store =
      observer_ready_.load(std::memory_order_acquire) && channel_armed &&
      (active_product_id_.empty() ?
          (waiting_.empty() || !waiting_.front().console_id.empty()) :
          active_console_id_present) &&
      !queue_frozen_ && !dispatch_status_unavailable_ &&
      waiting_.size() < max_waiting_installs_ &&
      (state == StoreInstallUiState::ready ||
       state == StoreInstallUiState::accepted ||
       state == StoreInstallUiState::transferring ||
       state == StoreInstallUiState::finalizing ||
       state == StoreInstallUiState::completed ||
       (state == StoreInstallUiState::failed &&
        (status_.retryable_rejection() ||
         status_.native_terminal_proven())));
  return report_base_ +
      pad_cross_.numeric_report() +
      "corroborator_last_result=" +
          std::to_string(corroborator_.last_result_code()) + "\n" +
      "coordinator_private_key_pending=" +
          std::to_string(private_key_.pending()) +
      "\ncoordinator_private_key_epoch=" +
          std::to_string(private_key_.epoch()) +
      "\n" +
      "coordinator_dispatcher_active=" +
          std::to_string(thread_started_ &&
              !thread_finished_.load(std::memory_order_acquire)) +
      "\ncoordinator_observer_ready=" +
          std::to_string(observer_ready_.load(std::memory_order_acquire)) +
      "\ncoordinator_channel_armed=" +
          std::to_string(channel_armed) +
      "\ncoordinator_active_console_id_present=" +
          std::to_string(active_console_id_present) +
      "\ncoordinator_queue_open_if_signed_in_store=" +
          std::to_string(queue_open_if_signed_in_store) +
      "\ncoordinator_manual_reconciliation=" +
          std::to_string(manual_reconciliation_required_) +
      "\ncoordinator_dispatch_outcome=" +
          std::to_string(event_.valid ? outcome_code(event_.outcome) : 0) +
      "\ncoordinator_rejection_reason=" +
          std::to_string(event_.valid ? static_cast<unsigned>(
              event_.diagnostic.rejection_reason) : 0) +
      "\ncoordinator_native_result_present=" +
          std::to_string(event_.valid &&
              event_.diagnostic.native_result_present) +
      "\ncoordinator_native_result=" +
          std::to_string(event_.valid ?
              event_.diagnostic.native_result : 0) +
      "\ncoordinator_dispatch_epoch=" +
          std::to_string(event_.valid ? event_.epoch : 0) +
      "\ncoordinator_waiting_count=" +
          std::to_string(waiting_.size()) +
      "\ncoordinator_completed_count=" +
          std::to_string(completed_products_.size()) +
      "\ncoordinator_reinstallable_count=" +
          std::to_string(reinstallable_products_.size()) +
      "\ncoordinator_queue_frozen=" +
          std::to_string(queue_frozen_) +
      "\ncoordinator_dispatch_status_unavailable=" +
          std::to_string(dispatch_status_unavailable_) +
      "\ncoordinator_press_receipt_sequence=" +
          std::to_string(press_receipt_sequence_) +
      "\ncoordinator_press_receipt_state=" +
          std::to_string(static_cast<unsigned>(press_receipt_state_)) + "\n";
}

bool StoreInstallRuntimeCoordinator::private_key_pending() const {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  return private_key_.pending();
}

void StoreInstallRuntimeCoordinator::shutdown_locked() noexcept {
  {
    std::lock_guard<std::mutex> dispatch_gate(dispatch_gate_mutex_);
    stop_.store(true, std::memory_order_release);
    channel_.disarm();
  }
  if (thread_started_) {
    (void)pthread_join(thread_, nullptr);
    thread_started_ = false;
  }
  if (bridge_.pending_reconciliation() && !status_.native_terminal_proven())
    manual_reconciliation_required_ = true;
  bridge_.disarm();
  private_key_.invalidate();
  observer_ready_.store(false, std::memory_order_release);
  {
    std::lock_guard<std::mutex> report_lock(report_mutex_);
    active_epoch_ = 0;
    status_ = StoreInstallStatusModel{};
    waiting_.clear();
    completed_products_.clear();
    reinstallable_products_.clear();
    active_product_id_.clear();
    active_console_id_.clear();
    last_proven_terminal_state_ = "idle";
    terminal_at_ = {};
    queue_frozen_ = false;
    dispatch_status_unavailable_ = false;
    press_receipt_sequence_ = 0;
    press_receipt_state_ = PressReceiptState::none;
    event_ = {};
    pre_bgs_ = {};
    pre_bgs_at_ = {};
    status_script_ =
        "globalThis.__kfcStoreInstallStateV1={state:'unavailable'};";
    report_base_ = "bridge_epoch=0\nui_state=0\n";
  }
}

void StoreInstallRuntimeCoordinator::before_helper_stop() noexcept {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  shutdown_locked();
}

void StoreInstallRuntimeCoordinator::after_helper_launch(
    StoreResidentLaunchKeyResult result,
    std::array<std::uint8_t, 32> &candidate) noexcept {
  std::lock_guard<std::mutex> owner_lock(owner_mutex_);
  shutdown_locked();
  (void)private_key_.replace(result, candidate);
}

} // namespace homebrew_tab
