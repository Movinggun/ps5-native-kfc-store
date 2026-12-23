#pragma once

#include "store_install_activation.hpp"
#include "store_install_observer_arm.hpp"
#include "store_install_status_model.hpp"
#include "store_native_login_helper.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <mutex>
#include <pthread.h>
#include <string>
#include <string_view>
#include <vector>

namespace homebrew_tab {

struct StoreInstallRunScriptSnapshot {
  std::uint64_t bridge_epoch = 0;
  std::string status_js;
  std::string observer_arm_js;
  std::string observer_arm_json;
  explicit operator bool() const {
    return bridge_epoch && !status_js.empty() && !observer_arm_js.empty() &&
        !observer_arm_json.empty();
  }
};

// One bounded, internally consistent view of completed titles. A private
// absence hint for an older title must not appear without its matching
// completed ID in the same public status snapshot.
struct StoreInstallHistorySnapshot {
  std::vector<std::string> completed_product_ids;
  std::vector<std::string> reinstallable_product_ids;
};
StoreInstallHistorySnapshot store_install_history_snapshot(
    const std::vector<std::string> &completed_products,
    const std::vector<std::string> &reinstallable_products,
    std::string_view active_in_flight_product,
    const std::deque<StoreVerifiedInstallIntent> &waiting);

// One native owner for the helper key, bridge, press dispatch, and KFCQS
// reconciliation. The Store UI receives only immutable display/observer JS.
// No main/account worker may directly touch bridge or resident I/O while the
// dedicated dispatcher is running. ConsoleLog may enqueue via `channel`.
class StoreInstallRuntimeCoordinator final : public StoreLoginHelperLifecycle {
public:
  StoreInstallRuntimeCoordinator(StoreResidentIo &io,
      StoreInstallForeground &foreground, StoreInstallConsentDialog &consent,
      StoreInstallBridge &bridge, StorePressMessageChannel &channel,
      StoreInstallForeground *dispatch_foreground = nullptr);
  ~StoreInstallRuntimeCoordinator() override;
  StoreInstallRuntimeCoordinator(const StoreInstallRuntimeCoordinator &) = delete;
  StoreInstallRuntimeCoordinator &operator=(
      const StoreInstallRuntimeCoordinator &) = delete;

  // The default policy is OFF. A fresh private key is consumed at most once.
  StoreInstallActivationOutcome activate(const StoreDeviceEnableEvidence &evidence,
      std::string_view executor_name, StoreInstallActivationPolicy policy = {});
  StoreInstallRunScriptSnapshot pre_bgs_snapshot() const;
  void note_observer_ready(bool ready) noexcept;
  // Safe late delivery to the Store's existing nonce-bound status poll.
  // The caller also verifies signed-in account and current Store scene.
  bool observer_arm_delivery_ready(std::uint64_t epoch) const;
  // Display only. Caller supplies a fresh native account/scene decision and
  // evaluates this on the Store's own RunScript thread, never from worker.
  std::string status_only_script(bool signed_in,
                                 bool current_store_scene) const;
  // Read-only, bounded UI snapshot for the local status listener.
  std::string status_only_json(bool signed_in,
                               bool current_store_scene) const;

  // Returns false while the dispatch thread still owns bridge/IO. Once it
  // exits, joins it, records the full native outcome, and polls KFCQS once.
  // Call again later to reconcile an accepted in-progress submission.
  bool reconcile_once();
  std::string numeric_report() const;
  bool private_key_pending() const;
  // True while a Store install is in flight or a verified queue has entries.
  bool has_active_install_or_queue() const;

  void before_helper_stop() noexcept override;
  void after_helper_launch(StoreResidentLaunchKeyResult result,
      std::array<std::uint8_t, 32> &candidate) noexcept override;

private:
  struct DispatchEvent {
    bool valid = false;
    StoreInstallOutcome outcome = StoreInstallOutcome::unauthorized_action;
    StoreInstallDiagnostic diagnostic{};
    std::array<char, 37> product_id{};
    std::uint64_t epoch = 0;
  };

  static void *thread_entry(void *self) noexcept;
  void run_dispatch() noexcept;
  void shutdown_locked() noexcept;
  void refresh_report_locked();
  void refresh_report_unsafe(); // report_mutex_ held
  void refresh_status_script_unsafe(); // report_mutex_ held
  std::string queue_status_fields_unsafe(bool signed_in,
      bool current_store_scene) const; // report_mutex_ held

  StoreResidentIo &io_;
  StoreInstallForeground &foreground_;
  StoreInstallForeground &dispatch_foreground_;
  StoreInstallBridge &bridge_;
  StorePressMessageChannel &channel_;
  StoreResidentPrivateKey private_key_;
  StoreNativePadCrossEvidence pad_cross_;
  StoreNativeInstallCorroborator corroborator_;
  StoreInstallStatusModel status_;

  mutable std::mutex owner_mutex_;
  // Serializes final KFCQI dispatch with helper teardown.
  mutable std::mutex dispatch_gate_mutex_;
  mutable std::mutex report_mutex_;
  std::atomic<bool> stop_{false};
  std::atomic<bool> thread_finished_{false};
  std::atomic<bool> observer_ready_{false};
  pthread_t thread_{};
  std::atomic<bool> thread_started_{false};
  std::atomic<bool> manual_reconciliation_required_{false};
  std::uint64_t active_epoch_ = 0;
  DispatchEvent event_{};
  static constexpr std::size_t max_waiting_installs_ = 64;
  std::deque<StoreVerifiedInstallIntent> waiting_;
  std::vector<std::string> completed_products_;
  // Read-only, helper-proven absence hints for completed base packages.
  // These never authorize dispatch without a fresh targeted re-probe.
  std::vector<std::string> reinstallable_products_;
  std::string active_product_id_;
  std::string active_console_id_;
  std::string last_proven_terminal_state_ = "idle";
  std::chrono::steady_clock::time_point terminal_at_{};
  bool queue_frozen_ = false;
  // A read-only KFCQS preflight failed before the next queued KFCQI. Keep
  // the terminal baseline for retry, but do not advertise another action.
  bool dispatch_status_unavailable_ = false;
  enum class PressReceiptState : unsigned { none, queued, rejected };
  std::uint64_t press_receipt_sequence_ = 0;
  PressReceiptState press_receipt_state_ = PressReceiptState::none;
  StoreInstallRunScriptSnapshot pre_bgs_{};
  std::chrono::steady_clock::time_point pre_bgs_at_{};
  std::string status_script_ =
      "globalThis.__kfcStoreInstallStateV1={state:'unavailable'};";
  std::string report_base_;
};

} // namespace homebrew_tab
