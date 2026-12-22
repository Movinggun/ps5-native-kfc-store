#include "store_search_loopback.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace homebrew_tab {
namespace {

// The Store WebView can attach several browser and origin headers. This is a
// strict header-only cap; no request body is accepted or used.
constexpr std::size_t max_request = 4096;
constexpr std::size_t max_query_suffix = 128;
constexpr std::uint64_t max_lifetime_ms = 120000;
constexpr unsigned max_preflights = 64;
constexpr unsigned max_rejected = 8;

void scrub(char *value, std::size_t size) {
  volatile char *bytes = value;
  for (std::size_t i = 0; i < size; ++i) bytes[i] = 0;
}

bool lower_hex(unsigned char ch) {
  return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
}

bool expected_target(std::string_view target, std::string_view exact) {
  if (target == exact) return true;
  if (target.size() <= exact.size() + 1 ||
      target.substr(0, exact.size()) != exact ||
      target[exact.size()] != '?') return false;
  const std::string_view query = target.substr(exact.size() + 1);
  if (query.size() > max_query_suffix) return false;
  // The Store fetch layer may add a cache-busting query. It is ignored;
  // only a small set of unambiguous ASCII query characters is accepted.
  for (unsigned char ch : query) {
    const bool alphanumeric = (ch >= '0' && ch <= '9') ||
        (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    if (!alphanumeric && ch != '-' && ch != '.' && ch != '_' &&
        ch != '~' && ch != '%' && ch != '=' && ch != '&' && ch != '+')
      return false;
  }
  return true;
}

bool ascii_equal_ci(std::string_view left, std::string_view right) {
  if (left.size() != right.size()) return false;
  for (std::size_t i = 0; i < left.size(); ++i) {
    unsigned char ch = static_cast<unsigned char>(left[i]);
    if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    if (ch != static_cast<unsigned char>(right[i])) return false;
  }
  return true;
}

std::string_view trim_http_space(std::string_view value) {
  while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
    value.remove_prefix(1);
  while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
    value.remove_suffix(1);
  return value;
}

std::string http_response(int status, std::string_view reason,
                          std::string_view body = {}) {
  std::string response = "HTTP/1.1 " + std::to_string(status) + " " +
      std::string(reason) + "\r\n"
      "Cache-Control: no-store\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Access-Control-Allow-Methods: GET, OPTIONS\r\n"
      "Access-Control-Allow-Headers: Content-Type, Cache-Control, Pragma, Accept, X-Requested-With\r\n"
      "Access-Control-Allow-Private-Network: true\r\n"
      "X-Content-Type-Options: nosniff\r\n"
      "Connection: close\r\n";
  if (status == 200)
    response += "Content-Type: application/json; charset=utf-8\r\n";
  response += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
  response.append(body);
  return response;
}

bool send_all(int fd, std::string_view response) {
  std::size_t sent = 0;
  while (sent < response.size()) {
    // A cancelled Store fetch may close before this write. Prevent SIGPIPE
    // from terminating ShellUI; a failed send drops the one-shot response.
    const ssize_t count = send(fd, response.data() + sent,
                               response.size() - sent, MSG_NOSIGNAL);
    if (count > 0) sent += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else return false;
  }
  return true;
}

} // namespace

StoreSearchLoopbackListener::~StoreSearchLoopbackListener() { stop(); }

bool StoreSearchLoopbackListener::start(StoreSearchMailbox &mailbox,
                                       std::string_view nonce,
                                       std::uint64_t now_ms,
                                       std::uint16_t port) {
  if (active() || !now_ms || !mailbox.has_pending() || nonce.size() != 32)
    return false;
  for (unsigned char ch : nonce)
    if (!lower_hex(ch)) return false;
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return false;
  int opt = 1;
  (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  sockaddr_in address{};
#if defined(PS5)
  address.sin_len = sizeof(address);
#endif
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
      listen(fd, 1) != 0) {
    (void)close(fd);
    return false;
  }
  const int flags = fcntl(fd, F_GETFL, 0);
  if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) {
    (void)close(fd);
    return false;
  }
  socklen_t size = sizeof(address);
  if (getsockname(fd, reinterpret_cast<sockaddr *>(&address), &size) != 0) {
    (void)close(fd);
    return false;
  }
  fd_ = fd;
  mailbox_ = &mailbox;
  std::memcpy(nonce_, nonce.data(), 32);
  nonce_[32] = 0;
  started_ms_ = now_ms;
  port_ = ntohs(address.sin_port);
  connections_ = 0;
  preflights_ = 0;
  rejected_ = 0;
  last_reject_reason_ = StoreSearchLoopbackRejectReason::none;
  return true;
}

