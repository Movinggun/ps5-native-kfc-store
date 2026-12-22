#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

// Credentials and broad login sessions stay on the native worker. Store JS
// receives only this display state; it never receives either text field.
enum class StoreLoginState {
  idle, username, password, confirm_password, exchanging, signed_in,
  signed_out, cancelled,
  unavailable, failed, form_ready
};

enum class StoreLoginFormPhase { idle, editing, submitting, error, complete };
enum class StoreLoginFormMessage {
  none, username_ready, password_ready, confirm_ready, entry_cancelled,
  username_required, username_invalid, password_required, password_too_short,
  passwords_mismatch, keyboard_unavailable, server_unavailable,
  invalid_credentials, username_taken, server_error, pairing_failed,
  signed_in, account_created
};

struct StoreLoginFormStatus {
  bool registering = false;
  bool username_entered = false;
  bool password_entered = false;
  bool confirm_entered = false;
  bool signed_out = false;
  StoreLoginFormPhase phase = StoreLoginFormPhase::idle;
  StoreLoginFormMessage message = StoreLoginFormMessage::none;
  unsigned revision = 0;
};

enum class StorePromptResult { open, accepted, cancelled, failed };

// Numeric-only diagnostics. No credential or bearer material is retained.
struct StoreLoginTelemetry {
  unsigned username_ime_open = 0;
  unsigned password_ime_open = 0;
  bool login_reached = false;
  int login_status = 0;
  bool registration_reached = false;
  int registration_status = 0;
  bool pairing_reached = false;
  int pairing_status = 0;
  bool logout_reached = false;
  int logout_status = 0;
  bool scoped_adopted = false;
};

class StoreLoginPrompt {
public:
  virtual ~StoreLoginPrompt() = default;
  virtual bool open(std::string_view title, bool password,
                    std::uint32_t maximum) = 0;
  virtual StorePromptResult poll() = 0;
  // Transfers accepted text to the caller and scrubs the prompt's own buffer.
  virtual std::string take_text_and_clear() = 0;
  virtual void close_and_clear() = 0;
};

struct StoreLoginHttpReply {
  bool reached = false;
  int status = 0;
  std::string body;
};

class StoreLoginTransport {
public:
  virtual ~StoreLoginTransport() = default;
  // A production adapter must verify TLS against a pinned identity, or be
  // explicitly configured for this user's exact LAN-only NAS origin. It must
  // disable redirects and bound request/response bodies. Never accept a
  // different cleartext host or an origin provided by Store JavaScript.
  virtual bool approved_credential_origin(std::string_view origin) const = 0;
  virtual StoreLoginHttpReply post(std::string_view url,
                                   std::string_view bearer,
                                   std::string_view json,
                                   std::size_t max_reply) = 0;
};

class StoreLoginVault {
public:
  virtual ~StoreLoginVault() = default;
  // Persists only the scoped kfcs_ token in a private mode-0600 file or
  // delivers it through a verified native helper channel.
  virtual bool store_scoped_pairing(std::string_view origin,
                                    std::string_view token) = 0;
  // Revoke the currently saved scoped pairing and clear it from private
  // storage. Only a verified native Store sign-out action may call this.
  virtual bool sign_out_scoped_pairing(std::string_view,
                                       StoreLoginTransport &) { return false; }
};

bool valid_native_login_origin(std::string_view origin);

// This class has no public JS or network entry point and never starts by
// itself. The caller must verify the distinct Store login action from its
// pinned executor and fresh nonce marker before calling this entry point.
// This is not an installer authorization or a physical-input attestation.
// tick() must run on a native worker, never the ConsoleLog or JS thread.
class StoreNativeLogin final {
public:
  using Clock = std::chrono::steady_clock::time_point (*)();
  StoreNativeLogin(StoreLoginPrompt &prompt, StoreLoginTransport &transport,
                   StoreLoginVault &vault,
                   std::chrono::milliseconds post_ime_guard =
                       std::chrono::milliseconds(1000),
                   Clock clock = &std::chrono::steady_clock::now);
  ~StoreNativeLogin();
  StoreNativeLogin(const StoreNativeLogin &) = delete;
  StoreNativeLogin &operator=(const StoreNativeLogin &) = delete;

  bool begin_after_verified_store_action(std::string_view origin,
                                          bool store_action_verified);
  bool begin_registration_after_verified_store_action(
      std::string_view origin, bool store_action_verified);
  bool edit_password_after_verified_store_action(std::string_view origin,
                                                  bool store_action_verified,
                                                  bool registering);
  bool edit_confirmation_after_verified_store_action(
      std::string_view origin, bool store_action_verified);
  bool submit_after_verified_store_action(std::string_view origin,
                                          bool store_action_verified,
                                          bool registering);
  bool sign_out_after_verified_store_action(std::string_view origin,
                                             bool store_action_verified);
  void tick();
  void cancel();
  // A verified Back from the account form closes the IME and discards any
  // partial credentials, unlike cancelling an individual field edit.
  bool abandon_form();
  StoreLoginState state() const { return state_; }
  bool busy() const;
  bool can_continue_form(std::string_view origin, bool registering) const;
  StoreLoginTelemetry telemetry() const { return telemetry_; }
  StoreLoginFormStatus form_status() const;

private:
  StoreLoginPrompt &prompt_;
  StoreLoginTransport &transport_;
  StoreLoginVault &vault_;
  std::chrono::milliseconds post_ime_guard_;
  Clock clock_;
  std::chrono::steady_clock::time_point ime_opened_at_{};
  std::chrono::steady_clock::time_point last_ime_accepted_at_{};
  StoreLoginState state_ = StoreLoginState::idle;
  std::string origin_;
  std::string username_;
  std::string password_;
  std::string confirmation_;
  bool registering_ = false;
  bool form_open_ = false;
  StoreLoginFormMessage form_message_ = StoreLoginFormMessage::none;
  unsigned form_revision_ = 0;
  StoreLoginTelemetry telemetry_{};

  void exchange();
  bool begin(std::string_view origin, bool store_action_verified,
             bool registering);
  void clear_credentials();
  void stop(StoreLoginState state);
  void set_form_message(StoreLoginFormMessage message);
  bool prepare_form(std::string_view origin, bool store_action_verified,
                    bool registering);
  bool in_post_ime_guard() const;
};

} // namespace homebrew_tab
