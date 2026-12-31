// SPDX-License-Identifier: GPL-3.0-or-later
#include "store_live_visual_loopback.hpp"

#include "onion_cjson.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <set>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace homebrew_tab {
namespace {

constexpr std::size_t max_request = 4096;
constexpr std::size_t max_query_suffix = 128;
constexpr auto max_client_work = std::chrono::milliseconds(350);
constexpr int public_feed_backlog = 16;
constexpr unsigned public_burst_limit = 4;
constexpr auto public_burst_budget = std::chrono::milliseconds(100);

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
  // The Store fetch layer can append a cache-busting suffix. Ignore only a
  // small, unambiguous ASCII query rather than accepting an arbitrary URL.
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
                          std::string_view body = {},
                          std::string_view etag = {}) {
  std::string response = "HTTP/1.1 " + std::to_string(status) + " " +
      std::string(reason) + "\r\n"
      "Cache-Control: no-store\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Access-Control-Allow-Methods: GET, OPTIONS\r\n"
      "Access-Control-Allow-Headers: Accept, Cache-Control, Content-Type, If-None-Match, Pragma, X-Requested-With\r\n"
      "Access-Control-Expose-Headers: ETag\r\n"
      "Access-Control-Allow-Private-Network: true\r\n"
      "X-Content-Type-Options: nosniff\r\n"
      "Connection: close\r\n";
  if (status == 200)
    response += "Content-Type: application/json; charset=utf-8\r\n";
  if (!etag.empty()) response += "ETag: " + std::string(etag) + "\r\n";
  response += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
  response.append(body);
  return response;
}

std::string form_status_json(const StoreLoginFormStatus &status,
                             std::string_view account_state_json,
                             std::string_view install_arm_json,
                             std::string_view queue_state_json) {
  const char *phase = "idle";
  switch (status.phase) {
    case StoreLoginFormPhase::idle: break;
    case StoreLoginFormPhase::editing: phase = "editing"; break;
    case StoreLoginFormPhase::submitting: phase = "submitting"; break;
    case StoreLoginFormPhase::error: phase = "error"; break;
    case StoreLoginFormPhase::complete: phase = "complete"; break;
  }
  const char *message = "";
  switch (status.message) {
    case StoreLoginFormMessage::none: break;
    case StoreLoginFormMessage::username_ready: message = "Username entered."; break;
    case StoreLoginFormMessage::password_ready: message = "Password entered."; break;
    case StoreLoginFormMessage::confirm_ready: message = "Confirmation entered."; break;
    case StoreLoginFormMessage::entry_cancelled: message = "Entry cancelled."; break;
    case StoreLoginFormMessage::username_required: message = "Enter a username."; break;
    case StoreLoginFormMessage::username_invalid: message = "Enter a valid username."; break;
    case StoreLoginFormMessage::password_required: message = "Enter a password."; break;
    case StoreLoginFormMessage::password_too_short: message = "Use at least 12 password characters."; break;
    case StoreLoginFormMessage::passwords_mismatch: message = "Passwords do not match."; break;
    case StoreLoginFormMessage::keyboard_unavailable: message = "PS5 keyboard unavailable. Try again."; break;
    case StoreLoginFormMessage::server_unavailable: message = "Cannot reach KFC Store. Try again."; break;
    case StoreLoginFormMessage::invalid_credentials: message = "Username or password is incorrect. Re-enter password to retry."; break;
    case StoreLoginFormMessage::username_taken: message = "Username is already in use."; break;
    case StoreLoginFormMessage::server_error: message = "KFC Store could not sign in. Try again."; break;
    case StoreLoginFormMessage::pairing_failed: message = "Console sign-in could not finish. Try again."; break;
    case StoreLoginFormMessage::signed_in: message = "Signed in."; break;
    case StoreLoginFormMessage::account_created: message = "Account created and signed in."; break;
  }
  return "{\"v\":1,\"revision\":" + std::to_string(status.revision) +
      ",\"mode\":\"" + (status.registering ? "register" : "sign_in") +
      "\",\"usernameEntered\":" +
      (status.username_entered ? "true" : "false") +
      ",\"passwordEntered\":" +
      (status.password_entered ? "true" : "false") +
      ",\"confirmEntered\":" +
      (status.confirm_entered ? "true" : "false") +
      ",\"signedOut\":" +
      (status.signed_out ? "true" : "false") +
      ",\"phase\":\"" + phase + "\",\"message\":\"" + message +
      "\",\"account\":" + std::string(account_state_json) +
      ",\"installArm\":" + std::string(install_arm_json) +
      ",\"queue\":" + std::string(queue_state_json) + "}";
}

