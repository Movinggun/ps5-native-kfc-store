#pragma once

// Dispatcher-thread-only crash breadcrumb. The byte is an execution stage,
// never a product ID, account, ticket, or key. No call belongs on the Store
// ConsoleLog/UI thread. A completed rename leaves the last durable stage for
// inspection after a ShellUI crash.
#if defined(PS5)
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace homebrew_tab {

inline void write_store_install_phase(unsigned phase) noexcept {
#if defined(PS5)
  if (phase > 9) return;
  constexpr char directory[] = "/user/data/KfcStoreProbe";
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return;
  struct stat info{};
  if (lstat(directory, &info) != 0 || !S_ISDIR(info.st_mode) ||
      S_ISLNK(info.st_mode)) return;
  char temporary[] = "/user/data/KfcStoreProbe/install-phase.txt.XXXXXX";
  const int fd = mkstemp(temporary);
  if (fd < 0) return;
  const char bytes[2] = {static_cast<char>('0' + phase), '\n'};
  bool ok = write(fd, bytes, sizeof(bytes)) ==
      static_cast<ssize_t>(sizeof(bytes));
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(temporary,
      "/user/data/KfcStoreProbe/install-phase.txt") == 0;
  if (!ok) (void)unlink(temporary);
#else
  (void)phase;
#endif
}

} // namespace homebrew_tab
