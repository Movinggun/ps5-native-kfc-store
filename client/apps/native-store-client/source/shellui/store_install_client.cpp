#include "store_install_client.hpp"

#include "../../../kfc-store-broker/include/session_handoff_protocol.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstring>
#include <string>
#include <string_view>

namespace homebrew_tab {
namespace {

// The downstream AppInstUtil exchange alone can wait 120 seconds. Leave
// room for the catalog/ticket requests before it and the rejection reply.
constexpr unsigned install_reply_seconds = 240;
constexpr auto max_exchange = std::chrono::seconds(install_reply_seconds);
constexpr std::size_t max_reply = 128;
constexpr std::string_view product_prefix = "KF0000-KFCB00000_00-";

struct SocketGuard {
  StoreResidentIo &io;
  int fd;
  ~SocketGuard() { if (fd >= 0) io.close_socket(fd); }
};

bool valid_id(std::string_view id) {
  if (id.size() != 36 || id.substr(0, product_prefix.size()) != product_prefix)
    return false;
  for (char ch : id.substr(product_prefix.size()))
    if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')))
      return false;
  return true;
}

bool nonzero_key(const std::uint8_t key[32]) {
  if (!key) return false;
  std::uint8_t any = 0;
  for (unsigned i = 0; i < 32; ++i) any |= key[i];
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

StoreInstallOutcome parse_state(std::string_view body, bool before_challenge,
                                StoreInstallDiagnostic *diagnostic) {
  constexpr std::string_view prefix = "{\"state\":\"";
  if (body.size() < prefix.size() + 3 ||
      body.substr(0, prefix.size()) != prefix)
    return StoreInstallOutcome::invalid_frame;
  const auto state_end = body.find('"', prefix.size());
  if (state_end == std::string_view::npos)
    return StoreInstallOutcome::invalid_frame;
  const std::string_view state =
      body.substr(prefix.size(), state_end - prefix.size());
  const std::string_view tail = body.substr(state_end + 1);
  int native_result = 0;
  bool native_result_present = false;
  if (tail != "}") {
    constexpr std::string_view native_prefix = ",\"nativeResult\":";
    if (state != "installer_rejected" ||
        tail.size() <= native_prefix.size() + 1 ||
        tail.substr(0, native_prefix.size()) != native_prefix ||
        tail.back() != '}') return StoreInstallOutcome::invalid_frame;
    const std::string_view number = tail.substr(native_prefix.size(),
                                                tail.size() - native_prefix.size() - 1);
    const auto parsed = std::from_chars(number.data(),
                                        number.data() + number.size(), native_result);
    if (parsed.ec != std::errc{} ||
        parsed.ptr != number.data() + number.size())
      return StoreInstallOutcome::invalid_frame;
    native_result_present = true;
  }
  if (state == "disabled" || state == "not_signed_in")
    return StoreInstallOutcome::helper_disabled;
  if (state == "invalid_id" || state == "unauthorized")
    return StoreInstallOutcome::helper_refused;
  if (state == "catalog_unavailable") {
    // Only the post-proof helper reply proves that catalog validation failed
    // before AppInstUtil was called. A pre-challenge reply has no such proof.
    if (before_challenge) return StoreInstallOutcome::helper_refused;
    if (diagnostic) diagnostic->rejection_reason =
        StoreInstallRejectionReason::catalog_unavailable;
    return StoreInstallOutcome::rejected;
  }
  if (before_challenge) return StoreInstallOutcome::invalid_frame;
  if (state == "accepted") return StoreInstallOutcome::accepted;
  if (state == "busy") return StoreInstallOutcome::busy;
  if (state == "uncertain") return StoreInstallOutcome::uncertain;
  if (state == "completed") return StoreInstallOutcome::completed;
  if (state == "invalid_ticket" || state == "installer_unavailable" ||
      state == "installer_rejected" || state == "package_unavailable") {
    if (diagnostic) {
      diagnostic->rejection_reason = state == "invalid_ticket" ?
          StoreInstallRejectionReason::invalid_ticket :
          state == "installer_unavailable" ?
          StoreInstallRejectionReason::installer_unavailable :
          state == "installer_rejected" ?
          StoreInstallRejectionReason::installer_rejected :
          StoreInstallRejectionReason::package_unavailable;
      diagnostic->native_result_present = native_result_present;
      diagnostic->native_result = native_result;
    }
    return StoreInstallOutcome::rejected;
  }
  if (state == "failed" || state == "canceled")
    return StoreInstallOutcome::failed;
  return StoreInstallOutcome::invalid_frame;
}

StoreInstallOutcome read_state(StoreResidentIo &io, int fd,
    std::chrono::steady_clock::time_point started,
    const std::uint8_t first_four[4], bool before_challenge,
    StoreInstallDiagnostic *diagnostic) {
  if (std::memcmp(first_four, "KFC2", 4) != 0)
    return StoreInstallOutcome::invalid_frame;
  std::uint8_t size_bytes[4]{};
  if (!recv_exact(io, fd, size_bytes, sizeof(size_bytes), started))
    return StoreInstallOutcome::io_error;
  const std::uint32_t size =
      (static_cast<std::uint32_t>(size_bytes[0]) << 24) |
      (static_cast<std::uint32_t>(size_bytes[1]) << 16) |
      (static_cast<std::uint32_t>(size_bytes[2]) << 8) | size_bytes[3];
  if (size < 14 || size > max_reply)
    return StoreInstallOutcome::invalid_frame;
  std::array<char, max_reply> body{};
  if (!recv_exact(io, fd, body.data(), size, started))
    return StoreInstallOutcome::io_error;
  return parse_state(std::string_view(body.data(), size), before_challenge,
                     diagnostic);
}

} // namespace

StoreInstallOutcome request_store_install_from_verified_action(
    StoreResidentIo &io, VerifiedStoreInstallAction action,
    std::string_view synthetic_id, const std::uint8_t action_key[32],
    StoreInstallDiagnostic *diagnostic) {
  if (diagnostic) *diagnostic = {};
  if (!action.original_store_cta || !action.id_in_native_projection)
    return StoreInstallOutcome::unauthorized_action;
  if (!valid_id(synthetic_id)) return StoreInstallOutcome::invalid_id;
  if (!nonzero_key(action_key)) return StoreInstallOutcome::invalid_key;

  // This is only a freshness check; the helper revalidates its live session
  // and the per-action HMAC on the install connection.
  const StoreResidentStatus status = fetch_store_resident_status(io);
  if (status.result == StoreResidentResult::unavailable)
    return StoreInstallOutcome::helper_unavailable;
  if (status.result != StoreResidentResult::ready)
    return status.result == StoreResidentResult::io_error ?
        StoreInstallOutcome::io_error : StoreInstallOutcome::invalid_frame;
  if (!status.ready || !status.install_enabled)
    return StoreInstallOutcome::helper_disabled;

  // Change only this socket's timeout; status/liveness sockets retain their
  // short timeout. A delayed rejection must reach the existing Retry path.
  const unsigned previous_timeout =
      io.exchange_timeout_seconds(install_reply_seconds);
  const int fd = io.connect_loopback();
  (void)io.exchange_timeout_seconds(previous_timeout);
  if (fd < 0) return StoreInstallOutcome::helper_unavailable;
  SocketGuard socket{io, fd};
  const auto started = std::chrono::steady_clock::now();
  std::array<std::uint8_t, 42> request{{'K','F','C','Q','I',36}};
  std::memcpy(request.data() + 6, synthetic_id.data(), synthetic_id.size());
  if (!send_exact(io, fd, request.data(), request.size(), started))
    return StoreInstallOutcome::io_error;

  std::uint8_t prefix[4]{};
  if (!recv_exact(io, fd, prefix, sizeof(prefix), started))
    return StoreInstallOutcome::io_error;
  if (std::memcmp(prefix, "KFC2", 4) == 0)
    return read_state(io, fd, started, prefix, true, diagnostic);
  if (std::memcmp(prefix, "KFIC", 4) != 0)
    return StoreInstallOutcome::invalid_frame;
  std::uint8_t challenge[32]{};
  std::uint8_t proof[32]{};
  if (!recv_exact(io, fd, challenge, sizeof(challenge), started)) {
    kfc_handoff_scrub(challenge, sizeof(challenge));
    return StoreInstallOutcome::io_error;
  }
  const bool proof_ready = kfc_handoff_install_action_proof(
      action_key, synthetic_id.data(), synthetic_id.size(), challenge, proof);
  kfc_handoff_scrub(challenge, sizeof(challenge));
  if (!proof_ready) {
    kfc_handoff_scrub(proof, sizeof(proof));
    return StoreInstallOutcome::invalid_frame;
  }
  const bool sent = send_exact(io, fd, proof, sizeof(proof), started);
  kfc_handoff_scrub(proof, sizeof(proof));
  // Once any proof bytes may have reached the helper, a lost response cannot
  // establish that the installer did not start. The caller must reconcile
  // native status instead of offering an automatic retry.
  if (!sent) return StoreInstallOutcome::uncertain;
  if (!recv_exact(io, fd, prefix, sizeof(prefix), started))
    return StoreInstallOutcome::uncertain;
  const StoreInstallOutcome outcome =
      read_state(io, fd, started, prefix, false, diagnostic);
  return outcome == StoreInstallOutcome::io_error ||
                 outcome == StoreInstallOutcome::invalid_frame ?
      StoreInstallOutcome::uncertain : outcome;
}

} // namespace homebrew_tab
