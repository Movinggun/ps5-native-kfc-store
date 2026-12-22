#include "store_device_install_enable.hpp"

#include "../../../kfc-store-broker/include/session_handoff_protocol.h"

#include <array>
#include <chrono>
#include <cstring>

namespace homebrew_tab {
namespace {

constexpr auto max_exchange = std::chrono::seconds(30);
constexpr std::array<std::uint8_t, 32> ota_digest = {
    0x88, 0xde, 0xdc, 0xf2, 0x3c, 0x9a, 0xd6, 0x01,
    0xa6, 0x5b, 0xa4, 0xe7, 0xaa, 0xbc, 0xee, 0x8b,
    0x10, 0xad, 0x5c, 0x1a, 0xbe, 0xf0, 0x75, 0x1d,
    0xba, 0x48, 0x26, 0x1e, 0x53, 0x4f, 0x31, 0xfb};

struct SocketGuard {
  StoreResidentIo &io;
  int fd;
  ~SocketGuard() { if (fd >= 0) io.close_socket(fd); }
};

bool nonzero(std::span<const std::uint8_t, 32> value) {
  std::uint8_t any = 0;
  for (std::uint8_t ch : value) any |= ch;
  return any != 0;
}

bool send_exact(StoreResidentIo &io, int fd, const void *bytes,
                std::size_t size, std::chrono::steady_clock::time_point start) {
  const auto *cursor = static_cast<const std::uint8_t *>(bytes);
  while (size) {
    if (std::chrono::steady_clock::now() - start > max_exchange) return false;
    const int sent = io.send_bytes(fd, cursor, size);
    if (sent <= 0 || static_cast<std::size_t>(sent) > size) return false;
    cursor += sent;
    size -= static_cast<std::size_t>(sent);
  }
  return true;
}

bool recv_exact(StoreResidentIo &io, int fd, void *bytes,
                std::size_t size, std::chrono::steady_clock::time_point start) {
  auto *cursor = static_cast<std::uint8_t *>(bytes);
  while (size) {
    if (std::chrono::steady_clock::now() - start > max_exchange) return false;
    const int got = io.recv_bytes(fd, cursor, size);
    if (got <= 0 || static_cast<std::size_t>(got) > size) return false;
    cursor += got;
    size -= static_cast<std::size_t>(got);
  }
  return true;
}

} // namespace

bool valid_store_device_enable_evidence(
    const StoreDeviceEnableEvidence &evidence) {
  if (!evidence.native_confirmation_verified ||
      !evidence.native_store_foreground_verified) return false;
  if (evidence.mode == KFC_DEVICE_INSTALL_MODE_EXACT_HBC)
    return evidence.active_hbc_sha256 == ota_digest;
  if (evidence.mode == KFC_DEVICE_INSTALL_MODE_SHAPE_AND_NATIVE_CONFIRM)
    return evidence.shape_mode_opted_in &&
           evidence.active_hbc_sha256 == std::array<std::uint8_t, 32>{};
  return false;
}

StoreDeviceEnableOutcome enable_store_device_install(
    StoreResidentIo &io, std::span<const std::uint8_t, 32> action_key,
    const StoreDeviceEnableEvidence &evidence) {
  if (!valid_store_device_enable_evidence(evidence))
    return StoreDeviceEnableOutcome::invalid_gate;
  if (!nonzero(action_key)) return StoreDeviceEnableOutcome::invalid_key;
  const int fd = io.connect_loopback();
  if (fd < 0) return StoreDeviceEnableOutcome::helper_unavailable;
  SocketGuard socket{io, fd};
  const auto started = std::chrono::steady_clock::now();
  std::array<std::uint8_t, 37> request{{'K','F','S','2'}};
  request[4] = evidence.mode;
  std::memcpy(request.data() + 5, evidence.active_hbc_sha256.data(), 32);
  if (!send_exact(io, fd, request.data(), request.size(), started))
    return StoreDeviceEnableOutcome::io_error;
  std::uint8_t magic[4]{};
  if (!recv_exact(io, fd, magic, sizeof(magic), started))
    return StoreDeviceEnableOutcome::io_error;
  if (std::memcmp(magic, "KFA2", 4) == 0) {
    std::uint8_t accepted = 0;
    if (!recv_exact(io, fd, &accepted, 1, started) || accepted != 0)
      return StoreDeviceEnableOutcome::invalid_frame;
    return StoreDeviceEnableOutcome::helper_refused;
  }
  if (std::memcmp(magic, "KFE2", 4) != 0)
    return StoreDeviceEnableOutcome::invalid_frame;
  std::uint8_t challenge[32]{};
  std::uint8_t proof[32]{};
  if (!recv_exact(io, fd, challenge, sizeof(challenge), started))
    return StoreDeviceEnableOutcome::io_error;
  const bool valid = kfc_handoff_device_install_enable_proof(
      action_key.data(), challenge, evidence.mode,
      evidence.active_hbc_sha256.data(), proof) != 0;
  kfc_handoff_scrub(challenge, sizeof(challenge));
  if (!valid) {
    kfc_handoff_scrub(proof, sizeof(proof));
    return StoreDeviceEnableOutcome::invalid_frame;
  }
  const bool sent = send_exact(io, fd, proof, sizeof(proof), started);
  kfc_handoff_scrub(proof, sizeof(proof));
  if (!sent) return StoreDeviceEnableOutcome::uncertain;
  std::uint8_t result[5]{};
  if (!recv_exact(io, fd, result, sizeof(result), started))
    return StoreDeviceEnableOutcome::uncertain;
  if (std::memcmp(result, "KFA2", 4) != 0 || result[4] > 1)
    return StoreDeviceEnableOutcome::uncertain;
  if (result[4] == 0) return StoreDeviceEnableOutcome::helper_refused;
  const StoreResidentStatus status = fetch_store_resident_status(io);
  return status.result == StoreResidentResult::ready && status.ready &&
                 status.install_enabled ? StoreDeviceEnableOutcome::ready :
                 StoreDeviceEnableOutcome::uncertain;
}

} // namespace homebrew_tab