std::string StoreSearchLoopbackListener::response_for(
    std::string_view request, bool &served, bool &preflight) {
  served = false;
  preflight = false;
  last_reject_reason_ = StoreSearchLoopbackRejectReason::none;
  if (request.size() > max_request || request.find('\0') != request.npos ||
      request.find("\r\n\r\n") == request.npos) {
    last_reject_reason_ = StoreSearchLoopbackRejectReason::oversized_or_invalid;
    return http_response(400, "Bad Request");
  }
  const std::string path = "/kfc-search-mailbox/v1/" + std::string(nonce_);
  const std::size_t line_end = request.find("\r\n");
  if (line_end == request.npos) {
    last_reject_reason_ = StoreSearchLoopbackRejectReason::unexpected_request_line;
    return http_response(400, "Bad Request");
  }
  const std::string_view line = request.substr(0, line_end);
  const std::size_t first_space = line.find(' ');
  const std::size_t last_space = line.rfind(' ');
  if (first_space == line.npos || last_space == first_space ||
      last_space + 1 >= line.size()) {
    last_reject_reason_ = StoreSearchLoopbackRejectReason::unexpected_request_line;
    return http_response(400, "Bad Request");
  }
  const std::string_view method = line.substr(0, first_space);
  const std::string_view target = line.substr(
      first_space + 1, last_space - first_space - 1);
  const std::string_view version = line.substr(last_space + 1);
  const bool known_method = method == "GET" || method == "OPTIONS";
  const bool known_version = version == "HTTP/1.0" || version == "HTTP/1.1";
  constexpr std::string_view mailbox_path_prefix =
      "/kfc-search-mailbox/v1/";
  const std::string absolute_prefix = "http://127.0.0.1:" +
      std::to_string(port_);
  const std::string absolute = absolute_prefix + path;
  const bool target_match = expected_target(target, path) ||
      expected_target(target, absolute);
  const bool is_get = known_method && known_version && target_match &&
      method == "GET";
  const bool is_options = known_method && known_version && target_match &&
      method == "OPTIONS";
  if (!is_get && !is_options) {
    if (!known_method && target_match && known_version) {
      last_reject_reason_ =
          StoreSearchLoopbackRejectReason::unsupported_request_method;
    } else if (known_method && target_match && !known_version) {
      last_reject_reason_ =
          StoreSearchLoopbackRejectReason::unsupported_request_version;
    } else if (known_method && known_version &&
               target.size() > path.size() &&
               target.substr(0, path.size()) == path) {
      last_reject_reason_ =
          StoreSearchLoopbackRejectReason::unexpected_request_suffix;
    } else if (known_method && known_version &&
               target.size() > absolute.size() &&
               target.substr(0, absolute.size()) == absolute) {
      last_reject_reason_ =
          StoreSearchLoopbackRejectReason::unexpected_request_suffix;
    } else if (known_method && known_version &&
               target.find(mailbox_path_prefix) != target.npos) {
      const bool origin_form =
          target.substr(0, mailbox_path_prefix.size()) ==
              mailbox_path_prefix;
      const bool absolute_form =
          target.substr(0, absolute_prefix.size() +
                           mailbox_path_prefix.size()) ==
              absolute_prefix + std::string(mailbox_path_prefix);
      if (!origin_form && !absolute_form) {
        last_reject_reason_ =
            StoreSearchLoopbackRejectReason::unexpected_request_form;
        return http_response(404, "Not Found");
      }
      const std::size_t nonce_pos = (origin_form ? 0 :
          absolute_prefix.size()) + mailbox_path_prefix.size();
      const bool same_base =
          target.size() >= nonce_pos + 32 &&
          target.substr(nonce_pos, 24) == std::string_view(nonce_, 24);
      last_reject_reason_ = same_base ?
          StoreSearchLoopbackRejectReason::wrong_request_sequence :
          StoreSearchLoopbackRejectReason::wrong_request_nonce;
    } else {
      last_reject_reason_ =
          StoreSearchLoopbackRejectReason::unexpected_request_form;
    }
    return http_response(404, "Not Found");
  }
  const std::string expected_host = "127.0.0.1:" + std::to_string(port_);
  const std::size_t header_end = request.find("\r\n\r\n", line_end);
  bool host_seen = false;
  for (std::size_t pos = line_end + 2; pos < header_end;) {
    const std::size_t end = request.find("\r\n", pos);
    if (end == request.npos || end > header_end) {
      last_reject_reason_ = StoreSearchLoopbackRejectReason::invalid_header;
      return http_response(400, "Bad Request");
    }
    const std::string_view header = request.substr(pos, end - pos);
    const std::size_t colon = header.find(':');
    if (colon == header.npos) {
      last_reject_reason_ = StoreSearchLoopbackRejectReason::invalid_header;
      return http_response(400, "Bad Request");
    }
    if (ascii_equal_ci(header.substr(0, colon), "host")) {
      if (host_seen) {
        last_reject_reason_ = StoreSearchLoopbackRejectReason::invalid_host;
        return http_response(400, "Bad Request");
      }
      const std::string_view value = trim_http_space(header.substr(colon + 1));
      if (value != expected_host && value != "127.0.0.1") {
        last_reject_reason_ = StoreSearchLoopbackRejectReason::invalid_host;
        return http_response(400, "Bad Request");
      }
      host_seen = true;
    }
    pos = end + 2;
  }
  if (!host_seen) {
    last_reject_reason_ = StoreSearchLoopbackRejectReason::invalid_host;
    return http_response(400, "Bad Request");
  }
  if (is_options) {
    preflight = true;
    return http_response(204, "No Content");
  }
  if (!mailbox_) return http_response(503, "Unavailable");
  auto body = mailbox_->take_json(nonce_);
  if (!body) return http_response(204, "No Content");
  std::string response = http_response(200, "OK", *body);
  StoreSearchMailbox::clear_response(*body);
  served = true;
  return response;
}

