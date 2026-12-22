#include "store_native_login_press.hpp"

#include <cstring>

namespace homebrew_tab {
namespace {

constexpr char prefix[] = "kfcsl1|";
constexpr char login_password_prefix[] = "kfclp1|";
constexpr char login_submit_prefix[] = "kfcls1|";
constexpr char register_prefix[] = "kfcsr1|";
constexpr char register_password_prefix[] = "kfcrp1|";
constexpr char register_confirm_prefix[] = "kfcrc1|";
constexpr char register_submit_prefix[] = "kfcrs1|";
constexpr char sign_out_prefix[] = "kfclo1|";
constexpr char cancel_form_prefix[] = "kfclx1|";
constexpr int expected_length = 85;
constexpr char category_prefix[] = "kfclc1|";
constexpr int category_expected_length = 63;
constexpr char status_prefix[] = "kfcld1|";
constexpr int status_expected_length = 83;
constexpr char route_prefix[] = "kfclr1|";
constexpr int route_expected_length = 68;
constexpr char navigation_prefix[] = "kfcln1|";
constexpr int navigation_expected_length = 68;
constexpr char openurl_prefix[] = "kfcul1|";
constexpr int openurl_expected_length = 68;
constexpr auto action_settle = std::chrono::milliseconds(1500);

bool lower_hex(std::uint16_t value) {
  return (value >= '0' && value <= '9') ||
         (value >= 'a' && value <= 'f');
}

int hex_digit(std::uint16_t value) {
  if (value >= '0' && value <= '9') return value - '0';
  if (value >= 'a' && value <= 'f') return value - 'a' + 10;
  return -1;
}

void scrub(char *data, std::size_t size) {
  volatile char *bytes = data;
  for (std::size_t i = 0; i < size; ++i) bytes[i] = 0;
}

} // namespace

bool StoreNativeLoginPressChannel::arm(std::string_view nonce) {
  if (nonce.size() != 32) return false;
  for (unsigned char ch : nonce)
    if (!lower_hex(ch)) return false;
  std::lock_guard<std::mutex> lock(mutex_);
  if (armed_) return false;
  std::memcpy(nonce_.data(), nonce.data(), nonce.size());
  nonce_[32] = 0;
  last_sequence_ = 0;
  category_diagnostic_ = {};
  status_diagnostic_ = {};
  route_diagnostic_ = {};
  navigation_diagnostic_ = {};
  openurl_diagnostic_ = {};
  pending_ = false;
  pending_in_place_ = false;
  armed_ = true;
  return true;
}

StoreLoginCategoryDiagnosticResult
StoreNativeLoginPressChannel::push_category_diagnostic_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7)
    return StoreLoginCategoryDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(category_prefix[i]))
      return StoreLoginCategoryDiagnosticResult::unrelated;
  if (length != category_expected_length || message[39] != '|' ||
      message[48] != '|' || message[53] != '|' || message[58] != '|')
    return StoreLoginCategoryDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreLoginCategoryDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginCategoryDiagnosticResult::rejected;
  const int offsets[] = {40, 49, 54, 59};
  const int widths[] = {8, 4, 4, 4};
  std::uint32_t fields[4]{};
  for (int field = 0; field < 4; ++field)
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offsets[field] + i]);
      if (digit < 0) return StoreLoginCategoryDiagnosticResult::rejected;
      fields[field] = (fields[field] << 4) |
                      static_cast<std::uint32_t>(digit);
    }
  if (!fields[0] || fields[0] > 32 ||
      fields[0] <= category_diagnostic_.sequence ||
      fields[1] < fields[2] || fields[1] < category_diagnostic_.requests ||
      fields[2] < category_diagnostic_.emitted ||
      fields[3] < category_diagnostic_.rejected)
    return StoreLoginCategoryDiagnosticResult::rejected;
  category_diagnostic_ = {fields[0], static_cast<std::uint16_t>(fields[1]),
      static_cast<std::uint16_t>(fields[2]),
      static_cast<std::uint16_t>(fields[3])};
  return StoreLoginCategoryDiagnosticResult::accepted;
}

StoreLoginCategoryDiagnosticSnapshot
StoreNativeLoginPressChannel::category_diagnostic_snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return category_diagnostic_;
}

