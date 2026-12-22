#pragma once

#include "../../../kfc-shop/native/src/server_origin.hpp"

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>

namespace homebrew_tab {
namespace public_origin_detail {

inline bool trusted_owner(const struct stat &info) {
  return info.st_uid == 0 || info.st_uid == geteuid();
}

inline bool private_ipv4(std::string_view host) {
  unsigned octets[4]{};
  for (unsigned part = 0; part < 4; ++part) {
    const std::size_t end = host.find('.');
    const std::string_view value = host.substr(0, end);
    if (value.empty() || value.size() > 3 ||
        (value.size() > 1 && value.front() == '0')) return false;
    unsigned number = 0;
    for (unsigned char ch : value) {
      if (ch < '0' || ch > '9') return false;
      number = number * 10 + (ch - '0');
    }
    if (number > 255) return false;
    octets[part] = number;
    if (part < 3) {
      if (end == std::string_view::npos) return false;
      host.remove_prefix(end + 1);
    } else if (end != std::string_view::npos) return false;
  }
  return octets[0] == 10 ||
      (octets[0] == 172 && octets[1] >= 16 && octets[1] <= 31) ||
      (octets[0] == 192 && octets[1] == 168) ||
      (octets[0] == 127);
}

} // namespace public_origin_detail

// A public binary has no built-in server address. Cleartext is limited to an
// explicitly configured private IPv4 host; a remote server must use HTTPS.
inline bool valid_public_store_origin(std::string_view value) {
  if (value.empty() || kfc::normalize_store_origin(value) != value)
    return false;
  if (value.starts_with("https://")) return true;
  if (!value.starts_with("http://")) return false;
  const std::string_view authority = value.substr(7);
  const std::size_t colon = authority.find(':');
  return public_origin_detail::private_ipv4(authority.substr(0, colon));
}

// ShellUI's view of the administrator's /data/kfcstore directory is
// /user/data/kfcstore. The helper continues to use its private
// /user/data/KfcStoreRuntime selection; ShellUI copies the validated origin
// there before installing any hook.
inline std::string read_public_store_origin(
    std::string_view directory = "/user/data/kfcstore") {
  if (directory.empty() || directory.front() != '/' ||
      directory.find('\0') != std::string_view::npos) return {};
  const std::string dir(directory);
  const int dir_fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0) return {};
  struct stat folder{};
  bool okay = fstat(dir_fd, &folder) == 0 && S_ISDIR(folder.st_mode) &&
      public_origin_detail::trusted_owner(folder) &&
      (folder.st_mode & 022) == 0;
  const int fd = okay ? openat(dir_fd, "server-origin.txt",
      O_RDONLY | O_NOFOLLOW) : -1;
  struct stat file{};
  okay = okay && fd >= 0 && fstat(fd, &file) == 0 &&
      S_ISREG(file.st_mode) && file.st_nlink == 1 &&
      public_origin_detail::trusted_owner(file) &&
      (file.st_mode & 022) == 0 && file.st_size > 0 &&
      file.st_size <= 256;
  std::string body;
  if (okay) {
    body.resize(static_cast<std::size_t>(file.st_size));
    std::size_t done = 0;
    while (done < body.size()) {
      const ssize_t count = read(fd, body.data() + done, body.size() - done);
      if (count > 0) done += static_cast<std::size_t>(count);
      else if (count < 0 && errno == EINTR) continue;
      else { okay = false; break; }
    }
    struct stat after{}, named{};
    okay = okay && fstat(fd, &after) == 0 &&
        fstatat(dir_fd, "server-origin.txt", &named,
                AT_SYMLINK_NOFOLLOW) == 0 &&
        after.st_dev == file.st_dev && after.st_ino == file.st_ino &&
        after.st_size == file.st_size &&
        named.st_dev == file.st_dev && named.st_ino == file.st_ino &&
        named.st_size == file.st_size &&
        (named.st_mode & 022) == 0;
  }
  if (fd >= 0) (void)close(fd);
  (void)close(dir_fd);
  if (!okay) return {};
  if (!body.empty() && body.back() == '\n') body.pop_back();
  if (!body.empty() && body.back() == '\r') body.pop_back();
  return valid_public_store_origin(body) ? body : std::string{};
}

} // namespace homebrew_tab
