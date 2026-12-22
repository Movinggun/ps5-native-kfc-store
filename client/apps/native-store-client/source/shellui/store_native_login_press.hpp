#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string_view>

namespace homebrew_tab {

enum class StoreLoginPressResult { unrelated, rejected, queued };
enum class StoreAccountAction {
  sign_in, sign_in_password, sign_in_submit,
  register_account, register_password, register_confirm, register_submit,
  sign_out, cancel_form
};
enum class StoreLoginCategoryDiagnosticResult { unrelated, rejected, accepted };
enum class StoreLoginStatusDiagnosticResult { unrelated, rejected, accepted };
enum class StoreLoginRouteDiagnosticResult { unrelated, rejected, accepted };
enum class StoreLoginNavigationDiagnosticResult { unrelated, rejected, accepted };
enum class StoreLoginOpenUrlDiagnosticResult { unrelated, rejected, accepted };

struct StoreLoginCategoryDiagnosticSnapshot {
  std::uint32_t sequence = 0;
  std::uint16_t requests = 0;
  std::uint16_t emitted = 0;
  std::uint16_t rejected = 0;
};

struct StoreLoginStatusDiagnosticSnapshot {
  std::uint32_t sequence = 0;
  std::uint16_t polls = 0;
  std::uint16_t responses = 0;
  std::uint16_t status_failures = 0;
  std::uint16_t route_attempts = 0;
  std::uint16_t route_successes = 0;
  std::uint16_t route_missing_require = 0;
  std::uint16_t route_stack_misses = 0;
};

struct StoreLoginRouteDiagnosticSnapshot {
  std::uint32_t sequence = 0;
  std::uint16_t reason = 0;
  std::uint16_t depth = 0;
  std::uint16_t active = 0;
  std::uint16_t top_role = 0;
};

struct StoreLoginNavigationDiagnosticSnapshot {
  std::uint32_t sequence = 0;
  std::uint16_t stage = 0;
  std::uint16_t depth = 0;
  std::uint16_t active = 0;
  std::uint16_t role = 0;
};

struct StoreLoginOpenUrlDiagnosticSnapshot {
  std::uint32_t sequence = 0;
  std::uint16_t event = 0;
  std::uint16_t shape = 0;
  std::uint16_t handled = 0;
  std::uint16_t delegated = 0;
};

// Bounded account-action marker from the pinned Store observer. The exact
// trailing |1 form means a verified mounted account form handled the press
// in place, without navigating to another Store page. Only that form skips
// the legacy navigation-settle delay. Neither form authorizes installation;
// the caller still checks the Store executor and helper account state.
class StoreNativeLoginPressChannel {
public:
  bool arm(std::string_view nonce);
  StoreLoginPressResult push_message_utf16(const std::uint16_t *message,
                                           int length);
  StoreLoginCategoryDiagnosticResult push_category_diagnostic_utf16(
      const std::uint16_t *message, int length);
  StoreLoginCategoryDiagnosticSnapshot category_diagnostic_snapshot();
  StoreLoginStatusDiagnosticResult push_status_diagnostic_utf16(
      const std::uint16_t *message, int length);
  StoreLoginStatusDiagnosticSnapshot status_diagnostic_snapshot();
  StoreLoginRouteDiagnosticResult push_route_diagnostic_utf16(
      const std::uint16_t *message, int length);
  StoreLoginRouteDiagnosticSnapshot route_diagnostic_snapshot();
  StoreLoginNavigationDiagnosticResult push_navigation_diagnostic_utf16(
      const std::uint16_t *message, int length);
  StoreLoginNavigationDiagnosticSnapshot navigation_diagnostic_snapshot();
  StoreLoginOpenUrlDiagnosticResult push_openurl_diagnostic_utf16(
      const std::uint16_t *message, int length);
  StoreLoginOpenUrlDiagnosticSnapshot openurl_diagnostic_snapshot();
  bool take_recent(std::array<char, 37> &detail_id);
  bool take_recent(std::array<char, 37> &detail_id,
                   StoreAccountAction &action);
  void disarm();

private:
  std::mutex mutex_;
  std::array<char, 33> nonce_{};
  std::array<char, 37> pending_detail_{};
  StoreAccountAction pending_action_ = StoreAccountAction::sign_in;
  bool pending_in_place_ = false;
  std::chrono::steady_clock::time_point observed_at_{};
  std::uint32_t last_sequence_ = 0;
  StoreLoginCategoryDiagnosticSnapshot category_diagnostic_{};
  StoreLoginStatusDiagnosticSnapshot status_diagnostic_{};
  StoreLoginRouteDiagnosticSnapshot route_diagnostic_{};
  StoreLoginNavigationDiagnosticSnapshot navigation_diagnostic_{};
  StoreLoginOpenUrlDiagnosticSnapshot openurl_diagnostic_{};
  bool armed_ = false;
  bool pending_ = false;
};

} // namespace homebrew_tab