StoreSearchLoopbackResult StoreSearchLoopbackListener::poll_once(
    std::uint64_t now_ms) {
  if (!active()) return StoreSearchLoopbackResult::disabled;
  if (!now_ms || now_ms < started_ms_ ||
      now_ms - started_ms_ > max_lifetime_ms) {
    stop();
    return StoreSearchLoopbackResult::expired;
  }
  pollfd ready{};
  ready.fd = fd_;
  ready.events = POLLIN;
  const int polled = poll(&ready, 1, 0);
  if (polled == 0) return StoreSearchLoopbackResult::waiting;
  if (polled < 0 || !(ready.revents & POLLIN)) {
    stop();
    return StoreSearchLoopbackResult::io_error;
  }
  sockaddr_in peer{};
  socklen_t peer_size = sizeof(peer);
  const int client = accept(fd_, reinterpret_cast<sockaddr *>(&peer),
                            &peer_size);
  if (client < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
      return StoreSearchLoopbackResult::waiting;
    stop();
    return StoreSearchLoopbackResult::io_error;
  }
  ++connections_;
  const timeval timeout{0, 200000};
  (void)setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  (void)setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
  std::string request;
  request.reserve(512);
  char buffer[512];
  bool complete = false;
  const bool peer_is_loopback = peer.sin_family == AF_INET &&
      ntohl(peer.sin_addr.s_addr) == INADDR_LOOPBACK;
  if (peer_is_loopback) {
    while (request.size() <= max_request) {
      const ssize_t received = recv(client, buffer, sizeof(buffer), 0);
      if (received > 0) {
        request.append(buffer, static_cast<std::size_t>(received));
        if (request.find("\r\n\r\n") != request.npos) {
          complete = true;
          break;
        }
      } else if (received < 0 && errno == EINTR) continue;
      else break;
    }
  }
  bool served = false, preflight = false;
  std::string response;
  if (complete) response = response_for(request, served, preflight);
  else {
    last_reject_reason_ = peer_is_loopback ?
        StoreSearchLoopbackRejectReason::incomplete_headers :
        StoreSearchLoopbackRejectReason::non_loopback_peer;
    response = http_response(400, "Bad Request");
  }
  const bool sent = send_all(client, response);
  StoreSearchMailbox::clear_response(response);
  (void)close(client);
  if (served) {
    stop();
    return sent ? StoreSearchLoopbackResult::served :
                  StoreSearchLoopbackResult::io_error;
  }
  if (preflight) {
    if (++preflights_ >= max_preflights) stop();
    return StoreSearchLoopbackResult::preflight;
  }
  if (++rejected_ >= max_rejected) {
    stop();
    return StoreSearchLoopbackResult::io_error;
  }
  return StoreSearchLoopbackResult::rejected;
}

void StoreSearchLoopbackListener::stop() {
  if (fd_ >= 0) (void)close(fd_);
  fd_ = -1;
  if (mailbox_) mailbox_->disarm();
  mailbox_ = nullptr;
  scrub(nonce_, sizeof(nonce_));
  started_ms_ = 0;
  port_ = 0;
  connections_ = 0;
  preflights_ = 0;
  rejected_ = 0;
}

} // namespace homebrew_tab