bool safe_public_account_json(std::string_view value) {
  constexpr std::string_view prefix = "{\"state\":\"";
  if (!value.starts_with(prefix) || value.size() > 96) return false;
  value.remove_prefix(prefix.size());
  constexpr std::string_view states[] = {
      "signed_out", "pending", "signed_in", "error"};
  bool matched = false;
  for (const auto state : states) {
    if (value.starts_with(state)) {
      value.remove_prefix(state.size());
      matched = true;
      break;
    }
  }
  if (!matched || !value.starts_with('"')) return false;
  value.remove_prefix(1);
  if (value == "}") return true;
  constexpr std::string_view id_key = ",\"consoleId\":\"";
  if (!value.starts_with(id_key)) return false;
  value.remove_prefix(id_key.size());
  if (value.size() != 38 || value.substr(36) != "\"}") return false;
  for (std::size_t i = 0; i < 36; ++i) {
    const char ch = value[i];
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (ch != '-') return false;
    } else if (!((ch >= '0' && ch <= '9') ||
                 (ch >= 'a' && ch <= 'f'))) return false;
  }
  return true;
}

unsigned object_fields(const cJSON *object) {
  unsigned count = 0;
  for (const cJSON *item = object ? object->child : nullptr;
       item; item = item->next) ++count;
  return count;
}

bool public_integer(const cJSON *value, double maximum) {
  return cJSON_IsNumber(value) && std::isfinite(value->valuedouble) &&
      value->valuedouble >= 0 && value->valuedouble <= maximum &&
      std::trunc(value->valuedouble) == value->valuedouble;
}

bool public_product_id(const char *id) {
  constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
  if (!id) return false;
  const std::string_view value(id);
  return value.size() == prefix.size() + 16 &&
      value.starts_with(prefix) &&
      std::all_of(value.begin() + prefix.size(), value.end(),
          [](char ch) { return (ch >= '0' && ch <= '9') ||
                                (ch >= 'A' && ch <= 'F'); });
}

bool safe_public_queue_json(std::string_view value) {
  if (value == "null") return true;
  if (value.size() > 16 * 1024 || value.size() < 2) return false;
  onion_cjson::Root root(value.data(), value.size());
  if (!root || !cJSON_IsObject(root.get()) ||
      object_fields(root.get()) != 5) return false;
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(root.get(), "version");
  const cJSON *online = cJSON_GetObjectItemCaseSensitive(root.get(), "online");
  const cJSON *truncated = cJSON_GetObjectItemCaseSensitive(root.get(), "truncated");
  const cJSON *unmapped = cJSON_GetObjectItemCaseSensitive(root.get(), "unmappedCount");
  const cJSON *items = cJSON_GetObjectItemCaseSensitive(root.get(), "items");
  if (!public_integer(version, 1) || version->valuedouble != 1 ||
      !cJSON_IsBool(online) || !cJSON_IsBool(truncated) ||
      !public_integer(unmapped, 1000) || !cJSON_IsArray(items) ||
      cJSON_GetArraySize(items) > 50) return false;
  constexpr std::string_view phases[] = {
      "queued", "downloading", "installing", "canceling", "submitted",
      "completed", "failed", "canceled"};
  for (const cJSON *item = items->child; item; item = item->next) {
    if (!cJSON_IsObject(item) || object_fields(item) != 6) return false;
    const cJSON *product = cJSON_GetObjectItemCaseSensitive(item, "productId");
    const cJSON *phase = cJSON_GetObjectItemCaseSensitive(item, "phase");
    const cJSON *bytes = cJSON_GetObjectItemCaseSensitive(item, "bytes");
    const cJSON *total = cJSON_GetObjectItemCaseSensitive(item, "total");
    const cJSON *progress = cJSON_GetObjectItemCaseSensitive(item, "progress");
    const cJSON *stalled = cJSON_GetObjectItemCaseSensitive(item, "stalled");
    if (!cJSON_IsString(product) || !public_product_id(product->valuestring) ||
        !cJSON_IsString(phase) || !phase->valuestring ||
        std::find(std::begin(phases), std::end(phases),
            std::string_view(phase->valuestring)) == std::end(phases) ||
        !public_integer(bytes, 9007199254740991.0) ||
        !public_integer(total, 9007199254740991.0) ||
        bytes->valuedouble > total->valuedouble ||
        !public_integer(progress, 100) || !cJSON_IsBool(stalled))
      return false;
  }
  return true;
}

