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

inline bool same_inode(const struct stat &left, const struct stat &right) {
  return left.st_dev == right.st_dev && left.st_ino == right.st_ino;
}

inline bool same_directory_path(const std::string &directory,
                                const struct stat &opened, mode_t unsafe) {
  struct stat named{};
  return lstat(directory.c_str(), &named) == 0 &&
      S_ISDIR(named.st_mode) && same_inode(opened, named) &&
      trusted_owner(named) && (named.st_mode & unsafe) == 0;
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
  // A missing first-run file is expected. Probe it with the same path-based
  // lstat used elsewhere in ShellUI before opening the full path. The checks
  // on the opened inode remain authoritative.
  struct stat observed{};
  const std::string path = dir + "/server-origin.txt";
  if (!okay || !public_origin_detail::same_directory_path(dir, folder, 022) ||
      lstat(path.c_str(), &observed) != 0) {
    (void)close(dir_fd);
    return {};
  }
  const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW);
  struct stat file{};
  okay = okay && fd >= 0 && fstat(fd, &file) == 0 &&
      S_ISREG(file.st_mode) && file.st_nlink == 1 &&
      public_origin_detail::same_inode(observed, file) &&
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
    struct stat after{}, named{}, folder_after{};
    okay = okay && fstat(fd, &after) == 0 &&
        lstat(path.c_str(), &named) == 0 &&
        fstat(dir_fd, &folder_after) == 0 &&
        public_origin_detail::same_inode(folder_after, folder) &&
        public_origin_detail::same_directory_path(dir, folder, 022) &&
        public_origin_detail::same_inode(after, file) &&
        after.st_size == file.st_size &&
        public_origin_detail::same_inode(named, file) &&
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

// Publish a first-run selection without replacing an existing origin. The
// exclusive create is supported by the full-path open used by the reader;
// a second writer or an unsafe existing entry fails closed.
enum class PublicStoreOriginWriteStage : unsigned {
  input_invalid,
  directory_create,
  directory_open,
  directory_stat,
  directory_unsafe,
  file_create,
  file_stat,
  file_unsafe,
  file_chmod,
  content_write,
  newline_write,
  file_sync,
  file_close,
  cleanup,
  verify,
  ready,
};

struct PublicStoreOriginWriteDiagnostic {
  PublicStoreOriginWriteStage stage = PublicStoreOriginWriteStage::input_invalid;
  int error = 0;
};

inline const char *public_store_origin_write_stage_name(
    PublicStoreOriginWriteStage stage) {
  switch (stage) {
  case PublicStoreOriginWriteStage::input_invalid: return "input_invalid";
  case PublicStoreOriginWriteStage::directory_create: return "directory_create";
  case PublicStoreOriginWriteStage::directory_open: return "directory_open";
  case PublicStoreOriginWriteStage::directory_stat: return "directory_stat";
  case PublicStoreOriginWriteStage::directory_unsafe: return "directory_unsafe";
  case PublicStoreOriginWriteStage::file_create: return "file_create";
  case PublicStoreOriginWriteStage::file_stat: return "file_stat";
  case PublicStoreOriginWriteStage::file_unsafe: return "file_unsafe";
  case PublicStoreOriginWriteStage::file_chmod: return "file_chmod";
  case PublicStoreOriginWriteStage::content_write: return "content_write";
  case PublicStoreOriginWriteStage::newline_write: return "newline_write";
  case PublicStoreOriginWriteStage::file_sync: return "file_sync";
  case PublicStoreOriginWriteStage::file_close: return "file_close";
  case PublicStoreOriginWriteStage::cleanup: return "cleanup";
  case PublicStoreOriginWriteStage::verify: return "verify";
  case PublicStoreOriginWriteStage::ready: return "ready";
  }
  return "unknown";
}