StoreLoginStatusDiagnosticResult
StoreNativeLoginPressChannel::push_status_diagnostic_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7)
    return StoreLoginStatusDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(status_prefix[i]))
      return StoreLoginStatusDiagnosticResult::unrelated;
  if (length != status_expected_length)
    return StoreLoginStatusDiagnosticResult::rejected;
  const int separators[] = {39, 48, 53, 58, 63, 68, 73, 78};
  for (int separator : separators)
    if (message[separator] != '|')
      return StoreLoginStatusDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreLoginStatusDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginStatusDiagnosticResult::rejected;
  const int offsets[] = {40, 49, 54, 59, 64, 69, 74, 79};
  const int widths[] = {8, 4, 4, 4, 4, 4, 4, 4};
  std::uint32_t fields[8]{};
  for (int field = 0; field < 8; ++field)
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offsets[field] + i]);
      if (digit < 0) return StoreLoginStatusDiagnosticResult::rejected;
      fields[field] = (fields[field] << 4) |
                      static_cast<std::uint32_t>(digit);
    }
  const auto previous = status_diagnostic_;
  if (!fields[0] || fields[0] > 32 ||
      fields[0] <= previous.sequence ||
      fields[1] < previous.polls || fields[2] < previous.responses ||
      fields[3] < previous.status_failures ||
      fields[4] < previous.route_attempts ||
      fields[5] < previous.route_successes ||
      fields[6] < previous.route_missing_require ||
      fields[7] < previous.route_stack_misses ||
      fields[2] > fields[1] || fields[3] > fields[1] ||
      fields[5] > fields[4] || fields[6] > fields[4] ||
      fields[7] > fields[4])
    return StoreLoginStatusDiagnosticResult::rejected;
  status_diagnostic_ = {
      fields[0], static_cast<std::uint16_t>(fields[1]),
      static_cast<std::uint16_t>(fields[2]),
      static_cast<std::uint16_t>(fields[3]),
      static_cast<std::uint16_t>(fields[4]),
      static_cast<std::uint16_t>(fields[5]),
      static_cast<std::uint16_t>(fields[6]),
      static_cast<std::uint16_t>(fields[7])};
  return StoreLoginStatusDiagnosticResult::accepted;
}

StoreLoginStatusDiagnosticSnapshot
StoreNativeLoginPressChannel::status_diagnostic_snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return status_diagnostic_;
}

StoreLoginRouteDiagnosticResult
StoreNativeLoginPressChannel::push_route_diagnostic_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7)
    return StoreLoginRouteDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(route_prefix[i]))
      return StoreLoginRouteDiagnosticResult::unrelated;
  if (length != route_expected_length || message[39] != '|' ||
      message[48] != '|' || message[53] != '|' || message[58] != '|' ||
      message[63] != '|')
    return StoreLoginRouteDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreLoginRouteDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginRouteDiagnosticResult::rejected;
  const int offsets[] = {40, 49, 54, 59, 64};
  const int widths[] = {8, 4, 4, 4, 4};
  std::uint32_t fields[5]{};
  for (int field = 0; field < 5; ++field)
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offsets[field] + i]);
      if (digit < 0) return StoreLoginRouteDiagnosticResult::rejected;
      fields[field] = (fields[field] << 4) |
                      static_cast<std::uint32_t>(digit);
    }
  if (!fields[0] || fields[0] > 32 ||
      fields[0] <= route_diagnostic_.sequence ||
      fields[1] < 1 || fields[1] > 0xb || fields[4] > 7)
    return StoreLoginRouteDiagnosticResult::rejected;
  route_diagnostic_ = {fields[0],
      static_cast<std::uint16_t>(fields[1]),
      static_cast<std::uint16_t>(fields[2]),
      static_cast<std::uint16_t>(fields[3]),
      static_cast<std::uint16_t>(fields[4])};
  return StoreLoginRouteDiagnosticResult::accepted;
}

StoreLoginRouteDiagnosticSnapshot
StoreNativeLoginPressChannel::route_diagnostic_snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return route_diagnostic_;
}

