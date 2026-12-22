#include "store_native_login.hpp"

#include "cJSON.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <utility>

namespace homebrew_tab {
namespace {

void scrub(std::string &value) noexcept {
  volatile char *bytes = value.empty() ? nullptr : value.data();
  for (std::size_t i = 0; i < value.size(); ++i) bytes[i] = 0;
  value.clear();
}

struct ScrubOnExit {
  std::string &value;
  ~ScrubOnExit() { scrub(value); }
};

bool printable(std::string_view value, std::size_t maximum) {
  if (value.empty() || value.size() > maximum) return false;
  for (unsigned char ch : value)
    if (ch < 0x20 || ch == 0x7f) return false;
  return true;
}

bool token_char(unsigned char ch) {
  return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
         (ch >= '0' && ch <= '9') || ch == '_' || ch == '-';
}

bool extract_token(std::string_view body, std::string_view prefix,
                   std::string &out) {
  if (body.empty() || body.size() > 8192 ||
      body.find('\0') != std::string_view::npos) return false;
  const char *end = nullptr;
  cJSON *root = cJSON_ParseWithLengthOpts(body.data(), body.size(), &end, 0);
  if (!root) return false;
  bool valid = cJSON_IsObject(root) && end;
  if (valid) {
    while (end < body.data() + body.size() &&
           std::isspace(static_cast<unsigned char>(*end))) ++end;
    valid = end == body.data() + body.size();
  }
  cJSON *item = nullptr;
  unsigned found = 0;
  if (valid) {
    for (cJSON *child = root->child; child; child = child->next) {
      if (child->string && std::strcmp(child->string, "token") == 0) {
        item = child;
        ++found;
      }
    }
  }
  valid = valid && found == 1 && cJSON_IsString(item) && item->valuestring;
  if (valid) {
    const std::size_t length = std::strlen(item->valuestring);
    valid = length == prefix.size() + 43 &&
            std::string_view(item->valuestring, prefix.size()) == prefix &&
            std::all_of(item->valuestring + prefix.size(),
                        item->valuestring + length, [](unsigned char ch) {
                          return token_char(ch);
                        });
    if (valid) out.assign(item->valuestring, length);
  }
  // Clear every parsed token copy, including duplicate-key error responses.
  if (cJSON_IsObject(root)) {
    for (cJSON *child = root->child; child; child = child->next) {
      if (!child->string || std::strcmp(child->string, "token") != 0 ||
          !cJSON_IsString(child) || !child->valuestring) continue;
      volatile char *secret = child->valuestring;
      const std::size_t length = std::strlen(child->valuestring);
      for (std::size_t i = 0; i < length; ++i) secret[i] = 0;
    }
  }
  cJSON_Delete(root);
  return valid;
}

void append_json_string(std::string &out, std::string_view value) {
  out.push_back('"');
  for (char ch : value) {
    if (ch == '"' || ch == '\\') out.push_back('\\');
    out.push_back(ch);
  }
  out.push_back('"');
}

} // namespace

bool valid_native_login_origin(std::string_view origin) {
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
  if (origin == "http://127.0.0.1:4178") return true;
#endif
  constexpr std::string_view scheme = "https://";
  if (!origin.starts_with(scheme) || origin.size() > 255) return false;
  std::string_view authority = origin.substr(scheme.size());
  if (authority.empty() || authority.find_first_of("/@?#\\% ") !=
                               std::string_view::npos) return false;
  for (unsigned char ch : authority)
    if (ch < 0x21 || ch >= 0x7f) return false;
  const std::size_t colon = authority.find(':');
  std::string_view host = authority.substr(0, colon);
  if (host.empty() || host.front() == '.' || host.back() == '.' ||
      host.front() == '-' || host.back() == '-' ||
      host.find("..") != std::string_view::npos) return false;
  for (unsigned char ch : host)
    if (!std::isalnum(ch) && ch != '.' && ch != '-') return false;
  if (colon == std::string_view::npos) return true;
  const std::string_view port = authority.substr(colon + 1);
  if (port.empty() || port.size() > 5) return false;
  unsigned number = 0;
  for (unsigned char ch : port) {
    if (!std::isdigit(ch)) return false;
    number = number * 10 + (ch - '0');
    if (number > 65535) return false;
  }
  return number != 0;
}

StoreNativeLogin::StoreNativeLogin(StoreLoginPrompt &prompt,
                                   StoreLoginTransport &transport,
                                   StoreLoginVault &vault,
                                   std::chrono::milliseconds post_ime_guard,
                                   Clock clock)
    : prompt_(prompt), transport_(transport), vault_(vault),
      post_ime_guard_(post_ime_guard),
      clock_(clock ? clock : &std::chrono::steady_clock::now) {}

StoreNativeLogin::~StoreNativeLogin() {
  prompt_.close_and_clear();
  clear_credentials();
}

StoreLoginFormStatus StoreNativeLogin::form_status() const {
  StoreLoginFormStatus result{};
  result.registering = registering_;
  result.username_entered = !username_.empty();
  result.password_entered = !password_.empty();
  result.confirm_entered = !confirmation_.empty();
  result.signed_out = state_ == StoreLoginState::signed_out;
  result.phase = state_ == StoreLoginState::username ||
                 state_ == StoreLoginState::password ||
                 state_ == StoreLoginState::confirm_password ?
      StoreLoginFormPhase::editing : state_ == StoreLoginState::exchanging ?
      StoreLoginFormPhase::submitting : state_ == StoreLoginState::failed ||
      state_ == StoreLoginState::unavailable ? StoreLoginFormPhase::error :
      state_ == StoreLoginState::signed_in ? StoreLoginFormPhase::complete :
      StoreLoginFormPhase::idle;
  result.message = form_message_;
  result.revision = form_revision_;
  return result;
}

bool StoreNativeLogin::busy() const {
  return state_ == StoreLoginState::username ||
         state_ == StoreLoginState::password ||
         state_ == StoreLoginState::confirm_password ||
         state_ == StoreLoginState::exchanging;
}

bool StoreNativeLogin::can_continue_form(std::string_view origin,
                                         bool registering) const {
  return form_open_ && !busy() && !in_post_ime_guard() &&
         registering_ == registering &&
         origin_ == origin;
}

bool StoreNativeLogin::in_post_ime_guard() const {
  if (last_ime_accepted_at_ == std::chrono::steady_clock::time_point{} ||
      post_ime_guard_.count() <= 0) return false;
  const auto now = clock_();
  return now >= last_ime_accepted_at_ &&
         now - last_ime_accepted_at_ < post_ime_guard_;
}

void StoreNativeLogin::set_form_message(StoreLoginFormMessage message) {
  form_message_ = message;
  if (form_revision_ != 0xffffffffu) ++form_revision_;
}

bool StoreNativeLogin::prepare_form(std::string_view origin,
                                    bool store_action_verified,
                                    bool registering) {
  if (!store_action_verified || busy() || in_post_ime_guard()) return false;
  if (!valid_native_login_origin(origin) ||
      !transport_.approved_credential_origin(origin)) {
    state_ = StoreLoginState::unavailable;
    set_form_message(StoreLoginFormMessage::server_unavailable);
    return false;
  }
  if (!form_open_ || registering_ != registering || origin_ != origin) {
    clear_credentials();
    registering_ = registering;
    origin_.assign(origin);
    form_open_ = true;
    state_ = StoreLoginState::form_ready;
    set_form_message(StoreLoginFormMessage::none);
  }
  return true;
}

bool StoreNativeLogin::begin_after_verified_store_action(
    std::string_view origin, bool store_action_verified) {
  return begin(origin, store_action_verified, false);
}

bool StoreNativeLogin::begin_registration_after_verified_store_action(
    std::string_view origin, bool store_action_verified) {
  return begin(origin, store_action_verified, true);
}

bool StoreNativeLogin::sign_out_after_verified_store_action(
    std::string_view origin, bool store_action_verified) {
  if (!store_action_verified || state_ == StoreLoginState::username ||
      state_ == StoreLoginState::password ||
      state_ == StoreLoginState::confirm_password ||
      state_ == StoreLoginState::exchanging) return false;
  prompt_.close_and_clear();
  clear_credentials();
  ime_opened_at_ = {};
  last_ime_accepted_at_ = {};
  form_open_ = false;
  telemetry_ = {};
  if (!valid_native_login_origin(origin) ||
      !transport_.approved_credential_origin(origin)) {
    state_ = StoreLoginState::unavailable;
    return false;
  }
  state_ = StoreLoginState::exchanging;
  const bool signed_out = vault_.sign_out_scoped_pairing(origin, transport_);
  state_ = signed_out ? StoreLoginState::signed_out : StoreLoginState::failed;
  set_form_message(signed_out ? StoreLoginFormMessage::none :
                   StoreLoginFormMessage::server_error);
  return signed_out;
}

bool StoreNativeLogin::begin(std::string_view origin,
                             bool store_action_verified, bool registering) {
  if (!prepare_form(origin, store_action_verified, registering)) return false;
  prompt_.close_and_clear();
  clear_credentials();
  if (!prompt_.open(registering ? "Create account: username" :
                    "KFC Shop username", false, 80)) {
    stop(StoreLoginState::failed);
    set_form_message(StoreLoginFormMessage::keyboard_unavailable);
    return false;
  }
  ++telemetry_.username_ime_open;
  ime_opened_at_ = clock_();
  state_ = StoreLoginState::username;
  set_form_message(StoreLoginFormMessage::none);
  return true;
}

bool StoreNativeLogin::edit_password_after_verified_store_action(
    std::string_view origin, bool store_action_verified, bool registering) {
  if (!can_continue_form(origin, registering) ||
      !prepare_form(origin, store_action_verified, registering)) return false;
  scrub(password_);
  scrub(confirmation_);
  if (!prompt_.open(registering ? "Create account: password" :
                    "KFC Shop password", true, 128)) {
    state_ = StoreLoginState::failed;
    set_form_message(StoreLoginFormMessage::keyboard_unavailable);
    return false;
  }
  ++telemetry_.password_ime_open;
  ime_opened_at_ = clock_();
  state_ = StoreLoginState::password;
  set_form_message(StoreLoginFormMessage::none);
  return true;
}

bool StoreNativeLogin::edit_confirmation_after_verified_store_action(
    std::string_view origin, bool store_action_verified) {
  if (!can_continue_form(origin, true) ||
      !prepare_form(origin, store_action_verified, true)) return false;
  scrub(confirmation_);
  if (!prompt_.open("Confirm password", true, 128)) {
    state_ = StoreLoginState::failed;
    set_form_message(StoreLoginFormMessage::keyboard_unavailable);
    return false;
  }
  ime_opened_at_ = clock_();
  state_ = StoreLoginState::confirm_password;
  set_form_message(StoreLoginFormMessage::none);
  return true;
}

bool StoreNativeLogin::submit_after_verified_store_action(
    std::string_view origin, bool store_action_verified, bool registering) {
  if (!can_continue_form(origin, registering) ||
      !prepare_form(origin, store_action_verified, registering)) return false;
  telemetry_ = {};
  if (username_.empty()) {
    state_ = StoreLoginState::failed;
    set_form_message(StoreLoginFormMessage::username_required);
    return false;
  }
  if (password_.empty()) {
    state_ = StoreLoginState::failed;
    set_form_message(StoreLoginFormMessage::password_required);
    return false;
  }
  if (registering && confirmation_ != password_) {
    state_ = StoreLoginState::failed;
    set_form_message(StoreLoginFormMessage::passwords_mismatch);
    scrub(confirmation_);
    return false;
  }
  state_ = StoreLoginState::exchanging;
  set_form_message(StoreLoginFormMessage::none);
  exchange();
  return true;
}

void StoreNativeLogin::clear_credentials() {
  scrub(username_);
  scrub(password_);
  scrub(confirmation_);
}

void StoreNativeLogin::stop(StoreLoginState state) {
  prompt_.close_and_clear();
  ime_opened_at_ = {};
  state_ = state;
}

void StoreNativeLogin::cancel() {
  prompt_.close_and_clear();
  ime_opened_at_ = {};
  state_ = form_open_ ? StoreLoginState::form_ready : StoreLoginState::cancelled;
  set_form_message(StoreLoginFormMessage::entry_cancelled);
}

bool StoreNativeLogin::abandon_form() {
  if (!form_open_ || state_ == StoreLoginState::exchanging) return false;
  prompt_.close_and_clear();
  ime_opened_at_ = {};
  last_ime_accepted_at_ = {};
  clear_credentials();
  form_open_ = false;
  origin_.clear();
  state_ = StoreLoginState::cancelled;
  set_form_message(StoreLoginFormMessage::entry_cancelled);
  return true;
}

void StoreNativeLogin::tick() {
  if (state_ != StoreLoginState::username &&
      state_ != StoreLoginState::password &&
      state_ != StoreLoginState::confirm_password) return;
  const auto now = clock_();
  if (ime_opened_at_ != std::chrono::steady_clock::time_point{} &&
      now >= ime_opened_at_ &&
      now - ime_opened_at_ >= std::chrono::seconds(90)) {
    cancel();
    return;
  }
  const auto result = prompt_.poll();
  if (result == StorePromptResult::open) return;
  if (result == StorePromptResult::cancelled) {
    cancel();
    return;
  }
  if (result != StorePromptResult::accepted) {
    stop(StoreLoginState::failed);
    set_form_message(StoreLoginFormMessage::keyboard_unavailable);
    return;
  }
  ime_opened_at_ = {};
  last_ime_accepted_at_ = clock_();
  if (state_ == StoreLoginState::username) {
    username_ = prompt_.take_text_and_clear();
    prompt_.close_and_clear();
    bool valid_username = printable(username_, 80);
    if (registering_) {
      valid_username = username_.size() >= 3 && valid_username &&
          std::all_of(username_.begin(), username_.end(), [](unsigned char ch) {
            return (ch >= 'A' && ch <= 'Z') ||
                   (ch >= 'a' && ch <= 'z') ||
                   (ch >= '0' && ch <= '9') ||
                   ch == '.' || ch == '_' || ch == '-';
          });
    }
    if (!valid_username) {
      scrub(username_);
      stop(StoreLoginState::failed);
      set_form_message(StoreLoginFormMessage::username_invalid);
      return;
    }
    state_ = StoreLoginState::form_ready;
    set_form_message(StoreLoginFormMessage::username_ready);
    return;
  }
  if (state_ == StoreLoginState::confirm_password) {
    confirmation_ = prompt_.take_text_and_clear();
    prompt_.close_and_clear();
    if (!printable(confirmation_, 128)) {
      scrub(confirmation_);
      stop(StoreLoginState::failed);
      set_form_message(StoreLoginFormMessage::password_required);
      return;
    }
    state_ = StoreLoginState::form_ready;
    set_form_message(StoreLoginFormMessage::confirm_ready);
    return;
  }
  password_ = prompt_.take_text_and_clear();
  prompt_.close_and_clear();
  if (!printable(password_, 128) ||
      (registering_ && password_.size() < 12)) {
    const auto message = registering_ && !password_.empty() &&
                         password_.size() < 12 ?
        StoreLoginFormMessage::password_too_short :
        StoreLoginFormMessage::password_required;
    scrub(password_);
    stop(StoreLoginState::failed);
    set_form_message(message);
    return;
  }
  state_ = StoreLoginState::form_ready;
  set_form_message(StoreLoginFormMessage::password_ready);
}

void StoreNativeLogin::exchange() {
  if (!transport_.approved_credential_origin(origin_)) {
    stop(StoreLoginState::unavailable);
    set_form_message(StoreLoginFormMessage::server_unavailable);
    return;
  }
  std::string login_body = "{\"username\":";
  login_body.reserve(username_.size() * 2 + password_.size() * 2 + 32);
  append_json_string(login_body, username_);
  login_body += ",\"password\":";
  append_json_string(login_body, password_);
  login_body.push_back('}');
  ScrubOnExit clear_login_body{login_body};
  if (login_body.size() > 4096) {
    stop(StoreLoginState::failed);
    set_form_message(StoreLoginFormMessage::server_error);
    return;
  }
  auto login = transport_.post(origin_ +
                               (registering_ ? "/api/auth/register" :
                                               "/api/auth/login"), "",
                               login_body, 8192);
  if (registering_) {
    telemetry_.registration_reached = login.reached;
    telemetry_.registration_status = login.status;
  } else {
    telemetry_.login_reached = login.reached;
    telemetry_.login_status = login.status;
  }
  ScrubOnExit clear_login_reply{login.body};
  // Password is no longer needed once the login request has returned.
  scrub(password_);
  scrub(confirmation_);
  std::string broad;
  ScrubOnExit clear_broad{broad};
  if (!login.reached || login.status != (registering_ ? 201 : 200) ||
      !extract_token(login.body, "", broad)) {
    stop(StoreLoginState::failed);
    set_form_message(!login.reached ? StoreLoginFormMessage::server_unavailable :
        !registering_ && (login.status == 401 || login.status == 403) ?
        StoreLoginFormMessage::invalid_credentials :
        registering_ && login.status == 409 ?
        StoreLoginFormMessage::username_taken :
        StoreLoginFormMessage::server_error);
    return;
  }
  if (!transport_.approved_credential_origin(origin_)) {
    stop(StoreLoginState::unavailable);
    set_form_message(StoreLoginFormMessage::server_unavailable);
    return;
  }
  auto pairing = transport_.post(origin_ + "/api/store/pairings", broad,
                                 "{\"label\":\"PlayStation Store\"}", 8192);
  telemetry_.pairing_reached = pairing.reached;
  telemetry_.pairing_status = pairing.status;
  ScrubOnExit clear_pairing_reply{pairing.body};
  std::string scoped;
  ScrubOnExit clear_scoped{scoped};
  const bool paired = pairing.reached && pairing.status == 201 &&
                      extract_token(pairing.body, "kfcs_", scoped);
  // Revoke the broad session on every outcome; it is never persisted.
  auto logout = transport_.approved_credential_origin(origin_)
      ? transport_.post(origin_ + "/api/auth/logout", broad, "{}", 1024)
      : StoreLoginHttpReply{};
  telemetry_.logout_reached = logout.reached;
  telemetry_.logout_status = logout.status;
  ScrubOnExit clear_logout_body{logout.body};
  if (!paired || !logout.reached || logout.status != 200) {
    stop(StoreLoginState::failed);
    set_form_message(StoreLoginFormMessage::pairing_failed);
    return;
  }
  telemetry_.scoped_adopted = vault_.store_scoped_pairing(origin_, scoped);
  if (!telemetry_.scoped_adopted) {
    stop(StoreLoginState::failed);
    set_form_message(StoreLoginFormMessage::pairing_failed);
    return;
  }
  clear_credentials();
  stop(StoreLoginState::signed_in);
  form_open_ = false;
  set_form_message(registering_ ? StoreLoginFormMessage::account_created :
                   StoreLoginFormMessage::signed_in);
}

} // namespace homebrew_tab
