/*
 * HomebrewTab companion launcher. This ELF contains only a dedicated
 * HomebrewTabShell ELF, the PS5 process/injection helpers it needs, and its own
 * logging. It does not start, replace, or embed a HEN.
 */
#include <onion/log.h>
#include <onion/elfldr.h>
#include <onion/proc.h>
#include <onion/proc_query.h>
#include <ps5/kernel.h>

extern "C" {
#include "injector.h"
#include <notify.h>
}

#include <cerrno>
#include <cstdint>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <cstdio>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

extern "C" {
extern const unsigned char homebrew_tab_shell_elf_start[];
extern const unsigned char homebrew_tab_shell_elf_end[];
struct OrbisKernelSwVersion {
  uint64_t pad0;
  char version_str[0x1C];
  uint32_t version;
  uint64_t pad1;
};
int sceKernelGetProsperoSystemSwVersion(OrbisKernelSwVersion *version);
}

namespace {
constexpr uintptr_t kMaxShellElfBytes = 64u * 1024u * 1024u;
constexpr const char *kStateDir = "/system_tmp/HomebrewTab";
constexpr const char *kRuntimeDir = "/data/HomebrewTabRuntime";
constexpr const char *kLoadedPid = "/data/HomebrewTabRuntime/loaded.pid";
constexpr const char *kServerSetupPid =
    "/data/HomebrewTabRuntime/server-setup.pid";
constexpr const char *kServerControlDir = "/data/KfcStoreControl";
constexpr const char *kServerChangeBootMarker =
    "/system_tmp/HomebrewTab/server-change-pending";
constexpr const char *kStagedServerOrigin =
    "/data/kfcstore/server-origin.next";
constexpr const char *kAttemptPid = "/system_tmp/HomebrewTab/attempt.pid";
constexpr const char *kInjectLock = "/system_tmp/HomebrewTab/inject.lock";
constexpr const char *kDisabledFlag = "/data/HomebrewTab/disabled";

void console_status(const char *message) {
  notify_send("KFC Store: %s", message);
}

bool marker_matches(const char *path, pid_t pid, uint64_t generation) {
  int fd = open(path, O_RDONLY | O_NOFOLLOW);
  if (fd < 0)
    return false;
  struct stat st{};
  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
    close(fd);
    return false;
  }
  char text[64] = {};
  const ssize_t length = read(fd, text, sizeof(text) - 1);
  close(fd);
  if (length <= 0)
    return false;
  char *end = nullptr;
  const long marker_pid = std::strtol(text, &end, 10);
  if (end == text || marker_pid <= 1 || *end != ' ')
    return false;
  const char *generation_text = end + 1;
  const unsigned long long marker_generation =
      std::strtoull(generation_text, &end, 10);
  if (end == generation_text || (*end != '\0' && *end != '\n'))
    return false;
  return pid == marker_pid && generation != 0 &&
         generation == marker_generation;
}

bool write_attempt_marker(pid_t pid, uint64_t generation) {
  char temp[] = "/system_tmp/HomebrewTab/attempt.XXXXXX";
  const int fd = mkstemp(temp);
  if (fd < 0)
    return false;
  char text[64];
  const int length = std::snprintf(text, sizeof(text), "%ld %llu\n",
                                   static_cast<long>(pid),
                                   static_cast<unsigned long long>(generation));
  const bool written = length > 0 && length < static_cast<int>(sizeof(text)) &&
                       write(fd, text, static_cast<size_t>(length)) == length &&
                       fsync(fd) == 0;
  const bool closed = close(fd) == 0;
  if (!written || !closed || rename(temp, kAttemptPid) != 0) {
    (void)unlink(temp);
    return false;
  }
  return true;
}

