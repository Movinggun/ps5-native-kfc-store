#include "store_search_mailbox_status.hpp"

namespace homebrew_tab {
namespace {
constexpr char prefix[] = "kfcsm1|";
constexpr int length_expected = 37;
constexpr int widths[] = {1, 4, 4, 4, 4, 8};

int hex_digit(std::uint16_t value) {
  if (value >= '0' && value <= '9') return value - '0';
  if (value >= 'a' && value <= 'f') return value - 'a' + 10;
  return -1;
}
} // namespace

void StoreSearchMailboxStatusChannel::arm() {
  std::lock_guard<std::mutex> lock(mutex_);
  latest_ = {};
  armed_ = true;
  has_latest_ = false;
}

StoreSearchMailboxStatusResult
StoreSearchMailboxStatusChannel::push_message_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7) return StoreSearchMailboxStatusResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(prefix[i]))
      return StoreSearchMailboxStatusResult::unrelated;
  if (length != length_expected) return StoreSearchMailboxStatusResult::rejected;
  std::uint32_t fields[6]{};
  int offset = 7;
  for (int field = 0; field < 6; ++field) {
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offset++]);
      if (digit < 0) return StoreSearchMailboxStatusResult::rejected;
      fields[field] = (fields[field] << 4) | static_cast<std::uint32_t>(digit);
    }
    if (field < 5 && message[offset++] != '|')
      return StoreSearchMailboxStatusResult::rejected;
  }
  if (offset != length_expected || fields[0] > 5)
    return StoreSearchMailboxStatusResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_) return StoreSearchMailboxStatusResult::rejected;
  latest_ = {static_cast<std::uint8_t>(fields[0]),
             static_cast<std::uint16_t>(fields[1]),
             static_cast<std::uint16_t>(fields[2]),
             static_cast<std::uint16_t>(fields[3]),
             static_cast<std::uint16_t>(fields[4]), fields[5]};
  has_latest_ = true;
  return StoreSearchMailboxStatusResult::accepted;
}

bool StoreSearchMailboxStatusChannel::take_latest(
    StoreSearchMailboxStatusSnapshot &snapshot) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!has_latest_ || !armed_) return false;
  snapshot = latest_;
  has_latest_ = false;
  return true;
}

void StoreSearchMailboxStatusChannel::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  latest_ = {};
  armed_ = false;
  has_latest_ = false;
}

} // namespace homebrew_tab
