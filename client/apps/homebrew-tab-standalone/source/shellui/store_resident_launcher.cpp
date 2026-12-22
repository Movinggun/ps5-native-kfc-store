#include "store_resident_launcher.hpp"

#include "../../../kfc-store-broker/include/session_handoff_protocol.h"
#include "../../../kfc-shop/native/self-updater/self_update_sha256.h"
#include "store_resident_helper_digest_selection.hpp"
#include "store_pending_helper_launch.hpp"

#include <sodium/core.h>
#include <sodium/randombytes.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <chrono>
#include <string_view>
#include <sys/socket.h>
#include <sys/time.h>
#include <vector>

extern "C" {
int sceNetSocket(const char *, int, int, int);
int sceNetConnect(int, const void *, unsigned int);
int sceNetSend(int, const void *, std::size_t, int);
int sceNetSocketClose(int);
int sceNetShutdown(int, int);
int sceNetSetsockopt(int, int, int, const void *, unsigned int);
int sceNetInetPton(int, const char *, void *);
int sceNetHtons(int);
int sceKernelUsleep(std::uint32_t);
extern const unsigned char kfc_resident_store_broker_elf[];
extern const unsigned char kfc_resident_store_broker_elf_end[];
}

namespace homebrew_tab {
namespace {

struct SceAddress {
  std::uint8_t length = 16;
  std::uint8_t family = 2;
  std::uint16_t port = 0;
  std::uint32_t address = 0;
  std::uint16_t virtual_port = 0;
  char padding[6]{};
};

// The Store worker is the only caller. A completed ELF send can outlive the
// launcher's initial account-query window; keep its key briefly so the next
// worker retry can adopt that exact launch after a fresh KFCQA reply.
StorePendingHelperLaunch pending_launch;

class ScopedProbeTimeout final {
public:
  explicit ScopedProbeTimeout(StoreResidentIo &io) : io_(io),
      previous_(io.exchange_timeout_seconds(2)) {}
  ~ScopedProbeTimeout() {
    if (previous_) (void)io_.exchange_timeout_seconds(previous_);
  }
  ScopedProbeTimeout(const ScopedProbeTimeout &) = delete;
  ScopedProbeTimeout &operator=(const ScopedProbeTimeout &) = delete;
private:
  StoreResidentIo &io_;
  unsigned previous_;
};

bool pinned_helper(std::size_t size) {
  if (size < 4096 || size > KFC_HANDOFF_MAX_ELF_BYTES) return false;
  self_update_sha256 hash{};
  std::array<std::uint8_t, 32> actual{};
  self_update_sha256_start(&hash);
  self_update_sha256_add(&hash, kfc_resident_store_broker_elf, size);
  self_update_sha256_finish(&hash, actual.data());
  std::uint8_t difference = 0;
  for (std::size_t i = 0; i < actual.size(); ++i)
    difference |= actual[i] ^ kfc_resident_helper_sha256[i];
  kfc_handoff_scrub(actual.data(), actual.size());
  kfc_handoff_scrub(&hash, sizeof(hash));
  return difference == 0;
}

bool send_to_loader(const std::uint8_t *bytes, std::size_t size) {
  const int fd = sceNetSocket("KFC Store helper launch", 2, 1, 6);
  if (fd < 0) return false;
  const timeval timeout{5, 0};
  bool okay = sceNetSetsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                               &timeout, sizeof(timeout)) >= 0;
  SceAddress target;
  target.port = static_cast<std::uint16_t>(sceNetHtons(9021));
  if (okay) okay = sceNetInetPton(2, "127.0.0.1", &target.address) >= 0 &&
                   sceNetConnect(fd, &target, sizeof(target)) >= 0;
  std::size_t offset = 0;
  while (okay && offset < size) {
    const int sent = sceNetSend(fd, bytes + offset, size - offset, 0);
    if (sent <= 0) okay = false;
    else offset += static_cast<std::size_t>(sent);
  }
  if (okay) okay = sceNetShutdown(fd, 1) >= 0;
  (void)sceNetSocketClose(fd);
  return okay;
}

bool launch_pinned_helper(StoreResidentIo &io,
                          std::array<std::uint8_t, 32> *action_key_out) {
  const std::size_t size = static_cast<std::size_t>(
      kfc_resident_store_broker_elf_end - kfc_resident_store_broker_elf);
  if (!pinned_helper(size) || sodium_init() < 0) return false;
  std::array<std::uint8_t, 32> nonce{};
  std::array<std::uint8_t, 32> candidate_key{};
  randombytes_buf(nonce.data(), nonce.size());
  if (action_key_out)
    kfc_handoff_device_install_action_key(nonce.data(), candidate_key.data());
  std::vector<std::uint8_t> elf(kfc_resident_store_broker_elf,
                                kfc_resident_store_broker_elf_end);
  const bool patched = kfc_handoff_patch_elf_nonce(
      elf.data(), elf.size(), nonce.data()) != 0;
  kfc_handoff_scrub(nonce.data(), nonce.size());
  const bool sent = patched && send_to_loader(elf.data(), elf.size());
  kfc_handoff_scrub(elf.data(), elf.size());
  if (sent) {
    if (action_key_out && !pending_launch.remember(candidate_key,
            StorePendingHelperLaunch::Clock::now())) {
      kfc_handoff_scrub(candidate_key.data(), candidate_key.size());
      return false;
    }
    // Give the helper a brief chance to start. Pairing restoration can take
    // longer; the worker will retry KFCQA against the pending launch.
    (void)sceKernelUsleep(500000);
    if (fetch_store_account_state(io).result == StoreResidentResult::ready) {
      const bool key_ready = !action_key_out ||
          pending_launch.take_after_account_reply(true,
              StorePendingHelperLaunch::Clock::now(), *action_key_out);
      kfc_handoff_scrub(candidate_key.data(), candidate_key.size());
      return key_ready;
    }
  }
  kfc_handoff_scrub(candidate_key.data(), candidate_key.size());
  return false;
}

} // namespace

