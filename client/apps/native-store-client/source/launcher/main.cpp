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

#include "../shellui/store_firmware_route.hpp"
#include "kfchen_broker_fast_path.hpp"
#include "shellui_stability_policy.hpp"

#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    ((defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE) && \
     (defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT))
#include "store_rnps_capture.hpp"
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
#include "store_diagnostic_preflight.hpp"
#endif

extern "C" {
#include "injector.h"
}

#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <cstdio>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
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
constexpr const char *kLauncherStage =
    "/data/HomebrewTabRuntime/launcher-stage.txt";
constexpr const char *kStatus = "/data/HomebrewTabRuntime/status.txt";
constexpr const char *kAttemptPid = "/system_tmp/HomebrewTab/attempt.pid";
constexpr const char *kInjectLock = "/system_tmp/HomebrewTab/inject.lock";
constexpr const char *kDisabledFlag = "/data/HomebrewTab/disabled";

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

bool fresh_origin_keyboard_status(const struct timespec &attempted) {
  const int fd = open(kStatus, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat file{};
  char value[48] = {};
  const bool valid = fstat(fd, &file) == 0 && S_ISREG(file.st_mode) &&
      (file.st_mtim.tv_sec > attempted.tv_sec ||
       (file.st_mtim.tv_sec == attempted.tv_sec &&
        file.st_mtim.tv_nsec > attempted.tv_nsec)) &&
      file.st_size > 0 && file.st_size < static_cast<off_t>(sizeof(value));
  const ssize_t length = valid ? read(fd, value, sizeof(value) - 1) : -1;
  (void)close(fd);
  return length == static_cast<ssize_t>(
               sizeof("store_origin_keyboard_open\n") - 1) &&
      std::memcmp(value, "store_origin_keyboard_open\n",
                  sizeof("store_origin_keyboard_open\n") - 1) == 0;
}

// Best-effort, bounded launcher trace. The attempt marker still controls
// injection safety; this file only distinguishes an injector failure from a
// ShellUI hook that started but did not become ready.
void write_launcher_stage(const char *phase, pid_t shell_pid,
                          uint64_t generation, bool broker = false,
                          int error = 0) {
  char temp[] = "/data/HomebrewTabRuntime/launcher-stage.XXXXXX";
  const int fd = mkstemp(temp);
  if (fd < 0)
    return;
  char report[256];
  const int length = std::snprintf(
      report, sizeof(report),
      "version=1\nlauncher_pid=%ld\nshellui_pid=%ld\n"
      "shellui_generation=%llu\nphase=%s\nbroker=%u\nerror=%d\n",
      static_cast<long>(getpid()), static_cast<long>(shell_pid),
      static_cast<unsigned long long>(generation), phase, broker ? 1u : 0u,
      error);
  const bool written = length > 0 && length < static_cast<int>(sizeof(report)) &&
                       write(fd, report, static_cast<size_t>(length)) == length;
  const bool closed = close(fd) == 0;
  if (!written || !closed || rename(temp, kLauncherStage) != 0)
    (void)unlink(temp);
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

bool observe_stable_shellui(pid_t pid, uint64_t generation) {
  // A stable process and loaded runtime avoid racing normal ShellUI startup.
  // A process older than 30 seconds still gets repeated generation and Mono
  // checks, while a newly started or uncertain process keeps the full wait.
  // The module itself checks its Mono targets and rejects foreign hooks.
  struct timespec now{};
  const uint64_t seconds = clock_gettime(CLOCK_REALTIME, &now) == 0 &&
          now.tv_sec > 0 ? static_cast<uint64_t>(now.tv_sec) : 0;
  const unsigned samples =
      homebrew_tab::shellui_stability_samples(generation, seconds);
  for (unsigned attempt = 0; attempt < samples; ++attempt) {
    if (!same_shell(pid, generation) ||
        get_module_handle(pid, "libmonosgen-2.0.sprx") <= 0)
      return false;
    usleep(250000);
  }
  return same_shell(pid, generation) &&
         get_module_handle(pid, "libmonosgen-2.0.sprx") > 0;
}

bool live_kfchen_broker(pid_t pid, uint64_t shell_generation) {
  const int fd = open(KFCHEN_HOOK_BROKER_PATH, O_RDWR | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat file{};
  const bool file_ok = fstat(fd, &file) == 0 && S_ISREG(file.st_mode) &&
      file.st_size == KFCHEN_HOOK_BROKER_PAGE_SIZE;
  void *mapped = file_ok ? mmap(nullptr, KFCHEN_HOOK_BROKER_PAGE_SIZE,
                                PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)
                         : MAP_FAILED;
  close(fd);
  if (mapped == MAP_FAILED) return false;
  const auto target_matches = [pid](uint64_t method, uint64_t detour) {
    if (!method || !detour) return false;
    const int method_protection = kernel_get_vmem_protection(pid, method, 1);
    const int detour_protection = kernel_get_vmem_protection(pid, detour, 1);
    if (method_protection < 0 || detour_protection < 0 ||
        (method_protection & PROT_EXEC) == 0 ||
        (detour_protection & PROT_EXEC) == 0)
      return false;
    uint8_t code[16]{};
    return kernel_proc_copyout(pid, method, code, sizeof(code)) == 0 &&
        homebrew_tab::kfchen_jump_points_to(code, sizeof(code), detour);
  };
  const auto executable = [pid](uint64_t address) {
    if (!address) return false;
    const int protection = kernel_get_vmem_protection(pid, address, 1);
    return protection >= 0 && (protection & PROT_EXEC) != 0;
  };
  const bool ready = homebrew_tab::kfchen_launcher_broker_ready(
      static_cast<KFCHenHookBrokerV1 *>(mapped), static_cast<uint64_t>(pid),
      target_matches, executable, [] { usleep(50000); },
      [pid, shell_generation] { return same_shell(pid, shell_generation); });
  munmap(mapped, KFCHEN_HOOK_BROKER_PAGE_SIZE);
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
    return 0;
  }
  if (errno != ENOENT) {
    LOG_ERROR("Could not inspect the HomebrewTab disable flag");
    return 1;
  }

#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  homebrew_tab::StoreDiagnosticPreflight diagnostic_preflight{};
  diagnostic_preflight.run_id = homebrew_tab::new_store_diagnostic_run_id();
  diagnostic_preflight.launcher_pid = getpid();
  const auto write_diagnostic_preflight = [&] {
    if (!homebrew_tab::write_store_diagnostic_preflight(
            diagnostic_preflight))
      LOG_WARN("Store diagnostic launcher preflight report unavailable");
  };
  write_diagnostic_preflight();
  LOG_INFO("Store diagnostic run id=%llu", static_cast<unsigned long long>(
      diagnostic_preflight.run_id));
#endif

  OrbisKernelSwVersion live_version{};
  if (sceKernelGetProsperoSystemSwVersion(&live_version) != 0) {
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
    diagnostic_preflight.status =
        homebrew_tab::StoreDiagnosticPreflightStatus::firmware_unavailable;
    write_diagnostic_preflight();
#endif
    LOG_ERROR("Could not read the live system firmware version");
    return 1;
  }
  const uint32_t live_fw = live_version.version;
  const uint32_t sdk_fw = kernel_get_fw_version();
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  diagnostic_preflight.live_firmware_raw = live_fw;
  diagnostic_preflight.sdk_firmware_raw = sdk_fw;
  diagnostic_preflight.kernel_data_present = KERNEL_ADDRESS_DATA_BASE != 0;
  diagnostic_preflight.kernel_allproc_present = KERNEL_ADDRESS_ALLPROC != 0;
#endif
  if ((sdk_fw & 0xffff0000u) == 0 || KERNEL_ADDRESS_DATA_BASE == 0 ||
      KERNEL_ADDRESS_ALLPROC == 0 ||
      (live_fw & 0xffff0000u) != (sdk_fw & 0xffff0000u)) {
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
    diagnostic_preflight.status =
        homebrew_tab::StoreDiagnosticPreflightStatus::profile_refused;
    write_diagnostic_preflight();
#endif
    LOG_ERROR("Unsupported or inconsistent firmware: live=%#x sdk=%#x "
              "kernel_data=%#lx allproc=%#lx", live_fw, sdk_fw,
              static_cast<unsigned long>(KERNEL_ADDRESS_DATA_BASE),
              static_cast<unsigned long>(KERNEL_ADDRESS_ALLPROC));
    return 1;
  }
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  diagnostic_preflight.status =
      homebrew_tab::StoreDiagnosticPreflightStatus::profile_accepted;
  write_diagnostic_preflight();
#endif
#if (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY) && \
    ((defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
     (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE))
  // Other scene experiments are pinned to 10.20. An explicitly selected
  // native trial admits only its requested firmware family; ShellUI still
  // checks the live Store relationships before applying any visual adapter.
#if defined(HBT_STORE_1360_NATIVE_CANDIDATE) && HBT_STORE_1360_NATIVE_CANDIDATE
  constexpr bool candidate_1360 = true;
#else
  constexpr bool candidate_1360 = false;
#endif
#if defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE
  constexpr bool candidate_generic = true;
#else
  constexpr bool candidate_generic = false;
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  constexpr bool candidate_runtime_family_visual = true;
#else
  constexpr bool candidate_runtime_family_visual = false;
#endif
  if (!homebrew_tab::allow_native_scene_launcher_firmware(
          live_fw, candidate_1360, candidate_generic,
          candidate_runtime_family_visual)) {
    LOG_ERROR("Native Store scene refused firmware %#x", live_fw);
    return 1;
  }
#endif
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
    return 1;
  }

  const pid_t shell_pid = onion_find_pid("SceShellUI");
  if (shell_pid <= 1) {
    LOG_ERROR("SceShellUI was not found");
    return 1;
  }
  const uint64_t generation = onion_proc_generation(shell_pid);
  if (generation == 0) {
    LOG_ERROR("Could not identify the SceShellUI process generation");
    return 1;
  }
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  diagnostic_preflight.shellui_pid = shell_pid;
  diagnostic_preflight.shellui_generation = generation;
  write_diagnostic_preflight();
#endif
  const int lock_fd = lock_injection();
  if (lock_fd < 0) {
    LOG_ERROR("Another HomebrewTab injection is active or state lock failed");
    return 1;
  }
  if (!prepare_runtime_dir()) {
    LOG_ERROR("Shared HomebrewTabRuntime directory is unavailable or unsafe");
    close(lock_fd);
    return 1;
  }
  write_launcher_stage("target_found", shell_pid, generation);
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    ((defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE) && \
     (defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT))
  const auto capture_installed_rnps = [&] {
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
    diagnostic_preflight.status =
        homebrew_tab::StoreDiagnosticPreflightStatus::shell_ready;
    write_diagnostic_preflight();
#endif
    // A verified existing marker permits a capture retry in this generation
    // without loading a second ShellUI module.
    const auto rnps = homebrew_tab::capture_installed_store_rnps(
        shell_pid, generation);
    LOG_INFO("Store RNPS diagnostic: report=%u copied=%u system=%u ota=%u stage=%u errno=%d",
        rnps.report_written ? 1u : 0u, rnps.copied,
        rnps.system_status, rnps.ota_status,
        rnps.failure_stage, rnps.failure_errno);
  };
#endif
  if (marker_matches(kLoadedPid, shell_pid, generation)) {
    LOG_INFO("HomebrewTabShell is already loaded in pid=%d", shell_pid);
    write_launcher_stage("already_ready", shell_pid, generation);
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    ((defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE) && \
     (defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT))
    capture_installed_rnps();
#endif
    close(lock_fd);
    return 0;
  }
  if (!wait_for_shellui_libraries(shell_pid, generation)) {
    write_launcher_stage("libraries_unavailable", shell_pid, generation);
    LOG_ERROR("SceShellUI pid=%d did not reach the library readiness gate",
              shell_pid);
    close(lock_fd);
    return 1;
  }
  const bool live_broker = live_kfchen_broker(shell_pid, generation);
  if (live_broker)
    LOG_INFO("Live KFCHen broker verified; ShellUI stability gate satisfied");
  if (!live_broker && !observe_stable_shellui(shell_pid, generation)) {
    write_launcher_stage("shell_unstable", shell_pid, generation);
    LOG_ERROR("SceShellUI pid=%d failed the stability check", shell_pid);
    close(lock_fd);
    return 1;
  }
  write_launcher_stage("shell_ready", shell_pid, generation, live_broker);
#if (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY) && \
    (defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE) && \
    (defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT)
  // Capture installed candidates before injection so a pre-ready ShellUI
  // failure still leaves a one-run support artifact. These bytes are not
  // asserted to be the active IJSBundle used by the Store.
  capture_installed_rnps();
#endif
  if (!same_shell(shell_pid, generation)) {
    write_launcher_stage("shell_changed", shell_pid, generation, live_broker);
    LOG_ERROR("SceShellUI changed while waiting; injection skipped");
    close(lock_fd);
    return 1;
  }
  // A prior attempt may have loaded the module but failed before its ready
  // marker. Do not risk injecting a second copy into the same process.
  if (marker_matches(kAttemptPid, shell_pid, generation)) {
    write_launcher_stage("prior_attempt", shell_pid, generation, live_broker);
    LOG_ERROR("Previous injection is unconfirmed for this ShellUI generation");
    close(lock_fd);
    return 1;
  }
  if (!write_attempt_marker(shell_pid, generation)) {
    write_launcher_stage("attempt_marker_failed", shell_pid, generation,
                         live_broker, errno);
    LOG_ERROR("Could not persist the injection attempt marker");
    close(lock_fd);
    return 1;
  }
  struct stat attempt_marker{};
  const bool attempt_stamp_ready =
      stat(kAttemptPid, &attempt_marker) == 0 &&
      S_ISREG(attempt_marker.st_mode);
  write_launcher_stage("injecting", shell_pid, generation, live_broker);

  LOG_INFO("Injecting HomebrewTabShell (%zu bytes) into SceShellUI pid=%d",
           shell_size, shell_pid);
  if (!inject_elf(shell_pid,
                  const_cast<unsigned char *>(homebrew_tab_shell_elf_start))) {
    write_launcher_stage("inject_failed", shell_pid, generation, live_broker,
                         errno);
    LOG_ERROR("HomebrewTabShell injection failed");
    close(lock_fd);
    return 1;
  }
  write_launcher_stage("inject_returned", shell_pid, generation, live_broker);

  // The ShellUI component writes this marker only after its hooks commit.
  // An injection that merely returned from ptrace is not considered ready.
  bool origin_keyboard_seen = false;
  int keyboard_closed_at = -1;
  for (int attempt = 0; attempt < 720; ++attempt) {
    if (!same_shell(shell_pid, generation)) {
      write_launcher_stage("shell_restarted", shell_pid, generation,
                           live_broker);
      LOG_ERROR("SceShellUI restarted before HomebrewTabShell became ready");
      close(lock_fd);
      return 1;
    }
    if (marker_matches(kLoadedPid, shell_pid, generation)) {
      write_launcher_stage("ready", shell_pid, generation, live_broker);
      LOG_INFO("HomebrewTabShell ready in SceShellUI pid=%d", shell_pid);
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
      capture_installed_rnps();
#endif
      close(lock_fd);
      return 0;
    }
    // Only a keyboard status written after this injection extends the normal
    // 10-second ready wait. Do not mistake a prior boot's status for a live
    // prompt. Once it closes, allow another 10 seconds for the hook to arm.
    if (attempt % 4 == 0 && attempt_stamp_ready) {
      const bool keyboard_open =
          fresh_origin_keyboard_status(attempt_marker.st_mtim);
      if (keyboard_open && !origin_keyboard_seen) {
        origin_keyboard_seen = true;
        write_launcher_stage("origin_keyboard_open", shell_pid, generation,
                             live_broker);
      }
      if (keyboard_open) keyboard_closed_at = -1;
      if (origin_keyboard_seen && !keyboard_open && keyboard_closed_at < 0)
        keyboard_closed_at = attempt;
    }
    if ((!origin_keyboard_seen && attempt >= 39) ||
        (keyboard_closed_at >= 0 && attempt >= keyboard_closed_at + 39))
      break;
    usleep(250000);
  }
  write_launcher_stage(origin_keyboard_seen ? "origin_keyboard_timeout" :
                       "ready_timeout", shell_pid, generation, live_broker);
  LOG_ERROR("HomebrewTabShell did not report ready after %s wait",
            origin_keyboard_seen ? "origin keyboard" : "10-second");
  close(lock_fd);
  return 1;
}
