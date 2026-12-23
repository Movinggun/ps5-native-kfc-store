// SPDX-License-Identifier: GPL-3.0-or-later
// Public launcher only: trace the remote injection and bound waits for the
// stopped ShellUI. Recovery restores its original registers when safe.
#include <onion/elfldr.h>
#include <onion/log.h>
#include <onion/proc_query.h>
#include <onion/pt.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

#include "injector.h"

static int detach_failed;
static int restore_failed;
static int wait_timed_out;
static int sent_sigstop;
static int in_stager_call;
static int stager_wait_started;
static int stager_terminal_trap_seen;
static int unsafe_stager_restore;
static pid_t trace_pid;
static uint64_t trace_generation;
static int have_original_regs;
static int have_original_fpregs;
static struct reg original_regs;
static struct fpreg original_fpregs;

static int same_tracee(pid_t pid) {
  return pid > 1 && pid == trace_pid && trace_generation != 0 &&
         onion_proc_generation(pid) == trace_generation;
}

int __real_waitpid(pid_t pid, int *status, int options);
int __wrap_waitpid(pid_t pid, int *status, int options) {
  if (pid != trace_pid || trace_generation == 0 || (options & WNOHANG))
    return __real_waitpid(pid, status, options);
  // OnionHEN's ptrace helpers use blocking waits after attach, single-step,
  // and the stager breakpoint. A ten-second ceiling turns a silent hang into
  // an explicit failure that can enter the guarded recovery path.
  for (int attempt = 0; attempt < 200; ++attempt) {
    const int result = __real_waitpid(pid, status, options | WNOHANG);
    if (result != 0) {
      if (result < 0 && errno == EINTR) continue;
      if (in_stager_call) {
        stager_wait_started = 1;
        if (result == pid && status && WIFSTOPPED(*status) &&
            WSTOPSIG(*status) == SIGTRAP)
          stager_terminal_trap_seen = 1;
        else
          unsafe_stager_restore = 1;
      }
      return result;
    }
    usleep(50000);
  }
  wait_timed_out = 1;
  if (in_stager_call) {
    stager_wait_started = 1;
    unsafe_stager_restore = 1;
  }
  errno = ETIMEDOUT;
  LOG_ERROR("inject wait timed out pid=%d options=%#x", pid, options);
  return -1;
}

static int ensure_stopped(pid_t pid) {
  struct reg current;
  if (!same_tracee(pid)) return 0;
  // GETREGS succeeds only at a ptrace stop. The stop event may already have
  // been consumed by the original waitpid caller.
  if (pt_getregs(pid, &current) == 0) return 1;
  if (!wait_timed_out) return 0;
  if (kill(pid, SIGSTOP) != 0) return 0;
  sent_sigstop = 1;
  for (int attempt = 0; attempt < 40; ++attempt) {
    int status = 0;
    const int result = __real_waitpid(pid, &status, WUNTRACED | WNOHANG);
    if (result == pid && WIFSTOPPED(status) &&
        pt_getregs(pid, &current) == 0) return 1;
    if (result < 0 && errno != EINTR) break;
    usleep(50000);
  }
  return 0;
}

static int restore_original_regs(pid_t pid) {
  if (!have_original_regs || !same_tracee(pid) || !ensure_stopped(pid))
    return 0;
  if (have_original_fpregs && pt_setfpregs(pid, &original_fpregs) != 0)
    LOG_WARN("inject FP register restore failed pid=%d errno=%d", pid, errno);
  return pt_setregs(pid, &original_regs) == 0;
}

int __real_inject_elf(pid_t pid, void *elf);
int __wrap_inject_elf(pid_t pid, void *elf) {
  detach_failed = 0;
  restore_failed = 0;
  wait_timed_out = 0;
  sent_sigstop = 0;
  in_stager_call = 0;
  stager_wait_started = 0;
  stager_terminal_trap_seen = 0;
  unsafe_stager_restore = 0;
  trace_pid = pid;
  trace_generation = onion_proc_generation(pid);
  if (!trace_generation) {
    LOG_ERROR("inject skipped: ShellUI generation changed before attach pid=%d", pid);
    trace_pid = 0;
    return 0;
  }
  have_original_regs = 0;
  have_original_fpregs = 0;
  LOG_INFO("inject begin pid=%d", pid);
  const int ok = __real_inject_elf(pid, elf);
  LOG_INFO("inject end pid=%d ok=%d detach_failed=%d restore_failed=%d timed_out=%d",
           pid, ok, detach_failed, restore_failed, wait_timed_out);
  trace_pid = 0;
  return ok && !detach_failed && !restore_failed && !wait_timed_out;
}

int __real_pt_attach(pid_t pid);
int __real_pt_detach(pid_t pid, int sig);
int __wrap_pt_attach(pid_t pid) {
  LOG_INFO("inject attach begin pid=%d", pid);
  const int result = __real_pt_attach(pid);
  const int error = errno;
  LOG_INFO("inject attach end pid=%d result=%d errno=%d", pid, result,
           result < 0 ? error : 0);
  if (result < 0) {
    // pt_attach can fail after PT_ATTACH succeeded but waitpid failed. No
    // remote registers have been touched yet, so a best-effort detach is safe.
    if (wait_timed_out) (void)ensure_stopped(pid);
    const int detached = __real_pt_detach(pid, 0);
    const int detach_error = errno;
    if (detached == 0 && sent_sigstop && same_tracee(pid)) {
      if (kill(pid, SIGCONT) != 0)
        LOG_WARN("inject attach cleanup SIGCONT failed pid=%d errno=%d", pid, errno);
      sent_sigstop = 0;
    }
    LOG_WARN("inject attach cleanup pid=%d detached=%d errno=%d", pid,
             detached, detached < 0 ? detach_error : 0);
  } else {
    // Capture the interrupted ShellUI thread before any remote syscall or
    // stager changes its registers. This is the only safe recovery point.
    if (pt_getregs(pid, &original_regs) != 0) {
      const int capture_error = errno;
      LOG_ERROR("inject original register capture failed pid=%d errno=%d",
                pid, capture_error);
      (void)__real_pt_detach(pid, 0);
      errno = capture_error;
      return -1;
    }
    have_original_regs = 1;
    have_original_fpregs = pt_getfpregs(pid, &original_fpregs) == 0;
  }
  errno = error;
  return result;
}