bool mark_server_change_boot() {
  const int marker = open(kServerChangeBootMarker,
      O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (marker >= 0) return close(marker) == 0;
  if (errno != EEXIST) return false;
  struct stat existing{};
  return lstat(kServerChangeBootMarker, &existing) == 0 &&
      S_ISREG(existing.st_mode) && existing.st_uid == 0 &&
      existing.st_nlink == 1 && (existing.st_mode & 022) == 0;
}

bool request_server_setup(pid_t pid, uint64_t generation) {
  // Only the elevated launcher may write the control mailbox. ShellUI can
  // read it but an ordinary process cannot forge, replace, or delete it.
  if (geteuid() != 0 ||
      (mkdir(kServerControlDir, 0755) != 0 && errno != EEXIST)) return false;
  const int dir_fd = open(kServerControlDir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (dir_fd < 0) return false;
  struct stat directory{};
  bool okay = fstat(dir_fd, &directory) == 0 && S_ISDIR(directory.st_mode) &&
      directory.st_uid == 0 && (directory.st_mode & 022) == 0;
  unsigned long long sequence = 0;
  if (okay) {
    const int previous = openat(dir_fd, "server-setup.request", O_RDONLY | O_NOFOLLOW);
    if (previous >= 0) {
      struct stat info{};
      char prior[96]{};
      if (fstat(previous, &info) != 0 || !S_ISREG(info.st_mode) ||
          info.st_nlink != 1 || info.st_uid != 0 || (info.st_mode & 022) != 0 ||
          info.st_size <= 0 || info.st_size >= static_cast<off_t>(sizeof(prior)) ||
          read(previous, prior, sizeof(prior) - 1) != info.st_size ||
          std::sscanf(prior, "%*lld %*llu %llu", &sequence) != 1)
        okay = false;
      (void)close(previous);
    } else if (errno != ENOENT) okay = false;
  }
  if (!okay || sequence == ~0ull) { (void)close(dir_fd); return false; }
  // This marker is wiped by reboot and prevents an active helper session from
  // changing origin on the same boot.
  if (!mark_server_change_boot()) { (void)close(dir_fd); return false; }
  char temporary[] = "/data/KfcStoreControl/server-setup.request.XXXXXX";
  const int fd = mkstemp(temporary);
  if (fd < 0) { (void)close(dir_fd); return false; }
  char text[96];
  const int length = std::snprintf(text, sizeof(text), "%ld %llu %llu\n",
      static_cast<long>(pid), static_cast<unsigned long long>(generation),
      sequence + 1);
  okay = length > 0 && length < static_cast<int>(sizeof(text)) &&
      write(fd, text, static_cast<size_t>(length)) == length &&
      fchmod(fd, 0644) == 0 && fsync(fd) == 0;
  okay = close(fd) == 0 && okay;
  if (okay) okay = renameat(dir_fd, temporary, dir_fd, "server-setup.request") == 0 &&
                    fsync(dir_fd) == 0;
  if (!okay) (void)unlink(temporary);
  (void)close(dir_fd);
  return okay;
}

bool same_shell(pid_t pid, uint64_t generation) {
  if (pid <= 1 || onion_find_pid("SceShellUI") != pid ||
      !onion_proc_is_alive(pid))
    return false;
  const uint64_t now = onion_proc_generation(pid);
  return generation != 0 && now == generation;
}

bool wait_for_shellui_libraries(pid_t pid, uint64_t generation) {
  // Wait for the libraries used by the ShellUI component, independent of
  // whether any HEN is running.
  constexpr const char *required[] = {
      "libSceNpTrophy.sprx", "libSceNpTrophy2.sprx",
      "libmonosgen-2.0.sprx"};
  for (int attempt = 0; attempt < 60; ++attempt) {
    if (!same_shell(pid, generation))
      return false;
    if (get_module_handle(pid, required[0]) > 0 &&
        get_module_handle(pid, required[1]) > 0 &&
        get_module_handle(pid, required[2]) > 0)
      return true;
    usleep(500000);
  }
  return false;
}

bool observe_stable_shellui(pid_t pid, uint64_t generation, int samples) {
  // A stable process and loaded runtime avoid racing normal ShellUI startup.
  // The module itself checks its Mono targets and rejects foreign hooks.
  for (int attempt = 0; attempt < samples; ++attempt) {
    if (!same_shell(pid, generation) ||
        get_module_handle(pid, "libmonosgen-2.0.sprx") <= 0)
      return false;
    usleep(250000);
  }
  return same_shell(pid, generation) &&
         get_module_handle(pid, "libmonosgen-2.0.sprx") > 0;
}

bool shellui_already_mature(pid_t pid, uint64_t generation) {
  // The generation encodes the kernel's process start seconds in its high
  // half. An already-running ShellUI has passed the startup window the ten
  // second observation protects. Fall back to that observation if the clock
  // or generation is unusual, and check both identity and Mono again before
  // injection below.
  const std::time_t now = std::time(nullptr);
  const uint64_t started = generation >> 32;
  if (now <= 0 || started == 0 ||
      static_cast<uint64_t>(now) < started)
    return false;
  const uint64_t age = static_cast<uint64_t>(now) - started;
  if (age < 30 || age > 24u * 60u * 60u)
    return false;
  const bool ready = same_shell(pid, generation) &&
                     get_module_handle(pid, "libmonosgen-2.0.sprx") > 0;
  if (ready)
    LOG_INFO("SceShellUI already stable for %llu seconds",
             static_cast<unsigned long long>(age));
  return ready;
}

bool prepare_runtime_dir() {
  // The elevated loader sees /data; sandboxed ShellUI sees this same volume
  // under /user/data. Both processes need access to the shared marker files.
  // Overrides remain in a separate private directory.
  if (mkdir(kRuntimeDir, 0777) != 0 && errno != EEXIST) {
    const int error = errno;
    LOG_ERROR("Runtime directory mkdir failed: path=%s errno=%d", kRuntimeDir,
              error);
    return false;
  }
  const int fd = open(kRuntimeDir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (fd < 0) {
    const int error = errno;
    LOG_ERROR("Runtime directory open failed: path=%s errno=%d", kRuntimeDir,
              error);
    return false;
  }
  struct stat dir{};
  if (fstat(fd, &dir) != 0) {
    const int error = errno;
    LOG_ERROR("Runtime directory fstat failed: path=%s errno=%d", kRuntimeDir,
              error);
    close(fd);
    return false;
  }
  const uid_t euid = geteuid();
  if (!S_ISDIR(dir.st_mode) || (dir.st_uid != 0 && dir.st_uid != euid)) {
    LOG_ERROR("Runtime directory type/owner rejected: mode=%#o uid=%u "
              "euid=%u", static_cast<unsigned>(dir.st_mode),
              static_cast<unsigned>(dir.st_uid), static_cast<unsigned>(euid));
    close(fd);
    return false;
  }
  if ((dir.st_mode & 0777) != 0777) {
    if (fchmod(fd, 0777) != 0) {
      const int error = errno;
      LOG_ERROR("Runtime directory chmod failed: mode=%#o uid=%u errno=%d",
                static_cast<unsigned>(dir.st_mode),
                static_cast<unsigned>(dir.st_uid), error);
      close(fd);
      return false;
    }
    if (fstat(fd, &dir) != 0) {
      const int error = errno;
      LOG_ERROR("Runtime directory post-chmod fstat failed: errno=%d", error);
      close(fd);
      return false;
    }
    if ((dir.st_mode & 0777) != 0777) {
      LOG_ERROR("Runtime directory remains inaccessible: mode=%#o uid=%u",
                static_cast<unsigned>(dir.st_mode),
                static_cast<unsigned>(dir.st_uid));
      close(fd);
      return false;
    }
  }
  LOG_INFO("Runtime directory ready: mode=%#o uid=%u euid=%u",
           static_cast<unsigned>(dir.st_mode),
           static_cast<unsigned>(dir.st_uid), static_cast<unsigned>(euid));
  close(fd);
  return true;
}

int lock_injection() {
  if (mkdir(kStateDir, 0755) != 0 && errno != EEXIST)
    return -1;
  struct stat dir{};
  if (lstat(kStateDir, &dir) != 0 || !S_ISDIR(dir.st_mode))
    return -1;
  const int fd = open(kInjectLock, O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
  if (fd < 0)
    return -1;
  struct stat lock{};
  if (fstat(fd, &lock) != 0 || !S_ISREG(lock.st_mode)) {
    close(fd);
    return -1;
  }
  if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
    close(fd);
    return -1;
  }
  return fd;
}
} // namespace

int main() {
  onion_log_configure("HomebrewTab", nullptr);

  // An opt-out survives a reboot even though the module and its state under
  // /system_tmp do not. Fail closed if the flag cannot be inspected.
  struct stat disabled{};
  if (lstat(kDisabledFlag, &disabled) == 0) {
    LOG_INFO("HomebrewTab disabled by %s", kDisabledFlag);
    console_status("Disabled by /data/HomebrewTab/disabled.");
    return 0;
  }
  if (errno != ENOENT) {
    LOG_ERROR("Could not inspect the HomebrewTab disable flag");
    console_status("Cannot check the disable flag.");
    return 1;
  }

  console_status("Checking ShellUI and firmware...");

  OrbisKernelSwVersion live_version{};
  if (sceKernelGetProsperoSystemSwVersion(&live_version) != 0) {
    LOG_ERROR("Could not read the live system firmware version");
    console_status("Cannot read the firmware version.");
    return 1;
  }
  const uint32_t live_fw = live_version.version;
  const uint32_t sdk_fw = kernel_get_fw_version();
  if ((sdk_fw & 0xffff0000u) == 0 || KERNEL_ADDRESS_DATA_BASE == 0 ||
      KERNEL_ADDRESS_ALLPROC == 0 ||
      (live_fw & 0xffff0000u) != (sdk_fw & 0xffff0000u)) {
    LOG_ERROR("Unsupported or inconsistent firmware: live=%#x sdk=%#x "
              "kernel_data=%#lx allproc=%#lx", live_fw, sdk_fw,
              static_cast<unsigned long>(KERNEL_ADDRESS_DATA_BASE),
              static_cast<unsigned long>(KERNEL_ADDRESS_ALLPROC));
    console_status("Firmware profile unsupported. Hook not loaded.");
    return 1;
  }
  LOG_INFO("Runtime firmware profile live=%#x sdk=%#x", live_fw, sdk_fw);

  const uintptr_t start =
      reinterpret_cast<uintptr_t>(homebrew_tab_shell_elf_start);
  const uintptr_t end = reinterpret_cast<uintptr_t>(homebrew_tab_shell_elf_end);
  const size_t shell_size = end > start ? static_cast<size_t>(end - start) : 0;
  if (shell_size < 64 || shell_size > kMaxShellElfBytes ||
      elfldr_sanity_check(
          const_cast<unsigned char *>(homebrew_tab_shell_elf_start),
          shell_size) != 0) {
    LOG_ERROR("Embedded HomebrewTabShell ELF is invalid");
    console_status("Embedded Store hook is invalid.");
    return 1;
  }

  const pid_t shell_pid = onion_find_pid("SceShellUI");
  if (shell_pid <= 1) {
    LOG_ERROR("SceShellUI was not found");
    console_status("ShellUI was not found.");
    return 1;
  }
  const uint64_t generation = onion_proc_generation(shell_pid);
  if (generation == 0) {
    LOG_ERROR("Could not identify the SceShellUI process generation");
    console_status("Cannot identify this ShellUI session.");
    return 1;
  }
  const int lock_fd = lock_injection();
  if (lock_fd < 0) {
    LOG_ERROR("Another HomebrewTab injection is active or state lock failed");
    console_status("Another load is active or the lock failed.");
    return 1;
  }
  if (!prepare_runtime_dir()) {
    LOG_ERROR("Shared HomebrewTabRuntime directory is unavailable or unsafe");
    console_status("Runtime folder is unavailable.");
    close(lock_fd);
    return 1;
  }
  if (marker_matches(kLoadedPid, shell_pid, generation)) {
    LOG_INFO("HomebrewTabShell is already loaded in pid=%d", shell_pid);
    if (request_server_setup(shell_pid, generation))
      console_status("Open the PS5 keyboard to change Store server; reboot after saving.");
    else
      console_status("Already loaded. Could not open server editor.");
    close(lock_fd);
    return 0;
  }
  if (marker_matches(kServerSetupPid, shell_pid, generation)) {
    if (request_server_setup(shell_pid, generation))
      console_status("Store server setup is open or will reopen on PS5.");
    else
      console_status("Could not reopen server setup.");
    close(lock_fd);
    return 0;
  }
  if (!wait_for_shellui_libraries(shell_pid, generation)) {
    LOG_ERROR("SceShellUI pid=%d did not reach the library readiness gate",
              shell_pid);
    console_status("ShellUI libraries were not ready.");
    close(lock_fd);
    return 1;
  }
  const bool mature_shell = shellui_already_mature(shell_pid, generation);
  if (!observe_stable_shellui(shell_pid, generation,
                              mature_shell ? 4 : 40)) {
    LOG_ERROR("SceShellUI pid=%d failed the stability gate", shell_pid);
    console_status("ShellUI changed during startup.");
    close(lock_fd);
    return 1;
  }
  if (!same_shell(shell_pid, generation)) {
    LOG_ERROR("SceShellUI changed while waiting; injection skipped");
    console_status("ShellUI restarted; load skipped.");
    close(lock_fd);
    return 1;
  }
  // A prior attempt may have loaded the module but failed before its ready
  // marker. Do not risk injecting a second copy into the same process.
  if (marker_matches(kAttemptPid, shell_pid, generation)) {
    LOG_ERROR("Previous injection is unconfirmed for this ShellUI generation");
    console_status("Earlier load is unconfirmed. Reboot before retrying.");
    close(lock_fd);
    return 1;
  }
  if (!write_attempt_marker(shell_pid, generation)) {
    LOG_ERROR("Could not persist the injection attempt marker");
    console_status("Cannot save load state; hook not loaded.");
    close(lock_fd);
    return 1;
  }

  struct stat staged_server{};
  const bool staged_exists = lstat(kStagedServerOrigin, &staged_server) == 0;
  const bool staged_missing = !staged_exists && errno == ENOENT;
  if ((!staged_exists && !staged_missing) ||
      (staged_missing && !mark_server_change_boot())) {
    LOG_ERROR("Could not mark this boot before server setup");
    console_status("Cannot protect server setup on this boot. Reboot and retry.");
    close(lock_fd);
    return 1;
  }

  LOG_INFO("Injecting HomebrewTabShell (%zu bytes) into SceShellUI pid=%d",
           shell_size, shell_pid);
  console_status("Loading hook into ShellUI...");
  // Keep OnionHEN's attach/stager checkpoints visible while the target is
  // stopped. The normal INFO level is restored as soon as injection returns.
  const onion_log_level previous_log_level = onion_log_get_level();
  onion_log_set_level(ONION_LOG_DEBUG);
  const bool injected = inject_elf(
      shell_pid, const_cast<unsigned char *>(homebrew_tab_shell_elf_start));
  onion_log_set_level(previous_log_level);
  if (!injected) {
    LOG_ERROR("HomebrewTabShell injection failed");
    console_status("Hook injection failed. Reboot before retrying.");
    close(lock_fd);
    return 1;
  }

  // The ShellUI component writes this marker only after its hooks commit.
  // An injection that merely returned from ptrace is not considered ready.
  for (int attempt = 0; attempt < 40; ++attempt) {
    if (!same_shell(shell_pid, generation)) {
      LOG_ERROR("SceShellUI restarted before HomebrewTabShell became ready");
      console_status("ShellUI restarted before the hook was ready.");
      close(lock_fd);
      return 1;
    }
    if (marker_matches(kLoadedPid, shell_pid, generation)) {
      LOG_INFO("HomebrewTabShell ready in SceShellUI pid=%d", shell_pid);
      console_status("Hook armed. Waiting for catalog and Store.");
      close(lock_fd);
      return 0;
    }
    if (marker_matches(kServerSetupPid, shell_pid, generation)) {
      LOG_INFO("HomebrewTabShell waiting for first-run server address");
      console_status("Enter Store server IP:port on the PS5 keyboard.");
      close(lock_fd);
      return 0;
    }
    usleep(250000);
  }
  LOG_ERROR("HomebrewTabShell did not report ready within 10 seconds");
  console_status("Hook did not confirm ready. Reboot before retrying.");
  close(lock_fd);
  return 1;
}
