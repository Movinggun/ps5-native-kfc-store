#include "store_search_diagnostic.hpp"

#include <cstring>

namespace homebrew_tab {
namespace {

constexpr char prefix[] = "kfcsd1|";
constexpr int expected_length = 81;
constexpr int widths[] = {32, 1, 4, 1, 4, 4, 4, 1, 1, 4, 1, 1, 4};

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

bool StoreSearchDiagnosticChannel::arm(std::string_view nonce) {
  if (nonce.size() != 32) return false;
  for (unsigned char ch : nonce)
    if (hex_digit(ch) < 0) return false;
  std::lock_guard<std::mutex> lock(mutex_);
  if (armed_ && nonce == std::string_view(nonce_, 32)) return false;
  std::memcpy(nonce_, nonce.data(), 32);
  nonce_[32] = 0;
  last_sequence_ = 0;
  latest_ = {};
  has_latest_ = false;
  armed_ = true;
  return true;
}

StoreSearchDiagnosticResult StoreSearchDiagnosticChannel::push_message_utf16(
    const std::uint16_t *message, int length) {
  if (!message || length < 7) return StoreSearchDiagnosticResult::unrelated;
  for (int i = 0; i < 7; ++i)
    if (message[i] != static_cast<std::uint16_t>(prefix[i]))
      return StoreSearchDiagnosticResult::unrelated;
  if (length != expected_length) return StoreSearchDiagnosticResult::rejected;
  std::uint32_t fields[13]{};
  int offset = 7;
  for (int field = 0; field < 13; ++field) {
    for (int i = 0; i < widths[field]; ++i) {
      const int digit = hex_digit(message[offset++]);
      if (digit < 0) return StoreSearchDiagnosticResult::rejected;
      if (field != 0) fields[field] = (fields[field] << 4) | digit;
    }
    if (field < 12 && message[offset++] != '|')
      return StoreSearchDiagnosticResult::rejected;
  }
  if (offset != expected_length) return StoreSearchDiagnosticResult::rejected;
  const unsigned phase = fields[1], sequence = fields[2];
  const unsigned state = fields[3];
  if (!phase || phase > 6 || !sequence || state > 7 ||
      fields[10] > 1 || fields[11] > 1 ||
      fields[4] > fields[12] || fields[5] > fields[12] ||
      (phase == 1 && (state < 1 || state > 3)) ||
      (phase == 2 && state != 2) ||
      (phase == 3 && state != 3) ||
      (phase == 5 && state != 4) ||
      (phase == 6 && state != 3))
    return StoreSearchDiagnosticResult::rejected;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || sequence <= last_sequence_) return StoreSearchDiagnosticResult::rejected;
  std::uint16_t difference = 0;
  for (int i = 0; i < 32; ++i)
    difference |= message[7 + i] ^ static_cast<std::uint16_t>(nonce_[i]);
  if (difference) return StoreSearchDiagnosticResult::rejected;
  latest_ = {
      static_cast<std::uint8_t>(phase), static_cast<std::uint8_t>(state),
      static_cast<std::uint16_t>(fields[4]),
      static_cast<std::uint16_t>(fields[5]),
      static_cast<std::uint16_t>(fields[6]),
      static_cast<std::uint8_t>(fields[7]),
      static_cast<std::uint8_t>(fields[8]),
      static_cast<std::uint16_t>(fields[9]),
      fields[10] == 1, fields[11] == 1,
      static_cast<std::uint16_t>(fields[12])};
  last_sequence_ = static_cast<std::uint16_t>(sequence);
  has_latest_ = true;
  return StoreSearchDiagnosticResult::accepted;
}

bool StoreSearchDiagnosticChannel::take_latest(
    StoreSearchDiagnosticSnapshot &snapshot) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || !has_latest_) return false;
  snapshot = latest_;
  has_latest_ = false;
  return true;
}

void StoreSearchDiagnosticChannel::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  scrub(nonce_, sizeof(nonce_));
  latest_ = {};
  last_sequence_ = 0;
  has_latest_ = false;
  armed_ = false;
}

} // namespace homebrew_tab
