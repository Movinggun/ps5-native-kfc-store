#include "store_native_login_adapters.hpp"
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#include "store_public_origin.hpp"
#endif

#include "cJSON.hpp"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace homebrew_tab {
namespace {

#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
constexpr std::string_view lan_origin = "http://127.0.0.1:4178";
#endif

template <class Char> void scrub(Char *data, std::size_t size) noexcept {
  volatile Char *bytes = data;
  for (std::size_t i = 0; i < size; ++i) bytes[i] = 0;
}

bool scoped_token(std::string_view token) {
  if (token.size() != 48 || !token.starts_with("kfcs_")) return false;
  for (unsigned char ch : token.substr(5))
    if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
          (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return false;
  return true;
}

bool broad_token(std::string_view token) {
  if (token.size() != 43) return false;
  for (unsigned char ch : token)
    if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
          (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return false;
  return true;
}

std::string utf8_from_utf16(const std::array<std::uint16_t, 256> &input) {
  std::string out;
  out.reserve(256);
  for (std::size_t i = 0; i < input.size() && input[i] != 0; ++i) {
    std::uint32_t point = input[i];
    if (point >= 0xd800 && point <= 0xdbff && i + 1 < input.size() &&
        input[i + 1] >= 0xdc00 && input[i + 1] <= 0xdfff) {
      point = 0x10000 + ((point - 0xd800) << 10) +
              (input[++i] - 0xdc00);
    } else if (point >= 0xd800 && point <= 0xdfff) {
      point = '?';
    }
    if (point < 0x80) out.push_back(static_cast<char>(point));
    else if (point < 0x800) {
      out.push_back(static_cast<char>(0xc0 | (point >> 6)));
      out.push_back(static_cast<char>(0x80 | (point & 0x3f)));
    } else if (point < 0x10000) {
      out.push_back(static_cast<char>(0xe0 | (point >> 12)));
      out.push_back(static_cast<char>(0x80 | ((point >> 6) & 0x3f)));
      out.push_back(static_cast<char>(0x80 | (point & 0x3f)));
    } else {
      out.push_back(static_cast<char>(0xf0 | (point >> 18)));
      out.push_back(static_cast<char>(0x80 | ((point >> 12) & 0x3f)));
      out.push_back(static_cast<char>(0x80 | ((point >> 6) & 0x3f)));
      out.push_back(static_cast<char>(0x80 | (point & 0x3f)));
    }
  }
  return out;
}

bool write_all(int fd, const char *bytes, std::size_t size) {
  while (size) {
    const ssize_t n = write(fd, bytes, size);
    if (n < 0 && errno == EINTR) continue;
    if (n <= 0) return false;
    bytes += n;
    size -= static_cast<std::size_t>(n);
  }
  return true;
}

bool selected_origin_matches(std::string_view directory,
                              std::string_view origin) {
  const std::string path = std::string(directory) + "/server-origin.txt";
  const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat info{};
  bool okay = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
              info.st_size > 0 && info.st_size <= 256;
  char buffer[257]{};
  std::size_t done = 0;
  if (okay) {
    while (done < static_cast<std::size_t>(info.st_size)) {
      const ssize_t n = read(fd, buffer + done,
                             static_cast<std::size_t>(info.st_size) - done);
      if (n < 0 && errno == EINTR) continue;
      if (n <= 0) { okay = false; break; }
      done += static_cast<std::size_t>(n);
    }
  }
  (void)close(fd);
  if (!okay) return false;
  while (done && (buffer[done - 1] == '\n' || buffer[done - 1] == '\r'))
    --done;
  return std::string_view(buffer, done) == origin;
}

bool owned_by_root_or_self(const struct stat &info) {
  return info.st_uid == 0 || info.st_uid == geteuid();
}

struct LegacyEntry {
  int fd = -1;
  struct stat info{};
  std::string body;
  ~LegacyEntry() {
    if (fd >= 0) (void)close(fd);
    if (!body.empty()) scrub(body.data(), body.size());
  }
  LegacyEntry() = default;
  LegacyEntry(const LegacyEntry &) = delete;
  LegacyEntry &operator=(const LegacyEntry &) = delete;
};

bool read_legacy_entry(int directory_fd, const char *name,
                       std::size_t maximum, bool private_file,
                       bool optional, LegacyEntry &entry) {
  entry.fd = openat(directory_fd, name, O_RDONLY | O_NOFOLLOW);
  if (entry.fd < 0) return optional && errno == ENOENT;
  if (fstat(entry.fd, &entry.info) != 0 ||
      !S_ISREG(entry.info.st_mode) || entry.info.st_nlink != 1 ||
      !owned_by_root_or_self(entry.info) || entry.info.st_size <= 0 ||
      static_cast<std::size_t>(entry.info.st_size) > maximum ||
      (!private_file && (entry.info.st_mode & 022) != 0) ||
      (private_file && (entry.info.st_mode & 077) != 0)) return false;
  entry.body.resize(static_cast<std::size_t>(entry.info.st_size));
  std::size_t done = 0;
  while (done < entry.body.size()) {
    const ssize_t n = read(entry.fd, entry.body.data() + done,
                           entry.body.size() - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else return false;
  }
  return true;
}

bool same_legacy_entry(int directory_fd, const char *name,
                       const LegacyEntry &entry) {
  if (entry.fd < 0) {
    struct stat absent{};
    return fstatat(directory_fd, name, &absent,
                   AT_SYMLINK_NOFOLLOW) != 0 && errno == ENOENT;
  }
  struct stat current{};
  return fstatat(directory_fd, name, &current,
                 AT_SYMLINK_NOFOLLOW) == 0 &&
         S_ISREG(current.st_mode) &&
         current.st_dev == entry.info.st_dev &&
         current.st_ino == entry.info.st_ino &&
         current.st_size == entry.info.st_size &&
         (current.st_mode & 07777) == (entry.info.st_mode & 07777) &&
         owned_by_root_or_self(current);
}

bool valid_legacy_pairing(std::string_view body, std::string_view origin,
                          std::string *out_token = nullptr) {
  const char *end = nullptr;
  cJSON *root = cJSON_ParseWithLengthOpts(body.data(), body.size(), &end, 0);
  if (!root) return false;
  bool valid = cJSON_IsObject(root) && end;
  if (valid) {
    while (end < body.data() + body.size() &&
           std::isspace(static_cast<unsigned char>(*end))) ++end;
    valid = end == body.data() + body.size();
  }
  const cJSON *version = nullptr, *saved_origin = nullptr, *token = nullptr;
  unsigned fields = 0;
  for (const cJSON *child = root->child; child; child = child->next) {
    ++fields;
    if (!child->string) { valid = false; continue; }
    if (std::strcmp(child->string, "version") == 0 && !version)
      version = child;
    else if (std::strcmp(child->string, "origin") == 0 && !saved_origin)
      saved_origin = child;
    else if (std::strcmp(child->string, "token") == 0 && !token)
      token = child;
    else valid = false;
  }
  valid = valid && fields == 3 && cJSON_IsNumber(version) &&
          version->valuedouble == 1.0 && cJSON_IsString(saved_origin) &&
          saved_origin->valuestring &&
          std::string_view(saved_origin->valuestring) == origin &&
          cJSON_IsString(token) && token->valuestring &&
          scoped_token(token->valuestring);
  if (valid && out_token) out_token->assign(token->valuestring);
  for (cJSON *child = root->child; child; child = child->next)
    if (child->string && std::strcmp(child->string, "token") == 0 &&
        cJSON_IsString(child) && child->valuestring)
      scrub(child->valuestring, std::strlen(child->valuestring));
  cJSON_Delete(root);
  return valid;
}

bool tighten_legacy_session_directory(const std::string &directory,
                                       std::string_view origin) {
  const int fd = open(directory.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat before{};
  bool valid = fstat(fd, &before) == 0 && S_ISDIR(before.st_mode) &&
               owned_by_root_or_self(before) &&
               (before.st_mode & 07777) == 0777;
  LegacyEntry selected, pairing;
  if (valid) valid = read_legacy_entry(fd, "server-origin.txt", 256,
                                       false, false, selected);
  if (valid) {
    std::size_t size = selected.body.size();
    while (size && (selected.body[size - 1] == '\r' ||
                    selected.body[size - 1] == '\n')) --size;
    valid = std::string_view(selected.body.data(), size) == origin;
  }
  if (valid) valid = read_legacy_entry(fd, "pairing.json", 1024,
                                       true, true, pairing);
  if (valid && pairing.fd >= 0)
    valid = valid_legacy_pairing(pairing.body, origin);
  struct stat path_before{};
  if (valid) valid = lstat(directory.c_str(), &path_before) == 0 &&
      S_ISDIR(path_before.st_mode) &&
      path_before.st_dev == before.st_dev &&
      path_before.st_ino == before.st_ino &&
      same_legacy_entry(fd, "server-origin.txt", selected) &&
      same_legacy_entry(fd, "pairing.json", pairing);
  if (valid) valid = fchmod(fd, 0700) == 0;
  struct stat after{}, path_after{};
  if (valid) valid = fstat(fd, &after) == 0 &&
      (after.st_mode & 07777) == 0700 &&
      lstat(directory.c_str(), &path_after) == 0 &&
      S_ISDIR(path_after.st_mode) &&
      path_after.st_dev == before.st_dev &&
      path_after.st_ino == before.st_ino &&
      same_legacy_entry(fd, "server-origin.txt", selected) &&
      same_legacy_entry(fd, "pairing.json", pairing);
  (void)close(fd);
  return valid;
}

} // namespace

NativeStoreLoginPrompt::NativeStoreLoginPrompt(StoreImePlatform &platform)
    : platform_(platform) {}

NativeStoreLoginPrompt::~NativeStoreLoginPrompt() { close_and_clear(); }

bool NativeStoreLoginPrompt::open(std::string_view title, bool password,
                                  std::uint32_t maximum) {
  close_and_clear();
  if (title.empty() || title.size() > 80 || maximum == 0 || maximum > 128)
    return false;
  std::u16string label;
  label.reserve(title.size());
  for (unsigned char ch : title) {
    if (ch < 0x20 || ch >= 0x7f) return false;
    label.push_back(static_cast<char16_t>(ch));
  }
  const bool opened = platform_.open(label, input_.data(), maximum, password);
  if (!opened) {
    scrub(input_.data(), input_.size());
    return false;
  }
  active_ = true;
  return true;
}

StorePromptResult NativeStoreLoginPrompt::poll() {
  if (!active_) return StorePromptResult::failed;
  const StorePromptResult result = platform_.poll();
  if (result == StorePromptResult::open) return result;
  active_ = false;
  accepted_ = result == StorePromptResult::accepted;
  if (!accepted_) scrub(input_.data(), input_.size());
  return result;
}

std::string NativeStoreLoginPrompt::take_text_and_clear() {
  if (!accepted_) return {};
  std::string text = utf8_from_utf16(input_);
  scrub(input_.data(), input_.size());
  accepted_ = false;
  return text;
}

void NativeStoreLoginPrompt::close_and_clear() {
  if (active_) platform_.close();
  active_ = false;
  accepted_ = false;
  scrub(input_.data(), input_.size());
}

BrokerStoreLoginTransport::BrokerStoreLoginTransport(
    kfc::store_broker::HttpClient &http, std::string_view configured_origin)
    : http_(http), configured_origin_(configured_origin) {}

bool BrokerStoreLoginTransport::approved_credential_origin(
    std::string_view origin) const {
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  // Public builds use the console-ID account flow. Never send a typed
  // username or password without a separately reviewed TLS trust policy.
  (void)origin;
  return false;
#else
  // The existing native client has no certificate pin, so HTTPS remains
  // disabled for credentials until its trust policy is explicitly upgraded.
  return configured_origin_ == lan_origin && origin == lan_origin;
#endif
}

StoreLoginHttpReply BrokerStoreLoginTransport::post(
    std::string_view url, std::string_view bearer, std::string_view json,
    std::size_t max_reply) {
  if (max_reply == 0 || max_reply > 8192 || json.size() > 4096 ||
      !approved_credential_origin(configured_origin_)) return {};
  const std::string login = configured_origin_ + "/api/auth/login";
  const std::string registration = configured_origin_ + "/api/auth/register";
  const std::string pair = configured_origin_ + "/api/store/pairings";
  const std::string logout = configured_origin_ + "/api/auth/logout";
  const std::string sign_out = configured_origin_ + "/api/store/signout";
  if (url == login || url == registration) {
    if (!bearer.empty() || json.empty()) return {};
  } else if (url == pair) {
    if (!broad_token(bearer) ||
        json != "{\"label\":\"PlayStation Store\"}") return {};
  } else if (url == logout) {
    if (!broad_token(bearer) || json != "{}") return {};
  } else if (url == sign_out) {
    if (!scoped_token(bearer) || json != "{}") return {};
  } else return {};
  auto reply = http_.request("POST", url, bearer, json, max_reply);
  if (!reply.reached || reply.body.size() > max_reply) {
    scrub(reply.body.data(), reply.body.size());
    reply.body.clear();
    return {};
  }
  return {reply.reached, reply.status, std::move(reply.body)};
}

bool write_private_scoped_pairing(std::string_view directory,
                                   std::string_view origin,
                                   std::string_view token) {
  if (directory.empty() || directory.size() > 1024 ||
      directory.front() != '/' || directory.back() == '/' ||
      directory.find("/../") != std::string_view::npos ||
      directory.find("/./") != std::string_view::npos ||
      !valid_native_login_origin(origin) || !scoped_token(token)) return false;
  const std::string dir(directory);
  if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) return false;
  struct stat info{};
  if (lstat(dir.c_str(), &info) != 0 || !S_ISDIR(info.st_mode) ||
      (info.st_mode & 077) != 0) return false;
  if (!selected_origin_matches(dir, origin)) return false;
  std::string record = "{\"version\":1,\"origin\":\"";
  record += origin;
  record += "\",\"token\":\"";
  record += token;
  record += "\"}";
  std::string temporary = dir + "/pairing.json.XXXXXX";
  const int fd = mkstemp(temporary.data());
  bool okay = fd >= 0;
  if (okay) okay = fchmod(fd, 0600) == 0 &&
                   write_all(fd, record.data(), record.size()) &&
                   fsync(fd) == 0;
  if (fd >= 0) okay = close(fd) == 0 && okay;
  if (okay) okay = rename(temporary.c_str(),
                           (dir + "/pairing.json").c_str()) == 0;
  if (!okay) (void)unlink(temporary.c_str());
  scrub(record.data(), record.size());
  record.clear();
  return okay;
}

bool ensure_native_store_origin(std::string_view directory,
                                std::string_view origin) {
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  if (!valid_public_store_origin(origin) || directory.empty() ||
#else
  if (origin != lan_origin || directory.empty() ||
#endif
      directory.size() > 1024 ||
      directory.front() != '/' || directory.back() == '/' ||
      directory.find("/../") != std::string_view::npos ||
      directory.find("/./") != std::string_view::npos) return false;
  const std::string dir(directory);
  if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) return false;
  struct stat info{};
  if (lstat(dir.c_str(), &info) != 0 || !S_ISDIR(info.st_mode))
    return false;
  if ((info.st_mode & 077) != 0) {
    if (!tighten_legacy_session_directory(dir, origin) ||
        lstat(dir.c_str(), &info) != 0 || !S_ISDIR(info.st_mode))
      return false;
  }
  if ((info.st_mode & 077) != 0) return false;
  if (selected_origin_matches(dir, origin)) return true;
  const std::string path = dir + "/server-origin.txt";
  if (lstat(path.c_str(), &info) == 0 || errno != ENOENT) return false;
  const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW,
                      0600);
  if (fd < 0) return errno == EEXIST && selected_origin_matches(dir, origin);
  const bool okay = fchmod(fd, 0600) == 0 &&
                    write_all(fd, origin.data(), origin.size()) &&
                    fsync(fd) == 0;
  const bool closed = close(fd) == 0;
  if (!okay || !closed) (void)unlink(path.c_str());
  return okay && closed;
}

PrivateStoreLoginVault::PrivateStoreLoginVault(StoreLoginHelperAdopter &adopter,
                                               std::string_view directory)
    : adopter_(adopter), directory_(directory) {}

bool PrivateStoreLoginVault::store_scoped_pairing(std::string_view origin,
                                                   std::string_view token) {
  if (!adopter_.can_adopt_now() ||
      !write_private_scoped_pairing(directory_, origin, token)) return false;
  const std::string path = directory_ + "/pairing.json";
  struct stat written{};
  if (lstat(path.c_str(), &written) != 0 || !S_ISREG(written.st_mode))
    return false;
  if (adopter_.adopt_saved_pairing()) return true;
  // A failed helper restart must not silently sign in on a later launch.
  // Remove only the exact file just written; leave a concurrent replacement.
  struct stat current{};
  if (lstat(path.c_str(), &current) == 0 && S_ISREG(current.st_mode) &&
      current.st_dev == written.st_dev && current.st_ino == written.st_ino)
    (void)unlink(path.c_str());
  return false;
}

bool PrivateStoreLoginVault::sign_out_scoped_pairing(
    std::string_view origin, StoreLoginTransport &transport) {
  if (!valid_native_login_origin(origin) ||
      !transport.approved_credential_origin(origin) ||
      directory_.empty() || directory_.front() != '/' ||
      directory_.size() > 1024 || !adopter_.can_adopt_now()) return false;
  const int dir_fd = open(directory_.c_str(), O_RDONLY | O_DIRECTORY |
                                                O_NOFOLLOW);
  if (dir_fd < 0) return false;
  struct stat dir_info{};
  const bool valid_dir = fstat(dir_fd, &dir_info) == 0 &&
      S_ISDIR(dir_info.st_mode) && (dir_info.st_mode & 077) == 0 &&
      owned_by_root_or_self(dir_info) &&
      selected_origin_matches(directory_, origin);
  LegacyEntry pairing;
  bool valid = valid_dir && read_legacy_entry(dir_fd, "pairing.json", 1024,
                                              true, false, pairing);
  std::string token;
  if (valid) valid = valid_legacy_pairing(pairing.body, origin, &token);
  if (!pairing.body.empty()) {
    scrub(pairing.body.data(), pairing.body.size());
    pairing.body.clear();
  }
  const bool stopped = valid && adopter_.stop_for_sign_out();
  valid = valid && stopped;
  if (valid) valid = same_legacy_entry(dir_fd, "pairing.json", pairing);
  if (valid) {
    const auto reply = transport.post(std::string(origin) +
        "/api/store/signout", token, "{}", 1024);
    valid = reply.reached && reply.status == 200;
  }
  if (valid) valid = unlinkat(dir_fd, "pairing.json", 0) == 0;
  (void)close(dir_fd);
  if (!token.empty()) scrub(token.data(), token.size());
  token.clear();
  if (valid) return adopter_.relaunch_after_sign_out();
  // On a failed remote revocation, the saved credential is still present.
  // Restore the helper so a failed sign-out does not strand Store browsing.
  if (stopped) (void)adopter_.adopt_saved_pairing();
  return false;
}

} // namespace homebrew_tab
