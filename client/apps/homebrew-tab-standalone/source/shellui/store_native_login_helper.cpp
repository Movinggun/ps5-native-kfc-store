#include "store_native_login_helper.hpp"

#include "cJSON.hpp"

#include <chrono>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace homebrew_tab {
namespace {

enum class QueryResult { unavailable, ready, failed };

struct SocketGuard {
  StoreResidentIo &io;
  int fd;
  ~SocketGuard() { io.close_socket(fd); }
};

bool exchange_bytes(StoreResidentIo &io, int fd, void *buffer,
                    std::size_t size, bool send_data) {
  auto *data = static_cast<std::uint8_t *>(buffer);
  const auto began = std::chrono::steady_clock::now();
  while (size) {
    if (std::chrono::steady_clock::now() - began > std::chrono::seconds(5))
      return false;
    const int n = send_data ? io.send_bytes(fd, data, size) :
                              io.recv_bytes(fd, data, size);
    if (n <= 0 || static_cast<std::size_t>(n) > size) return false;
    data += n;
    size -= static_cast<std::size_t>(n);
  }
  return true;
}

QueryResult query(StoreResidentIo &io, char operation, std::string &body) {
  body.clear();
  const int fd = io.connect_loopback();
  if (fd < 0) return QueryResult::unavailable;
  SocketGuard guard{io, fd};
  char request[5] = {'K','F','C','Q',operation};
  std::uint8_t header[8]{};
  if (!exchange_bytes(io, fd, request, sizeof(request), true) ||
      !exchange_bytes(io, fd, header, sizeof(header), false) ||
      std::memcmp(header, "KFC2", 4) != 0) return QueryResult::failed;
  const std::uint32_t length =
      (static_cast<std::uint32_t>(header[4]) << 24) |
      (static_cast<std::uint32_t>(header[5]) << 16) |
      (static_cast<std::uint32_t>(header[6]) << 8) | header[7];
  if (length == 0 || length > 1024) return QueryResult::failed;
  body.assign(length, '\0');
  if (!exchange_bytes(io, fd, body.data(), length, false)) {
    body.clear();
    return QueryResult::failed;
  }
  return QueryResult::ready;
}

class Parsed {
public:
  explicit Parsed(std::string_view body) {
    if (body.empty() || body.find('\0') != std::string_view::npos) return;
    const char *end = nullptr;
    root_ = cJSON_ParseWithLengthOpts(body.data(), body.size(), &end, 0);
    if (!root_ || !cJSON_IsObject(root_) ||
        end != body.data() + body.size()) {
      cJSON_Delete(root_);
      root_ = nullptr;
    }
  }
  ~Parsed() { cJSON_Delete(root_); }
  Parsed(const Parsed &) = delete;
  Parsed &operator=(const Parsed &) = delete;
  const cJSON *root() const { return root_; }

private:
  cJSON *root_ = nullptr;
};

bool exact_stop_reply(std::string_view body) {
  Parsed parsed(body);
  const cJSON *root = parsed.root();
  return root && root->child && !root->child->next &&
         root->child->string &&
         std::strcmp(root->child->string, "stopping") == 0 &&
         cJSON_IsTrue(root->child);
}

bool safe_to_stop(std::string_view body) {
  Parsed parsed(body);
  const cJSON *root = parsed.root();
  if (!root) return false;
  unsigned fields = 0, state_fields = 0;
  const cJSON *state = nullptr;
  for (const cJSON *child = root->child; child; child = child->next) {
    ++fields;
    if (child->string && std::strcmp(child->string, "state") == 0) {
      ++state_fields;
      state = child;
    }
  }
  if (fields != 5 || state_fields != 1 || !cJSON_IsString(state) ||
      !state->valuestring) return false;
  const std::string_view value(state->valuestring);
  return value == "idle" || value == "completed" || value == "failed" ||
         value == "canceled" || value == "invalid_id" ||
         value == "not_signed_in" || value == "package_unavailable" ||
         value == "invalid_ticket" || value == "installer_unavailable" ||
         value == "installer_rejected";
}

} // namespace

NativeStoreLoginHelperAdopter::NativeStoreLoginHelperAdopter(
    StoreResidentIo &io, StoreLoginHelperRuntime &runtime)
    : io_(io), runtime_(runtime) {}

bool NativeStoreLoginHelperAdopter::can_adopt_now() {
  const StoreResidentAccount account = fetch_store_account_state(io_);
  if (account.result == StoreResidentResult::unavailable) return true;
  if (account.result != StoreResidentResult::ready) return false;
  std::string body;
  return query(io_, 'S', body) == QueryResult::ready && safe_to_stop(body);
}

bool NativeStoreLoginHelperAdopter::adopt_saved_pairing() {
  const StoreResidentAccount account = fetch_store_account_state(io_);
  if (account.result == StoreResidentResult::ready) {
    std::string status;
    if (query(io_, 'S', status) != QueryResult::ready ||
        !safe_to_stop(status)) return false;
    // Installation authority belongs to this helper instance. Clear it
    // before requesting a stop, including when the reply is lost.
    runtime_.before_helper_stop();
    std::string answer;
    if (query(io_, 'X', answer) != QueryResult::ready ||
        !exact_stop_reply(answer)) return false;
    bool stopped = false;
    for (int attempt = 0; attempt < 50; ++attempt) {
      runtime_.wait_100ms();
      if (fetch_store_account_state(io_).result ==
          StoreResidentResult::unavailable) {
        stopped = true;
        break;
      }
    }
    if (!stopped) return false;
  } else if (account.result != StoreResidentResult::unavailable) {
    return false;
  }
  if (!runtime_.launch_pinned(io_)) return false;
  const StoreResidentAccount refreshed = fetch_store_account_state(io_);
  return refreshed.result == StoreResidentResult::ready &&
         refreshed.state == StoreAccountState::signed_in;
}

bool NativeStoreLoginHelperAdopter::stop_for_sign_out() {
  const StoreResidentAccount account = fetch_store_account_state(io_);
  if (account.result != StoreResidentResult::ready ||
      account.state != StoreAccountState::signed_in) return false;
  std::string status;
  if (query(io_, 'S', status) != QueryResult::ready ||
      !safe_to_stop(status)) return false;
  runtime_.before_helper_stop();
  std::string answer;
  if (query(io_, 'X', answer) != QueryResult::ready ||
      !exact_stop_reply(answer)) return false;
  for (int attempt = 0; attempt < 50; ++attempt) {
    runtime_.wait_100ms();
    if (fetch_store_account_state(io_).result ==
        StoreResidentResult::unavailable) return true;
  }
  return false;
}

bool NativeStoreLoginHelperAdopter::relaunch_after_sign_out() {
  if (!runtime_.launch_pinned(io_)) return false;
  const StoreResidentAccount account = fetch_store_account_state(io_);
  return account.result == StoreResidentResult::ready &&
         account.state != StoreAccountState::signed_in;
}

} // namespace homebrew_tab