bool safe_public_saved_json(std::string_view value) {
  if (value == "null") return true;
  if (value.size() > 16 * 1024 || value.size() < 2) return false;
  onion_cjson::Root root(value.data(), value.size());
  if (!root || !cJSON_IsObject(root.get()) ||
      object_fields(root.get()) != 2) return false;
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(root.get(), "version");
  const cJSON *items = cJSON_GetObjectItemCaseSensitive(root.get(), "items");
  if (!public_integer(version, 1) || version->valuedouble != 1 ||
      !cJSON_IsArray(items) || cJSON_GetArraySize(items) > 200) return false;
  std::set<std::string> unique;
  for (const cJSON *item = items->child; item; item = item->next)
    if (!cJSON_IsString(item) || !public_product_id(item->valuestring) ||
        !unique.insert(item->valuestring).second) return false;
  return true;
}

bool send_bounded(int fd, std::string_view response,
                  std::chrono::steady_clock::time_point deadline) {
  std::size_t sent = 0;
  while (sent < response.size()) {
    if (std::chrono::steady_clock::now() >= deadline)
      return false;
    // A cancelled Store fetch must never raise SIGPIPE in ShellUI.
    const ssize_t count = send(fd, response.data() + sent,
                               response.size() - sent, MSG_NOSIGNAL);
    if (count > 0) sent += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else return false;
  }
  return true;
}

} // namespace

StoreLiveVisualLoopbackListener::~StoreLiveVisualLoopbackListener() { stop(); }

bool StoreLiveVisualLoopbackListener::start(std::string_view nonce,
                                           std::uint16_t port,
                                           bool status_only,
                                           void (*checkpoint)(const char *),
                                           bool public_feed) {
  if (active() || nonce.size() != 32) return false;
  for (unsigned char ch : nonce)
    if (!lower_hex(ch)) return false;
  if (checkpoint) checkpoint("listener_socket_start");
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (checkpoint) checkpoint("listener_socket_done");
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
  if (checkpoint) checkpoint("listener_bind_start");
  // The runtime-family feed multiplexes public, account-arm, and install
  // status fetches. Keep their short startup burst queued while the single
  // ShellUI worker services each connection; other listeners keep backlog 1.
  const int backlog = public_feed ? public_feed_backlog : 1;
  if (bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
      listen(fd, backlog) != 0) {
    if (checkpoint) checkpoint("listener_bind_failed");
    (void)close(fd);
    return false;
  }
  if (checkpoint) checkpoint("listener_bind_done");
  if (checkpoint) checkpoint("listener_fcntl_start");
  const int flags = fcntl(fd, F_GETFL, 0);
  if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) {
    if (checkpoint) checkpoint("listener_fcntl_failed");
    (void)close(fd);
    return false;
  }
  if (checkpoint) checkpoint("listener_fcntl_done");
  if (checkpoint) checkpoint("listener_name_start");
  socklen_t size = sizeof(address);
  if (getsockname(fd, reinterpret_cast<sockaddr *>(&address), &size) != 0) {
    if (checkpoint) checkpoint("listener_name_failed");
    (void)close(fd);
    return false;
  }
  if (checkpoint) checkpoint("listener_name_done");
  fd_ = fd;
  std::memcpy(nonce_, nonce.data(), nonce.size());
  nonce_[32] = 0;
  port_ = ntohs(address.sin_port);
  status_only_ = status_only;
  public_feed_ = public_feed;
  last_reject_reason_ = 0;
  return true;
}

