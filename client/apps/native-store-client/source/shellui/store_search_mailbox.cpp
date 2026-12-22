#include "store_search_mailbox.hpp"

#include "store_native_search.hpp"

#include <cstring>

namespace homebrew_tab {
namespace {

bool lower_hex(unsigned char ch) {
  return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
}

void scrub(std::string &value) {
  volatile char *bytes = value.empty() ? nullptr : value.data();
  for (std::size_t i = 0; i < value.size(); ++i) bytes[i] = 0;
  value.clear();
}

void scrub(char *value, std::size_t size) {
  volatile char *bytes = value;
  for (std::size_t i = 0; i < size; ++i) bytes[i] = 0;
}

std::string json_string(std::string_view value) {
  std::string result;
  result.reserve(value.size() + 2);
  result.push_back('"');
  for (unsigned char ch : value) {
    if (ch == '"' || ch == '\\') result.push_back('\\');
    result.push_back(static_cast<char>(ch));
  }
  result.push_back('"');
  return result;
}

} // namespace

std::string store_search_request_nonce(std::string_view store_nonce,
                                       std::uint32_t press_sequence) {
  if (store_nonce.size() != 32 || !press_sequence) return {};
  for (unsigned char ch : store_nonce)
    if (!lower_hex(ch)) return {};
  std::uint32_t tail = 0;
  for (std::size_t i = 24; i < 32; ++i) {
    const unsigned char ch = store_nonce[i];
    tail = (tail << 4) | (ch <= '9' ? ch - '0' : ch - 'a' + 10);
  }
  tail ^= press_sequence;
  std::string derived(store_nonce.substr(0, 24));
  static constexpr char hex[] = "0123456789abcdef";
  for (int shift = 28; shift >= 0; shift -= 4)
    derived.push_back(hex[(tail >> shift) & 15]);
  return derived;
}

StoreSearchMailbox::~StoreSearchMailbox() { disarm(); }

bool StoreSearchMailbox::arm(std::string_view nonce) {
  if (nonce.size() != 32) return false;
  for (unsigned char ch : nonce)
    if (!lower_hex(ch)) return false;
  std::lock_guard<std::mutex> lock(mutex_);
  if (armed_ && nonce == std::string_view(nonce_, 32)) return false;
  scrub(pending_);
  scrub(nonce_, sizeof(nonce_));
  std::memcpy(nonce_, nonce.data(), 32);
  nonce_[32] = 0;
  sequence_ = 0;
  has_pending_ = false;
  armed_ = true;
  return true;
}

bool StoreSearchMailbox::publish(std::string &query) {
  if (!valid_native_search_query(query)) {
    scrub(query);
    return false;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || has_pending_ || sequence_ == UINT32_MAX) {
    scrub(query);
    return false;
  }
  pending_.swap(query);
  scrub(query);
  has_pending_ = true;
  return true;
}

bool StoreSearchMailbox::has_pending() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return armed_ && has_pending_;
}

std::optional<std::string> StoreSearchMailbox::take_json(
    std::string_view nonce) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!armed_ || nonce != std::string_view(nonce_, 32) || !has_pending_)
    return std::nullopt;
  ++sequence_;
  std::string json = "{\"v\":1,\"nonce\":\"";
  json.append(nonce_);
  json += "\",\"seq\":" + std::to_string(sequence_) + ",\"query\":";
  json += json_string(pending_);
  json.push_back('}');
  scrub(pending_);
  has_pending_ = false;
  return json;
}

void StoreSearchMailbox::clear_response(std::string &response) {
  scrub(response);
}

void StoreSearchMailbox::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  scrub(pending_);
  scrub(nonce_, sizeof(nonce_));
  sequence_ = 0;
  has_pending_ = false;
  armed_ = false;
}

} // namespace homebrew_tab
