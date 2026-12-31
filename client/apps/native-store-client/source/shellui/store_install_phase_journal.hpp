#pragma once

// Dispatcher-thread-only crash breadcrumb. The byte is an execution stage,
// never a product ID, account, ticket, or key. No call belongs on the Store
// ConsoleLog/UI thread. A completed rename leaves the last complete stage for
// inspection after an ordinary ShellUI crash.
#if defined(PS5) || defined(HBT_STORE_INSTALL_PHASE_JOURNAL_HOST_TEST)
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace homebrew_tab {

// Only a crash breadcrumb. Publishing a complete snapshot is useful to
// diagnostics, but forcing a disk flush for every Install stage can stall
// ShellUI while the console is writing a large package.
#if defined(PS5) || defined(HBT_STORE_INSTALL_PHASE_JOURNAL_HOST_TEST)
inline bool write_store_install_phase_atomic(unsigned phase,
                                             const char *directory,
                                             const char *path) noexcept {
  if (phase > 9 || !directory || !path) return false;
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return false;
  struct stat info{};
  if (lstat(directory, &info) != 0 || !S_ISDIR(info.st_mode) ||
      S_ISLNK(info.st_mode)) return false;
  char temporary[512]{};
  const int length = std::snprintf(temporary, sizeof(temporary),
      "%s/install-phase.txt.XXXXXX", directory);
  if (length <= 0 || static_cast<std::size_t>(length) >= sizeof(temporary))
    return false;
  const int fd = mkstemp(temporary);
  if (fd < 0) return false;
  const char bytes[2] = {static_cast<char>('0' + phase), '\n'};
  bool ok = write(fd, bytes, sizeof(bytes)) ==
      static_cast<ssize_t>(sizeof(bytes));
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(temporary, path) == 0;
  if (!ok) (void)unlink(temporary);
  return ok;
}
#endif

inline void write_store_install_phase(unsigned phase) noexcept {
#if defined(PS5)
  (void)write_store_install_phase_atomic(phase,
      "/user/data/KfcStoreProbe", "/user/data/KfcStoreProbe/install-phase.txt");
#else
  (void)phase;
#endif
}

} // namespace homebrew_tab
