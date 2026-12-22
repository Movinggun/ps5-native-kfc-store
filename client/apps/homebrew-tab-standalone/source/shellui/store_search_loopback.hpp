#pragma once

#include "store_search_mailbox.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StoreSearchLoopbackResult {
  disabled, waiting, served, preflight, rejected, expired, io_error
};

// Numeric only. This never contains the request target, nonce, or query.
enum class StoreSearchLoopbackRejectReason : unsigned {
  none = 0,
  non_loopback_peer = 1,
  incomplete_headers = 2,
  oversized_or_invalid = 3,
  unexpected_request_line = 4,
  wrong_request_nonce = 5,
  invalid_header = 6,
  invalid_host = 7,
  wrong_request_sequence = 8,
  unexpected_request_suffix = 9,
  unsupported_request_version = 10,
  unexpected_request_form = 11,
  unsupported_request_method = 12,
};

// A one-query listener. It is closed by default and binds only to IPv4
// loopback after an accepted IME query is already pending in the mailbox.
// Poll once from the native worker; never run socket I/O on the Store thread.
class StoreSearchLoopbackListener {
public:
  ~StoreSearchLoopbackListener();
  StoreSearchLoopbackListener(const StoreSearchLoopbackListener &) = delete;
  StoreSearchLoopbackListener &operator=(const StoreSearchLoopbackListener &) = delete;
  StoreSearchLoopbackListener() = default;

  bool start(StoreSearchMailbox &mailbox, std::string_view nonce,
             std::uint64_t now_ms, std::uint16_t port = 19180);
  StoreSearchLoopbackResult poll_once(std::uint64_t now_ms);
  void stop();
  bool active() const { return fd_ >= 0; }
  std::uint16_t port() const { return port_; }
  StoreSearchLoopbackRejectReason last_reject_reason() const {
    return last_reject_reason_;
  }

private:
  int fd_ = -1;
  StoreSearchMailbox *mailbox_ = nullptr;
  char nonce_[33]{};
  std::uint64_t started_ms_ = 0;
  std::uint16_t port_ = 0;
  unsigned connections_ = 0;
  unsigned preflights_ = 0;
  unsigned rejected_ = 0;
  StoreSearchLoopbackRejectReason last_reject_reason_ =
      StoreSearchLoopbackRejectReason::none;
  std::string response_for(std::string_view request, bool &served,
                           bool &preflight);
};

} // namespace homebrew_tab
