#pragma once

#include "../../../kfc-shop/native/src/server_origin.hpp"

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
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

// The PS5 keyboard is easier to use when a local server can be entered as an
// address alone. Keep the stored form canonical so the helper sees one origin.
inline std::string normalize_public_store_origin_input(std::string_view value) {
  while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
    value.remove_prefix(1);
  while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
    value.remove_suffix(1);
  std::string candidate(value);
  if (candidate.find("://") == std::string::npos) {
    const std::size_t colon = candidate.find(':');
    const std::string_view host(candidate.data(),
        colon == std::string::npos ? candidate.size() : colon);
    if (!public_origin_detail::private_ipv4(host)) return {};
    if (colon == std::string::npos) candidate += ":4178";
    candidate.insert(0, "http://");
  }
  candidate = kfc::normalize_store_origin(candidate);
  return valid_public_store_origin(candidate) ? candidate : std::string{};
}

// ShellUI's view of the administrator's /data/kfcstore directory is
// /user/data/kfcstore. The helper continues to use its private
// /user/data/KfcStoreRuntime selection; ShellUI copies the validated origin
// there before installing any hook.
inline std::string read_public_store_origin_file(
    std::string_view directory, const char *filename) {
  if (directory.empty() || directory.front() != '/' ||
      directory.find('\0') != std::string_view::npos ||
      !filename || (std::string_view(filename) != "server-origin.txt" &&
                    std::string_view(filename) != "server-origin.next"))
    return {};
  const std::string dir(directory);
  const int dir_fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0) return {};
  struct stat folder{};
  bool okay = fstat(dir_fd, &folder) == 0 && S_ISDIR(folder.st_mode) &&
      public_origin_detail::trusted_owner(folder) &&
      (folder.st_mode & 022) == 0;
  const int fd = okay ? openat(dir_fd, filename,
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
        fstatat(dir_fd, filename, &named,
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

inline std::string read_public_store_origin(
    std::string_view directory = "/user/data/kfcstore") {
  return read_public_store_origin_file(directory, "server-origin.txt");
}

inline std::string read_next_public_store_origin(
    std::string_view directory = "/user/data/kfcstore") {
  return read_public_store_origin_file(directory, "server-origin.next");
}

// Save only a checked origin in an owned, non-writable-by-others directory.
// A temporary file and rename keep readers from seeing partial input.
inline bool write_public_store_origin_file(std::string_view value,
    const char *filename,
    std::string_view directory = "/user/data/kfcstore",
    const char **failed_step = nullptr, int *failed_errno = nullptr) {
  const auto fail = [&](const char *step, int code) {
    if (failed_step) *failed_step = step;
    if (failed_errno) *failed_errno = code;
    return false;
  };
  if (!valid_public_store_origin(value) || !filename ||
      (std::string_view(filename) != "server-origin.txt" &&
       std::string_view(filename) != "server-origin.next") ||
      directory.empty() || directory.front() != '/' ||
      directory.find('\0') != std::string_view::npos)
    return fail("validate", EINVAL);
  const std::string dir(directory);
  if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST)
    return fail("mkdir", errno);
  const int dir_fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0) return fail("open-directory", errno);
  struct stat folder{}, old{};
  if (fstat(dir_fd, &folder) != 0) {
    const int code = errno;
    (void)close(dir_fd);
    return fail("stat-directory", code);
  }
  if (!S_ISDIR(folder.st_mode) ||
      !public_origin_detail::trusted_owner(folder) ||
      (folder.st_mode & 022) != 0) {
    (void)close(dir_fd);
    return fail("unsafe-directory", EPERM);
  }
  const std::string target = dir + "/" + filename;
  if (lstat(target.c_str(), &old) == 0) {
    if (!S_ISREG(old.st_mode) || old.st_nlink != 1 ||
        !public_origin_detail::trusted_owner(old) || (old.st_mode & 022) != 0) {
      (void)close(dir_fd);
      return fail("unsafe-existing-file", EPERM);
    }
  } else if (errno != ENOENT) {
    const int code = errno;
    (void)close(dir_fd);
    return fail("stat-existing-file", code);
  }
  std::string temporary = dir + "/server-origin.XXXXXX";
  const int fd = mkstemp(temporary.data());
  if (fd < 0) {
    const int code = errno;
    (void)close(dir_fd);
    return fail("create-temporary", code);
  }
  const char *step = nullptr;
  int code = 0;
  if (fchmod(fd, 0600) != 0) { step = "chmod-temporary"; code = errno; }
  std::size_t done = 0;
  while (!step && done < value.size()) {
    const ssize_t count = write(fd, value.data() + done, value.size() - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else { step = "write-temporary"; code = count < 0 ? errno : EIO; }
  }
  if (!step && fsync(fd) != 0) { step = "sync-temporary"; code = errno; }
  if (close(fd) != 0 && !step) { step = "close-temporary"; code = errno; }
  if (step) {
    (void)unlink(temporary.c_str());
    (void)close(dir_fd);
    return fail(step, code);
  }
  // rename() is used by the Store's existing on-console state writers. A
  // same-directory rename publishes the complete file in one step.
  if (rename(temporary.c_str(), target.c_str()) != 0) {
    const int rename_code = errno;
    (void)unlink(temporary.c_str());
    (void)close(dir_fd);
    return fail("rename-temporary", rename_code);
  }
  (void)close(dir_fd);
  if (read_public_store_origin_file(directory, filename) != value)
    return fail("read-back", EIO);
  return true;
}

inline bool write_public_store_origin(std::string_view value,
    const char **failed_step = nullptr, int *failed_errno = nullptr) {
  return write_public_store_origin_file(value, "server-origin.txt",
      "/user/data/kfcstore", failed_step, failed_errno);
}

inline bool stage_next_public_store_origin(std::string_view value) {
  return write_public_store_origin_file(value, "server-origin.next");
}

inline bool clear_next_public_store_origin(
    std::string_view directory = "/user/data/kfcstore") {
  if (directory.empty() || directory.front() != '/' ||
      directory.find('\0') != std::string_view::npos) return false;
  const std::string dir(directory);
  const int dir_fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0) return errno == ENOENT;
  struct stat folder{}, pending{};
  bool okay = fstat(dir_fd, &folder) == 0 && S_ISDIR(folder.st_mode) &&
      public_origin_detail::trusted_owner(folder) &&
      (folder.st_mode & 022) == 0;
  const std::string pending_path = dir + "/server-origin.next";
  if (okay && lstat(pending_path.c_str(), &pending) != 0) {
    okay = errno == ENOENT;
  } else if (okay) {
    okay = S_ISREG(pending.st_mode) && pending.st_nlink == 1 &&
        public_origin_detail::trusted_owner(pending) &&
        (pending.st_mode & 022) == 0 &&
        unlink(pending_path.c_str()) == 0;
  }
  (void)close(dir_fd);
  return okay;
}

} // namespace homebrew_tab