StoreVisualLoad StoreLiveVisualLoopbackListener::publish_validated(
    std::string_view body, std::string_view category_id,
    unsigned product_count, std::uint64_t fetched_ms) {
  // The caller first obtains a validated StoreResidentReply (KFCQP). No
  // executable script, bearer, ticket, or package selection is accepted here.
  auto raw = std::make_shared<const std::string>(body.data(), body.size());
  const StoreVisualLoad result = visual_.publish(
      body, category_id, product_count, fetched_ms);
  if (result != StoreVisualLoad::ready) {
    published_.reset();
    body_.reset();
    return result;
  }
  auto current = visual_.snapshot(fetched_ms);
  if (!current || current->bytes != raw->size()) {
    invalidate();
    return StoreVisualLoad::unsafe_shape;
  }
  if (!body_ || *body_ != *raw) ++revision_;
  if (revision_ == 0) ++revision_;
  body_ = std::move(raw);
  published_ = std::move(current);
  return StoreVisualLoad::ready;
}

void StoreLiveVisualLoopbackListener::invalidate() {
  visual_.invalidate();
  published_.reset();
  body_.reset();
}

void StoreLiveVisualLoopbackListener::set_install_status_json(
    std::string status) {
  // This is generated by the native coordinator, not an HTTP input. The
  // The bounded queue adds at most 64 synthetic IDs and positions only.
  if (status.size() <= 8192 && status.starts_with("{\"v\":1,\"state\":\""))
    install_status_json_ = std::move(status);
}

void StoreLiveVisualLoopbackListener::set_install_arm_json(std::string arm) {
  // The producer constructs this from the validated native bridge capability,
  // epoch, and synthetic product IDs. Never accept an arbitrary HTTP value.
  if (arm.empty()) {
    install_arm_json_ = "null";
    install_arm_available_ = false;
  } else if (arm.size() <= 65536 &&
             arm.starts_with("{\"v\":1,\"epochHex\":\"") &&
             arm.ends_with("]}")) {
    install_arm_json_ = std::move(arm);
  }
}

void StoreLiveVisualLoopbackListener::set_account_state_json(
    std::string status) {
  // Only ShellUI's parsed resident account is published here. The Store
  // receives state and public console ID, never a credential or token.
  if (safe_public_account_json(status))
    account_state_json_ = std::move(status);
}

void StoreLiveVisualLoopbackListener::set_queue_state_json(
    std::string status) {
  // Independently recheck the resident reader's public projection before it
  // enters the nonce-bound HTTP response. Unknown/private keys fail closed.
  if (safe_public_queue_json(status))
    queue_state_json_ = std::move(status);
  else
    queue_state_json_ = "null";
}

void StoreLiveVisualLoopbackListener::set_saved_state_json(
    std::string status) {
  if (safe_public_saved_json(status))
    saved_state_json_ = std::move(status);
  else
    saved_state_json_ = "null";
}

