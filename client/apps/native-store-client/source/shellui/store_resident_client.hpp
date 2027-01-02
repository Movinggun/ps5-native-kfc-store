#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace homebrew_tab {

enum class StoreResidentResult {
  ready,
  unavailable,
  io_error,
  invalid_frame,
  oversized_frame,
  service_error,
  unsafe_projection,
};

struct StoreResidentReply {
  StoreResidentResult result = StoreResidentResult::unavailable;
  // Only the helper's Store-safe subtree can appear here.
  std::string projection;
  unsigned product_count = 0;
  // Validated Store-safe UUID only; never a native package selection.
  std::string category_id;
};

struct StoreResidentStatus {
  StoreResidentResult result = StoreResidentResult::unavailable;
  bool ready = false;
  bool install_enabled = false;
  // Validated native broker state and bounded progress. No package ID, job
  // ID, URL, ticket, bearer, or helper content ID crosses this status path.
  std::string state;
  std::uint64_t downloaded_bytes = 0;
  std::uint64_t total_bytes = 0;
  // Optional public synthetic ID. Present only when the broker corroborates
  // an active native transfer against its exact content ID.
  std::string active_store_product_id;
  // Synthetic IDs only. A listed previously completed base package has a
  // fresh, authoritative absent-title observation from the native helper.
  std::vector<std::string> reinstallable_product_ids;
};

struct StoreResidentProductAbsence {
  StoreResidentResult result = StoreResidentResult::unavailable;
  bool reinstallable = false;
};

enum class StoreAccountState { signed_out, pending, signed_in, error };
struct StoreResidentAccount {
  StoreResidentResult result = StoreResidentResult::unavailable;
  StoreAccountState state = StoreAccountState::signed_out;
  // Display-only fields. Device secret and bearer never cross this channel.
  std::string console_id;
  std::string code;
  std::string verification_uri;
  std::string expires_at;
  std::string reason;
};

struct StoreResidentQueue {
  StoreResidentResult result = StoreResidentResult::unavailable;
  // Validated, bounded display data only. This contains synthetic product IDs
  // and status numbers; no account bearer, package ID, job ID, URL or path.
  std::string json;
};

struct StoreResidentSaved {
  StoreResidentResult result = StoreResidentResult::unavailable;
  // Bounded synthetic product IDs only; product names/art come from the
  // separately validated current Store projection.
  std::string json;
};

class StoreResidentIo {
public:
  virtual ~StoreResidentIo() = default;
  virtual int connect_loopback() = 0;
  virtual int send_bytes(int fd, const void *data, std::size_t size) = 0;
  virtual int recv_bytes(int fd, void *data, std::size_t size) = 0;
  virtual void close_socket(int fd) = 0;
  // The Install request may wait for a synchronous native AppInstUtil result.
  // Extend only its connected socket after the challenge, before proof send.
  virtual bool set_install_reply_timeout(int, unsigned) { return true; }
  // The launcher can shorten only its liveness probes; the prior timeout is
  // returned for restoration. Other I/O implementations may ignore this.
  virtual unsigned exchange_timeout_seconds(unsigned) { return 0; }
};

// Worker-thread only. The fixed five-byte query cannot register a session,
// stop the helper, or submit an install. The reply is never logged.
// KFCQP may return a public guest preview and is for visual browsing only.
StoreResidentReply fetch_store_safe_projection(StoreResidentIo &io);
// KFCQR is a distinct helper operation: it returns only a fresh authenticated
// broker projection and never falls back to the public preview.
StoreResidentReply fetch_store_authenticated_projection(StoreResidentIo &io);
StoreResidentStatus fetch_store_resident_status(StoreResidentIo &io);
// A targeted, read-only native re-probe immediately before a same-product
// reinstall. Unknown, malformed, or unavailable replies fail closed.
StoreResidentProductAbsence fetch_store_product_absence(
    StoreResidentIo &io, std::string_view synthetic_product_id);
StoreResidentAccount fetch_store_account_state(StoreResidentIo &io);
StoreResidentQueue fetch_store_queue(StoreResidentIo &io);
StoreResidentSaved fetch_store_saved(StoreResidentIo &io);

// The PS5 adapter uses only sceNet* and the fixed 127.0.0.1:19179 address.
class Ps5StoreResidentIo final : public StoreResidentIo {
public:
  explicit Ps5StoreResidentIo(unsigned timeout_seconds = 25) noexcept
      : timeout_seconds_(timeout_seconds) {}
  int connect_loopback() override;
  int send_bytes(int fd, const void *data, std::size_t size) override;
  int recv_bytes(int fd, void *data, std::size_t size) override;
  void close_socket(int fd) override;
  bool set_install_reply_timeout(int fd, unsigned seconds) override;
  unsigned exchange_timeout_seconds(unsigned seconds) override {
    const unsigned previous = timeout_seconds_;
    timeout_seconds_ = seconds;
    return previous;
  }
private:
  unsigned timeout_seconds_;
};

} // namespace homebrew_tab