StoreLoginNavigationDiagnosticResult
StoreNativeLoginPressChannel::push_navigation_diagnostic_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7)
    return StoreLoginNavigationDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(navigation_prefix[i]))
      return StoreLoginNavigationDiagnosticResult::unrelated;
  if (length != navigation_expected_length || message[39] != '|' ||
      message[48] != '|' || message[53] != '|' || message[58] != '|' ||
      message[63] != '|')
    return StoreLoginNavigationDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreLoginNavigationDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginNavigationDiagnosticResult::rejected;
  const int offsets[] = {40, 49, 54, 59, 64};
  const int widths[] = {8, 4, 4, 4, 4};
  std::uint32_t fields[5]{};
  for (int field = 0; field < 5; ++field)
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offsets[field] + i]);
      if (digit < 0) return StoreLoginNavigationDiagnosticResult::rejected;
      fields[field] = (fields[field] << 4) |
                      static_cast<std::uint32_t>(digit);
    }
  if (!fields[0] || fields[0] > 32 ||
      fields[0] <= navigation_diagnostic_.sequence ||
      fields[1] < 1 || fields[1] > 0xe || fields[4] > 7)
    return StoreLoginNavigationDiagnosticResult::rejected;
  navigation_diagnostic_ = {fields[0],
      static_cast<std::uint16_t>(fields[1]),
      static_cast<std::uint16_t>(fields[2]),
      static_cast<std::uint16_t>(fields[3]),
      static_cast<std::uint16_t>(fields[4])};
  return StoreLoginNavigationDiagnosticResult::accepted;
}

StoreLoginNavigationDiagnosticSnapshot
StoreNativeLoginPressChannel::navigation_diagnostic_snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return navigation_diagnostic_;
}

StoreLoginOpenUrlDiagnosticResult
StoreNativeLoginPressChannel::push_openurl_diagnostic_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7)
    return StoreLoginOpenUrlDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(openurl_prefix[i]))
      return StoreLoginOpenUrlDiagnosticResult::unrelated;
  if (length != openurl_expected_length || message[39] != '|' ||
      message[48] != '|' || message[53] != '|' || message[58] != '|' ||
      message[63] != '|')
    return StoreLoginOpenUrlDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreLoginOpenUrlDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginOpenUrlDiagnosticResult::rejected;
  const int offsets[] = {40, 49, 54, 59, 64};
  const int widths[] = {8, 4, 4, 4, 4};
  std::uint32_t fields[5]{};
  for (int field = 0; field < 5; ++field)
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offsets[field] + i]);
      if (digit < 0) return StoreLoginOpenUrlDiagnosticResult::rejected;
      fields[field] = (fields[field] << 4) |
                      static_cast<std::uint32_t>(digit);
    }
  const bool valid_shape = fields[1] == 2 ?
      fields[2] >= 1 && fields[2] <= 5 : fields[2] == 0;
  if (!fields[0] || fields[0] > 32 ||
      fields[0] <= openurl_diagnostic_.sequence ||
      // 1-5: native OpenURL hook; 6-8: captured Store #11 LinkingPS hook.
      fields[1] < 1 || fields[1] > 8 || !valid_shape ||
      fields[3] < openurl_diagnostic_.handled ||
      fields[4] < openurl_diagnostic_.delegated ||
      fields[3] + fields[4] > fields[0])
    return StoreLoginOpenUrlDiagnosticResult::rejected;
  openurl_diagnostic_ = {fields[0],
      static_cast<std::uint16_t>(fields[1]),
      static_cast<std::uint16_t>(fields[2]),
      static_cast<std::uint16_t>(fields[3]),
      static_cast<std::uint16_t>(fields[4])};
  return StoreLoginOpenUrlDiagnosticResult::accepted;
}

StoreLoginOpenUrlDiagnosticSnapshot
StoreNativeLoginPressChannel::openurl_diagnostic_snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return openurl_diagnostic_;
}