std::string StoreLiveVisualLoopbackListener::response_for(
    std::string_view request, std::uint64_t now_ms,
    StoreLiveVisualLoopbackResult &result) {
  result = StoreLiveVisualLoopbackResult::rejected;
  last_reject_reason_ = 0;
  if (request.size() < 4 || request.size() > max_request ||
      request.find('\0') != request.npos ||
      request.find("\r\n\r\n") != request.size() - 4) {
    last_reject_reason_ = 3;
    return http_response(400, "Bad Request");
  }
  const std::size_t line_end = request.find("\r\n");
  if (line_end == request.npos) {
    last_reject_reason_ = 4;
    return http_response(400, "Bad Request");
  }
  const std::string_view line = request.substr(0, line_end);
  const std::size_t first_space = line.find(' ');
  const std::size_t last_space = line.rfind(' ');
  if (first_space == line.npos || last_space == first_space ||
      last_space + 1 >= line.size()) {
    last_reject_reason_ = 4;
    return http_response(400, "Bad Request");
  }
  const std::string_view method = line.substr(0, first_space);
  const std::string_view target = line.substr(
      first_space + 1, last_space - first_space - 1);
  const std::string_view version = line.substr(last_space + 1);
  const std::string path = "/kfc-store-visual/v1/" + std::string(nonce_);
  const std::string account_path = "/kfc-store-account/v1/" +
      std::string(nonce_);
  const std::string public_path = "/kfc-store-public/v1/" +
      std::string(nonce_);
  const std::string install_path = "/kfc-store-install/v1/" +
      std::string(nonce_);
  const std::string origin = "http://127.0.0.1:" +
      std::to_string(port_);
  const std::string absolute = origin + path;
  const std::string account_absolute = origin + account_path;
  const std::string public_absolute = origin + public_path;
  const std::string install_absolute = origin + install_path;
  const bool account_request = expected_target(target, account_path) ||
      expected_target(target, account_absolute);
  const bool public_request = public_feed_ &&
      (expected_target(target, public_path) ||
       expected_target(target, public_absolute));
  const bool install_request = expected_target(target, install_path) ||
      expected_target(target, install_absolute);
  if ((method != "GET" && method != "OPTIONS") ||
      (version != "HTTP/1.0" && version != "HTTP/1.1") ||
      (status_only_ && !account_request && !install_request &&
       !public_request) ||
      (!account_request && !install_request && !public_request &&
       !expected_target(target, path) &&
       !expected_target(target, absolute))) {
    last_reject_reason_ = 5;
    return http_response(404, "Not Found");
  }
  const std::string expected_host = "127.0.0.1:" + std::to_string(port_);
  const std::size_t header_end = request.size() - 4;
  bool host_seen = false, etag_seen = false;
  std::string_view previous_etag;
  for (std::size_t pos = line_end + 2; pos < header_end;) {
    const std::size_t end = request.find("\r\n", pos);
    if (end == request.npos || end > header_end) {
      last_reject_reason_ = 6;
      return http_response(400, "Bad Request");
    }
    const std::string_view header = request.substr(pos, end - pos);
    const std::size_t colon = header.find(':');
    if (colon == header.npos || colon == 0) {
      last_reject_reason_ = 6;
      return http_response(400, "Bad Request");
    }
    const std::string_view name = header.substr(0, colon);
    const std::string_view value = trim_http_space(header.substr(colon + 1));
    if (ascii_equal_ci(name, "host")) {
      if (host_seen || (value != expected_host && value != "127.0.0.1")) {
        last_reject_reason_ = 7;
        return http_response(400, "Bad Request");
      }
      host_seen = true;
    } else if (ascii_equal_ci(name, "if-none-match")) {
      if (etag_seen || value.size() > 64) {
        last_reject_reason_ = 6;
        return http_response(400, "Bad Request");
      }
      etag_seen = true;
      previous_etag = value;
    } else if (ascii_equal_ci(name, "transfer-encoding") ||
               (ascii_equal_ci(name, "content-length") && value != "0")) {
      last_reject_reason_ = 8;
      return http_response(400, "Bad Request");
    }
    pos = end + 2;
  }
  if (!host_seen) {
    last_reject_reason_ = 7;
    return http_response(400, "Bad Request");
  }
  if (method == "OPTIONS") {
    result = StoreLiveVisualLoopbackResult::preflight;
    return http_response(204, "No Content");
  }
  if (public_request) {
    result = StoreLiveVisualLoopbackResult::served;
    return http_response(200, "OK", "{\"v\":1,\"account\":" +
        account_state_json_ + ",\"queue\":" + queue_state_json_ +
        ",\"saved\":" + saved_state_json_ + "}");
  }
  if (account_request) {
    // This endpoint contains only bounded booleans and fixed diagnostic copy.
    // It is independent of the visual lease so login remains usable during a
    // temporary catalog outage. The nonce is never a credential.
    result = StoreLiveVisualLoopbackResult::served;
    return http_response(200, "OK",
                         form_status_json(form_status_, account_state_json_,
                             install_arm_available_ ? install_arm_json_ :
                                 "null", queue_state_json_));
  }
  if (install_request) {
    result = StoreLiveVisualLoopbackResult::served;
    return http_response(200, "OK", install_status_json_);
  }
  const auto current = visual_.snapshot(now_ms);
  if (!current || current != published_ || !body_ ||
      current->bytes != body_->size()) {
    result = StoreLiveVisualLoopbackResult::unavailable;
    return http_response(503, "Service Unavailable");
  }
  const std::string etag = "W/\"" + std::to_string(revision_) + "\"";
  if (etag_seen && previous_etag == etag) {
    result = StoreLiveVisualLoopbackResult::unchanged;
    return http_response(304, "Not Modified", {}, etag);
  }
  result = StoreLiveVisualLoopbackResult::served;
  return http_response(200, "OK", *body_, etag);
}

