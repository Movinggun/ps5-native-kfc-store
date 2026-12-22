#pragma once

#include "store_install_client.hpp"
#include "store_device_install_enable.hpp"

#include "../../../kfc-store-broker/include/session_handoff_protocol.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace homebrew_tab {

// The pinned #1457 content renderer callback is accepted only through the
// private capability-bound native channel. Its current view must contain a
// unique exact KFC install button. A URL or #524 action array alone is not
// sufficient evidence.
enum class StorePressSource { unknown, pinned_store_content_on_action };

struct StoreInstallPress {
  StorePressSource source = StorePressSource::unknown;
  std::string_view executor_name;
  std::string_view active_view_id;
  std::string_view component_id;
  std::string_view model_type;
  std::string_view layout_type;
  std::string_view action_type;
  std::string_view action_target_type;
  std::string_view action_target;
  std::string_view synthetic_product_id;
  std::size_t action_count = 0;
  std::uint64_t bridge_epoch = 0;
  std::uint64_t native_press_sequence = 0;
  std::chrono::steady_clock::time_point observed_at{};
};

struct StoreVerifiedInstallIntent {
  std::string product_id;
  std::string title;
  std::string console_id;
  int user_id = -1;
  std::uint64_t bridge_epoch = 0;
  std::uint64_t sequence = 0;
};

class StorePressNativeCorroborator;

enum class StoreBridgeArmResult {
  ready,
  invalid_slot,
  invalid_executor,
  unverified_bundle,
  unverified_native_context,
  helper_unavailable,
  helper_disabled,
  unsafe_projection,
};

// Host-only candidate: intentionally absent from the current ShellUI build.
// It consumes an ELF-patched key from a writable native slot, verifies the
// *active* Store HBC bytes, obtains a fresh native helper projection, and
// authorizes one precise KFC detail button model. It never exposes the key,
// bearer, package ID, or ticket URL to Store JavaScript.
class StoreInstallBridge {
public:
  static constexpr std::size_t action_slot_bytes =
      sizeof(KFC_HANDOFF_SHELL_ACTION_SLOT);
  StoreInstallBridge() = default;
  ~StoreInstallBridge();
  StoreInstallBridge(const StoreInstallBridge &) = delete;
  StoreInstallBridge &operator=(const StoreInstallBridge &) = delete;

  StoreBridgeArmResult arm(StoreResidentIo &io,
      std::span<char, action_slot_bytes> writable_action_slot,
      std::string_view executor_name,
      std::span<const std::uint8_t> active_run_script_bytes);
  // App-free candidate: only a native caller holding the fresh helper launch
  // key and a previously corroborated Store context may use this. The helper
  // must already have accepted KFS2. It is absent from the current ELF.
  StoreBridgeArmResult arm_from_native_device_key(StoreResidentIo &io,
      std::span<const std::uint8_t, 32> action_key,
      std::string_view executor_name,
      const StoreDeviceEnableEvidence &evidence);
  StoreInstallOutcome request_from_native_press(StoreResidentIo &io,
                                                const StoreInstallPress &press);
  bool admit_verified_press(const StoreInstallPress &press);
  bool refresh_authenticated_projection(StoreResidentIo &io);
  StoreInstallOutcome request_admitted_install(StoreResidentIo &io,
      const StoreVerifiedInstallIntent &intent,
      StorePressNativeCorroborator &native,
      StoreInstallDiagnostic *diagnostic = nullptr);
  void forget_admitted(std::uint64_t sequence);
  void disarm();
  std::uint64_t epoch() const { return armed_ ? epoch_ : 0; }
  bool pending_reconciliation() const { return pending_; }
  // A short-lived message capability for the pinned Store renderer observer.
  // This is deliberately distinct from the helper's 32-byte action key.
  bool press_message_capability(std::array<char, 33> &out) const;
  // Copies only synthetic product IDs and the derived 128-bit renderer
  // capability for a precomputed next-Store-open observer arm script.
  bool observer_arm_material(std::array<char, 33> &capability,
                             std::vector<std::string> &product_ids) const;
  // Only a native PS5 Downloads/status reconciliation path may call this.
  // An uncertain action must never be retried automatically.
  void release_after_native_reconciliation();

  static std::string detail_view_id(std::string_view synthetic_id);
  static std::string confirmation_view_id(std::string_view synthetic_id);
  static std::string install_component_id(std::string_view synthetic_id);
  static bool parse_native_projection(const StoreResidentReply &reply,
                                      std::vector<std::string> &ids);

private:
  std::array<std::uint8_t, 32> action_key_{};
  std::string executor_name_;
  std::vector<std::string> product_ids_;
  std::chrono::steady_clock::time_point projection_at_{};
  std::uint64_t epoch_ = 0;
  std::uint64_t last_press_sequence_ = 0;
  bool armed_ = false;
  bool pending_ = false;

  struct AdmittedPress {
    std::string product_id;
    std::uint64_t sequence = 0;
  };
  std::vector<AdmittedPress> admitted_;

  bool matches_press(const StoreInstallPress &press,
                     bool allow_pending = false) const;
};

} // namespace homebrew_tab