bool store_resident_helper_launch_pending() {
  return pending_launch.pending(StorePendingHelperLaunch::Clock::now());
}

bool ensure_store_resident_helper(StoreResidentIo &io) {
  ScopedProbeTimeout probe_timeout(io);
  if (fetch_store_account_state(io).result == StoreResidentResult::ready)
    return true;
  if (pending_launch.pending(StorePendingHelperLaunch::Clock::now()))
    return false;
  return launch_pinned_helper(io, nullptr);
}

StoreResidentLaunchKeyResult ensure_store_resident_helper_with_private_key(
    StoreResidentIo &io, std::array<std::uint8_t, 32> &action_key_out) {
  ScopedProbeTimeout probe_timeout(io);
  kfc_handoff_scrub(action_key_out.data(), action_key_out.size());
  const bool awaiting =
      pending_launch.pending(StorePendingHelperLaunch::Clock::now());
  const bool account_ready = fetch_store_account_state(io).result ==
      StoreResidentResult::ready;
  if (account_ready) {
    if (awaiting && pending_launch.take_after_account_reply(true,
            StorePendingHelperLaunch::Clock::now(), action_key_out))
      return StoreResidentLaunchKeyResult::fresh_launch_with_key;
    return StoreResidentLaunchKeyResult::preexisting_without_key;
  }
  if (awaiting) return StoreResidentLaunchKeyResult::failed;
  if (!launch_pinned_helper(io, &action_key_out))
    return StoreResidentLaunchKeyResult::failed;
  std::uint8_t key_any = 0;
  for (std::uint8_t byte : action_key_out) key_any |= byte;
  if (!key_any) return StoreResidentLaunchKeyResult::failed;
  return StoreResidentLaunchKeyResult::fresh_launch_with_key;
}

} // namespace homebrew_tab