bool StoreLiveVisualLoopbackListener::has_pending_client() const {
  if (!active()) return false;
  pollfd ready{};
  ready.fd = fd_;
  ready.events = POLLIN;
  // Treat errors as pending so poll_once can close a broken listener. Never
  // let a failed readiness check serve a response with a previous scene gate.
  return poll(&ready, 1, 0) != 0;
}

StoreLiveVisualLoopbackResult StoreLiveVisualLoopbackListener::poll_once(
    std::uint64_t now_ms, unsigned max_work_ms) {
  if (!active()) return StoreLiveVisualLoopbackResult::disabled;
  pollfd ready{};
  ready.fd = fd_;
  ready.events = POLLIN;
  const int polled = poll(&ready, 1, 0);
  if (polled == 0) return StoreLiveVisualLoopbackResult::waiting;
  if (polled < 0 || !(ready.revents & POLLIN)) {
    stop();
    return StoreLiveVisualLoopbackResult::io_error;
  }
  sockaddr_in peer{};
  socklen_t peer_size = sizeof(peer);
  const int client = accept(fd_, reinterpret_cast<sockaddr *>(&peer),
                            &peer_size);
  if (client < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
      return StoreLiveVisualLoopbackResult::waiting;
    stop();
    return StoreLiveVisualLoopbackResult::io_error;
  }
  const auto start = std::chrono::steady_clock::now();
  const auto work_budget = std::min(max_client_work,
      std::chrono::milliseconds(std::max(1u, max_work_ms)));
  const auto deadline = start + work_budget;
  const auto socket_timeout_us = std::min<std::chrono::microseconds>(
      std::chrono::microseconds(100000), work_budget);
  const timeval timeout{static_cast<time_t>(socket_timeout_us.count() / 1000000),
                        static_cast<suseconds_t>(socket_timeout_us.count() % 1000000)};
  (void)setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  (void)setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
  const bool loopback_peer = peer.sin_family == AF_INET &&
      ntohl(peer.sin_addr.s_addr) == INADDR_LOOPBACK;
  std::string request;
  request.reserve(512);
  char buffer[512];
  bool complete = false;
  if (loopback_peer) {
    while (request.size() <= max_request &&
           std::chrono::steady_clock::now() < deadline) {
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
  StoreLiveVisualLoopbackResult result = StoreLiveVisualLoopbackResult::rejected;
  std::string response;
  if (complete) response = response_for(request, now_ms, result);
  else {
    last_reject_reason_ = loopback_peer ? 2 : 1;
    response = http_response(400, "Bad Request");
  }
  const bool sent = send_bounded(client, response, deadline);
  (void)close(client);
  return sent ? result : StoreLiveVisualLoopbackResult::io_error;
}

StoreLiveVisualLoopbackBatch StoreLiveVisualLoopbackListener::drain_public_burst(
    std::uint64_t now_ms) {
  StoreLiveVisualLoopbackBatch batch{};
  const auto deadline = std::chrono::steady_clock::now() + public_burst_budget;
  for (unsigned i = 0; i < public_burst_limit; ++i) {
    const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
        deadline - std::chrono::steady_clock::now()).count();
    if (remaining <= 0) break;
    const auto result = poll_once(now_ms, static_cast<unsigned>(remaining));
    if (result == StoreLiveVisualLoopbackResult::waiting ||
        result == StoreLiveVisualLoopbackResult::disabled ||
        result == StoreLiveVisualLoopbackResult::io_error) break;
    ++batch.processed;
    if (result == StoreLiveVisualLoopbackResult::served) ++batch.served;
    if (result == StoreLiveVisualLoopbackResult::rejected) ++batch.rejected;
  }
  return batch;
}

void StoreLiveVisualLoopbackListener::stop() {
  if (fd_ >= 0) (void)close(fd_);
  fd_ = -1;
  scrub(nonce_, sizeof(nonce_));
  port_ = 0;
  last_reject_reason_ = 0;
  install_arm_available_ = false;
  // Stopping the HTTP listener never changes the Store's live projection.
  published_.reset();
  body_.reset();
}

} // namespace homebrew_tab