StoreLoginPressResult StoreNativeLoginPressChannel::push_message_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7) return StoreLoginPressResult::unrelated;
  StoreAccountAction action = StoreAccountAction::sign_in;
  bool login = true, login_password = true, login_submit = true;
  bool registration = true, register_password = true;
  bool register_confirm = true, register_submit = true, sign_out = true;
  bool cancel_form = true;
  for (int i = 0; i < 7; ++i) {
    login &= message[i] == static_cast<std::uint16_t>(prefix[i]);
    login_password &= message[i] ==
        static_cast<std::uint16_t>(login_password_prefix[i]);
    login_submit &= message[i] ==
        static_cast<std::uint16_t>(login_submit_prefix[i]);
    registration &= message[i] == static_cast<std::uint16_t>(register_prefix[i]);
    register_password &= message[i] ==
        static_cast<std::uint16_t>(register_password_prefix[i]);
    register_confirm &= message[i] ==
        static_cast<std::uint16_t>(register_confirm_prefix[i]);
    register_submit &= message[i] ==
        static_cast<std::uint16_t>(register_submit_prefix[i]);
    sign_out &= message[i] == static_cast<std::uint16_t>(sign_out_prefix[i]);
    cancel_form &= message[i] ==
        static_cast<std::uint16_t>(cancel_form_prefix[i]);
  }
  if (!login && !login_password && !login_submit && !registration &&
      !register_password && !register_confirm && !register_submit && !sign_out &&
      !cancel_form)
    return StoreLoginPressResult::unrelated;
  if (login_password) action = StoreAccountAction::sign_in_password;
  if (login_submit) action = StoreAccountAction::sign_in_submit;
  if (registration) action = StoreAccountAction::register_account;
  if (register_password) action = StoreAccountAction::register_password;
  if (register_confirm) action = StoreAccountAction::register_confirm;
  if (register_submit) action = StoreAccountAction::register_submit;
  if (sign_out) action = StoreAccountAction::sign_out;
  if (cancel_form) action = StoreAccountAction::cancel_form;
  const bool in_place = length == expected_length + 2 &&
      message[expected_length] == '|' &&
      message[expected_length + 1] == '1';
  if ((length != expected_length && !in_place) ||
      (cancel_form && in_place) ||
      message[39] != '|' || message[76] != '|')
    return StoreLoginPressResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || (pending_ && !cancel_form))
    return StoreLoginPressResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreLoginPressResult::rejected;
  std::array<char, 37> detail{};
  for (int i = 0; i < 36; ++i) {
    const std::uint16_t ch = message[40 + i];
    const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
    if (dash ? ch != '-' : !lower_hex(ch))
      return StoreLoginPressResult::rejected;
    detail[i] = static_cast<char>(ch);
  }
  if (detail[14] != '8' || detail[19] != '8' ||
      detail[21] != '0' || detail[22] != '0' ||
      std::memcmp(detail.data() + 24, "4b4643444554", 12) != 0)
    return StoreLoginPressResult::rejected;
  if (pending_ &&
      std::memcmp(pending_detail_.data(), detail.data(), detail.size()) != 0)
    return StoreLoginPressResult::rejected;
  std::uint32_t sequence = 0;
  for (int i = 0; i < 8; ++i) {
    const int digit = hex_digit(message[77 + i]);
    if (digit < 0) return StoreLoginPressResult::rejected;
    sequence = (sequence << 4) | static_cast<std::uint32_t>(digit);
  }
  if (!sequence || sequence <= last_sequence_)
    return StoreLoginPressResult::rejected;
  pending_detail_ = detail;
  pending_action_ = action;
  // Back supersedes a pending field press and must abort a live IME on the
  // next worker tick without waiting for a new Store page to settle.
  pending_in_place_ = in_place || cancel_form;
  observed_at_ = std::chrono::steady_clock::now();
  last_sequence_ = sequence;
  pending_ = true;
  return StoreLoginPressResult::queued;
}

bool StoreNativeLoginPressChannel::take_recent(
    std::array<char, 37> &detail_id) {
  StoreAccountAction ignored = StoreAccountAction::sign_in;
  return take_recent(detail_id, ignored);
}

bool StoreNativeLoginPressChannel::take_recent(
    std::array<char, 37> &detail_id, StoreAccountAction &action) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || !pending_) return false;
  const auto age = std::chrono::steady_clock::now() - observed_at_;
  // A verified in-place press has already suppressed navigation and kept
  // the matching account form mounted. Legacy category navigation still
  // needs the settle interval before opening the system keyboard.
  if (!pending_in_place_ && age < action_settle) return false;
  const bool recent = age <= std::chrono::seconds(10);
  if (recent) {
    detail_id = pending_detail_;
    action = pending_action_;
  }
  scrub(pending_detail_.data(), pending_detail_.size());
  pending_action_ = StoreAccountAction::sign_in;
  pending_in_place_ = false;
  observed_at_ = {};
  pending_ = false;
  return recent;
}

void StoreNativeLoginPressChannel::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  scrub(nonce_.data(), nonce_.size());
  scrub(pending_detail_.data(), pending_detail_.size());
  pending_action_ = StoreAccountAction::sign_in;
  pending_in_place_ = false;
  observed_at_ = {};
  last_sequence_ = 0;
  category_diagnostic_ = {};
  status_diagnostic_ = {};
  route_diagnostic_ = {};
  navigation_diagnostic_ = {};
  openurl_diagnostic_ = {};
  pending_ = false;
  armed_ = false;
}

} // namespace homebrew_tab