inline bool write_public_store_origin_if_absent(
    std::string_view origin,
    std::string_view directory = "/user/data/kfcstore",
    PublicStoreOriginWriteDiagnostic *diagnostic = nullptr) {
  const auto finish = [diagnostic](bool ready,
                                   PublicStoreOriginWriteStage stage,
                                   int error) {
    if (diagnostic) *diagnostic = {stage, error};
    return ready;
  };
  if (!valid_public_store_origin(origin) || directory.empty() ||
      directory.front() != '/' || directory.back() == '/' ||
      directory.find('\0') != std::string_view::npos)
    return finish(false, PublicStoreOriginWriteStage::input_invalid, 0);
  const std::string dir(directory);
  if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST)
    return finish(false, PublicStoreOriginWriteStage::directory_create, errno);
  const int dir_fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0)
    return finish(false, PublicStoreOriginWriteStage::directory_open, errno);
  struct stat folder{};
  if (fstat(dir_fd, &folder) != 0) {
    const int error = errno;
    (void)close(dir_fd);
    return finish(false, PublicStoreOriginWriteStage::directory_stat, error);
  }
  if (!S_ISDIR(folder.st_mode) ||
      !public_origin_detail::trusted_owner(folder) ||
      (folder.st_mode & 077) != 0 ||
      !public_origin_detail::same_directory_path(dir, folder, 077)) {
    (void)close(dir_fd);
    return finish(false, PublicStoreOriginWriteStage::directory_unsafe, 0);
  }
  const std::string path = dir + "/server-origin.txt";
  const int fd = open(path.c_str(),
                      O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (fd < 0) {
    const int error = errno;
    (void)close(dir_fd);
    return finish(false, PublicStoreOriginWriteStage::file_create, error);
  }
  bool okay = true;
  PublicStoreOriginWriteStage failed_stage =
      PublicStoreOriginWriteStage::ready;
  int failed_error = 0;
  const auto fail = [&](PublicStoreOriginWriteStage stage, int error) {
    if (okay) {
      okay = false;
      failed_stage = stage;
      failed_error = error;
    }
  };
  struct stat file{};
  bool file_identity_known = false;
  if (fstat(fd, &file) != 0)
    fail(PublicStoreOriginWriteStage::file_stat, errno);
  else file_identity_known = true;
  if (okay && (!S_ISREG(file.st_mode) || file.st_nlink != 1 ||
               !public_origin_detail::trusted_owner(file)))
    fail(PublicStoreOriginWriteStage::file_unsafe, 0);
  struct stat named{}, folder_after{};
  if (okay && (lstat(path.c_str(), &named) != 0 ||
               !public_origin_detail::same_inode(file, named)))
    fail(PublicStoreOriginWriteStage::file_unsafe, 0);
  if (okay && (fstat(dir_fd, &folder_after) != 0 ||
               !public_origin_detail::same_inode(folder_after, folder) ||
               !public_origin_detail::same_directory_path(dir, folder, 077)))
    fail(PublicStoreOriginWriteStage::directory_unsafe, 0);
  if (okay && fchmod(fd, 0600) != 0)
    fail(PublicStoreOriginWriteStage::file_chmod, errno);
  std::size_t written = 0;
  while (okay && written < origin.size()) {
    const ssize_t count = write(fd, origin.data() + written,
                                origin.size() - written);
    if (count > 0) written += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else fail(PublicStoreOriginWriteStage::content_write,
              count < 0 ? errno : 0);
  }
  if (okay) {
    const ssize_t count = write(fd, "\n", 1);
    if (count != 1)
      fail(PublicStoreOriginWriteStage::newline_write,
           count < 0 ? errno : 0);
  }
  if (okay && fsync(fd) != 0)
    fail(PublicStoreOriginWriteStage::file_sync, errno);
  if (okay && (fstat(dir_fd, &folder_after) != 0 ||
               !public_origin_detail::same_inode(folder_after, folder) ||
               !public_origin_detail::same_directory_path(dir, folder, 077)))
    fail(PublicStoreOriginWriteStage::directory_unsafe, 0);
  if (okay && (lstat(path.c_str(), &named) != 0 ||
               !public_origin_detail::same_inode(file, named)))
    fail(PublicStoreOriginWriteStage::file_unsafe, 0);
  if (close(fd) != 0)
    fail(PublicStoreOriginWriteStage::file_close, errno);
  (void)close(dir_fd);
  if (okay && read_public_store_origin(directory) != origin)
    fail(PublicStoreOriginWriteStage::verify, 0);
  if (!okay) {
    // Remove only the inode opened by this invocation. A competing process
    // replacing the path must not have its file removed by cleanup.
    struct stat named{};
    if (file_identity_known && lstat(path.c_str(), &named) == 0 &&
        named.st_dev == file.st_dev && named.st_ino == file.st_ino &&
        unlink(path.c_str()) != 0)
      return finish(false, PublicStoreOriginWriteStage::cleanup, errno);
    return finish(false, failed_stage, failed_error);
  }
  return finish(true, PublicStoreOriginWriteStage::ready, 0);
}

} // namespace homebrew_tab
