#include "store_native_search_press.hpp"

#include <cstring>

namespace homebrew_tab {
namespace {

constexpr char prefix[] = "kfcsearch1|";
constexpr char search_view[] = "4b464355-544c-8000-8001-4b464355544c";
constexpr int expected_length = 89;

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

bool StoreNativeSearchPressChannel::arm(std::string_view nonce) {
  if (nonce.size() != 32) return false;
  for (unsigned char ch : nonce)
    if (!lower_hex(ch)) return false;
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto &session : sessions_)
    if (session.armed && nonce == std::string_view(session.nonce, 32))
      return false;
  std::size_t selected = max_sessions;
  for (std::size_t offset = 0; offset < max_sessions; ++offset) {
    const std::size_t candidate = (next_session_ + offset) % max_sessions;
    if (!sessions_[candidate].armed) { selected = candidate; break; }
  }
  if (selected == max_sessions) {
    // Bound retained Store entries, but never evict a pending Search press.
    selected = next_session_;
    if (pending_ && selected == pending_session_)
      selected = (selected + 1) % max_sessions;
  }
  auto &session = sessions_[selected];
  scrub(session.nonce, sizeof(session.nonce));
  std::memcpy(session.nonce, nonce.data(), 32);
  session.nonce[32] = 0;
  session.last_sequence = 0;
  session.armed = true;
  next_session_ = (selected + 1) % max_sessions;
  return true;
}

void StoreNativeSearchPressChannel::retire(std::string_view nonce) {
  if (nonce.size() != 32) return;
  std::lock_guard<std::mutex> lock(mutex_);
  for (std::size_t i = 0; i < max_sessions; ++i) {
    auto &session = sessions_[i];
    if (!session.armed || nonce != std::string_view(session.nonce, 32))
      continue;
    if (pending_ && pending_session_ == i) {
      pending_ = false;
      pending_session_ = max_sessions;
      observed_at_ = {};
    }
    scrub(session.nonce, sizeof(session.nonce));
    session.last_sequence = 0;
    session.armed = false;
    return;
  }
}

StoreSearchPressResult StoreNativeSearchPressChannel::push_message_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 11) return StoreSearchPressResult::unrelated;
  for (int i = 0; i < 11; ++i)
    if (message[i] != static_cast<std::uint16_t>(prefix[i]))
      return StoreSearchPressResult::unrelated;
  if (length != expected_length || message[43] != '|' || message[80] != '|')
    return StoreSearchPressResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  for (int i = 0; i < 36; ++i)
    if (message[44 + i] != static_cast<std::uint16_t>(search_view[i]))
      return StoreSearchPressResult::rejected;
  std::uint32_t sequence = 0;
  for (int i = 0; i < 8; ++i) {
    const int digit = hex_digit(message[81 + i]);
    if (digit < 0) return StoreSearchPressResult::rejected;
    sequence = (sequence << 4) | static_cast<std::uint32_t>(digit);
  }
  if (!sequence || pending_) return StoreSearchPressResult::rejected;
  std::size_t matched = max_sessions;
  for (std::size_t index = 0; index < max_sessions; ++index) {
    const auto &session = sessions_[index];
    if (!session.armed) continue;
    std::uint16_t difference = 0;
    for (int i = 0; i < 32; ++i)
      difference |= message[11 + i] ^
          static_cast<std::uint16_t>(session.nonce[i]);
    if (!difference) { matched = index; break; }
  }
  if (matched == max_sessions ||
      sequence <= sessions_[matched].last_sequence)
    return StoreSearchPressResult::rejected;
  observed_at_ = std::chrono::steady_clock::now();
  sessions_[matched].last_sequence = sequence;
  pending_session_ = matched;
  pending_ = true;
  return StoreSearchPressResult::queued;
}

bool StoreNativeSearchPressChannel::take_recent(
    std::uint32_t *press_sequence, std::string *base_nonce) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!pending_ || pending_session_ >= max_sessions ||
      !sessions_[pending_session_].armed) return false;
  const bool recent = std::chrono::steady_clock::now() - observed_at_ <=
                      std::chrono::seconds(10);
  if (press_sequence) *press_sequence =
      recent ? sessions_[pending_session_].last_sequence : 0;
  if (base_nonce) {
    base_nonce->clear();
    if (recent) base_nonce->assign(sessions_[pending_session_].nonce, 32);
  }
  observed_at_ = {};
  pending_ = false;
  pending_session_ = max_sessions;
  return recent;
}

void StoreNativeSearchPressChannel::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto &session : sessions_) {
    scrub(session.nonce, sizeof(session.nonce));
    session.last_sequence = 0;
    session.armed = false;
  }
  next_session_ = 0;
  pending_session_ = max_sessions;
  observed_at_ = {};
  pending_ = false;
}

} // namespace homebrew_tab