intptr_t __real_elfldr_load(pid_t pid, uint8_t *elf);
intptr_t __wrap_elfldr_load(pid_t pid, uint8_t *elf) {
  LOG_INFO("inject ELF map begin pid=%d", pid);
  const intptr_t entry = __real_elfldr_load(pid, elf);
  const int error = errno;
  LOG_INFO("inject ELF map end pid=%d entry=%#lx errno=%d", pid,
           (unsigned long)entry, entry <= 0 ? error : 0);
  errno = error;
  return entry;
}

intptr_t __real_pt_mmap(pid_t pid, intptr_t addr, size_t len, int prot,
                        int flags, int fd, off_t off);
intptr_t __wrap_pt_mmap(pid_t pid, intptr_t addr, size_t len, int prot,
                        int flags, int fd, off_t off) {
  LOG_INFO("inject remote mmap begin pid=%d bytes=%zu", pid, len);
  const intptr_t result = __real_pt_mmap(pid, addr, len, prot, flags, fd, off);
  const int error = errno;
  LOG_INFO("inject remote mmap end pid=%d addr=%#lx errno=%d", pid,
           (unsigned long)result, result == -1 ? error : 0);
  errno = error;
  return result;
}

int __real_pt_copyin(pid_t pid, const void *buf, intptr_t addr, size_t len);
int __wrap_pt_copyin(pid_t pid, const void *buf, intptr_t addr, size_t len) {
  if (len >= 65536)
    LOG_INFO("inject remote copy begin pid=%d bytes=%zu", pid, len);
  const int result = __real_pt_copyin(pid, buf, addr, len);
  const int error = errno;
  if (len >= 65536 || result != 0)
    LOG_INFO("inject remote copy end pid=%d bytes=%zu result=%d errno=%d",
             pid, len, result, result != 0 ? error : 0);
  errno = error;
  return result;
}

int __real_pt_mprotect(pid_t pid, intptr_t addr, size_t len, int prot);
int __wrap_pt_mprotect(pid_t pid, intptr_t addr, size_t len, int prot) {
  LOG_INFO("inject remote mprotect begin pid=%d bytes=%zu", pid, len);
  const int result = __real_pt_mprotect(pid, addr, len, prot);
  const int error = errno;
  LOG_INFO("inject remote mprotect end pid=%d result=%d errno=%d", pid,
           result, result != 0 ? error : 0);
  errno = error;
  return result;
}

int __real_pt_msync(pid_t pid, intptr_t addr, size_t len, int flags);
int __wrap_pt_msync(pid_t pid, intptr_t addr, size_t len, int flags) {
  LOG_INFO("inject remote msync begin pid=%d bytes=%zu", pid, len);
  const int result = __real_pt_msync(pid, addr, len, flags);
  const int error = errno;
  LOG_INFO("inject remote msync end pid=%d result=%d errno=%d", pid,
           result, result != 0 ? error : 0);
  errno = error;
  return result;
}

long __real_pt_call2(pid_t pid, intptr_t addr, ...);
long __wrap_pt_call2(pid_t pid, intptr_t addr, intptr_t arg0, ...) {
  LOG_INFO("inject remote stager begin pid=%d", pid);
  // libNineS has one pt_call2 call site and supplies exactly this first arg.
  in_stager_call = 1;
  const long result = __real_pt_call2(pid, addr, arg0, 0, 0, 0, 0, 0);
  in_stager_call = 0;
  if (result == -1 && stager_wait_started && !stager_terminal_trap_seen)
    unsafe_stager_restore = 1;
  const int error = errno;
  LOG_INFO("inject remote stager end pid=%d result=%ld errno=%d", pid,
           result, result == -1 ? error : 0);
  errno = error;
  return result;
}

int __wrap_pt_detach(pid_t pid, int sig) {
  LOG_INFO("inject detach begin pid=%d", pid);
  if (unsafe_stager_restore) {
    // OnionHEN's stager must stop at its final INT3 before its interrupted
    // registers can be restored. A timeout or another stop is not that proof.
    restore_failed = 1;
    LOG_ERROR("inject stager completion unconfirmed; register restore skipped pid=%d",
              pid);
  } else if (have_original_regs && same_tracee(pid)) {
    if (!restore_original_regs(pid)) {
      restore_failed = 1;
      LOG_ERROR("inject could not restore ShellUI registers pid=%d errno=%d",
                pid, errno);
    }
  }
  int result = __real_pt_detach(pid, sig);
  int error = errno;
  if (result < 0 && error == EINTR) {
    // PT_DETACH is idempotent only while still traced; retry interrupted call.
    result = __real_pt_detach(pid, sig);
    error = errno;
  }
  if (result < 0) detach_failed = 1;
  if (result == 0 && sent_sigstop && same_tracee(pid)) {
    if (kill(pid, SIGCONT) != 0) {
      detach_failed = 1;
      LOG_ERROR("inject recovery SIGCONT failed pid=%d errno=%d", pid, errno);
    }
    sent_sigstop = 0;
  }
  LOG_INFO("inject detach end pid=%d result=%d errno=%d", pid, result,
           result < 0 ? error : 0);
  errno = error;
  return result;
}
