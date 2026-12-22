#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

namespace homebrew_tab {

// One-shot in-process transfer from native IME to a future loopback HTTP
// listener. The listener must bind 127.0.0.1 only and serve the JSON returned
// here with no cache, no logging, and a fixed wildcard CORS header.
class StoreSearchMailbox {
public:
  ~StoreSearchMailbox();
  bool arm(std::string_view nonce);
  // Takes ownership of accepted text and clears the caller's string.
  bool publish(std::string &query);
  bool has_pending() const;
  // One successful read consumes and scrubs the pending query.
  std::optional<std::string> take_json(std::string_view nonce);
  // The future socket sender calls this immediately after the response bytes
  // have been written, including on a short write or closed connection.
  static void clear_response(std::string &response);
  void disarm();

private:
  mutable std::mutex mutex_;
  char nonce_[33]{};
  std::string pending_;
  std::uint32_t sequence_ = 0;
  bool armed_ = false;
  bool has_pending_ = false;
};

// The #524 action sequence makes each Search press a distinct one-shot URL.
// It prevents a response from an earlier press being replayed on the next.
std::string store_search_request_nonce(std::string_view store_nonce,
                                       std::uint32_t press_sequence);

} // namespace homebrew_tab
