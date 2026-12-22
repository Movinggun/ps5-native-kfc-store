#pragma once

#include "store_install_bridge.hpp"

#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StorePressMessageResult { unrelated, rejected, queued, observer_ready, diagnostic };

struct StorePressDiagnosticSnapshot {
  std::uint64_t count = 0;
  unsigned last_reason = 0;
  std::uint64_t press_seen = 0;
  std::uint64_t press_queued = 0;
  std::uint64_t press_rejected = 0;
  unsigned last_press_reject_reason = 0;
  std::uint64_t last_sequence = 0;
  bool pending = false;
  bool dispatching = false;
};

// Must be backed by an independent native input/view or OS confirmation
// channel. Store JavaScript cannot implement this interface: it knows the
// ConsoleLog capability and can forge an otherwise well-formed message.
class StorePressNativeCorroborator {
public:
  virtual ~StorePressNativeCorroborator() = default;
  virtual bool corroborate(std::string_view synthetic_product_id,
      std::uint64_t epoch, std::uint64_t sequence,
      std::chrono::steady_clock::time_point observed_at) = 0;
  // Recheck the independent native Store scene immediately before KFCQI.
  // A successful earlier check cannot authorize a press after focus changes.
  virtual bool recheck_current_store() = 0;
  // Queue admission occurs at the physical press, never when the download
  // later becomes idle. Implementations must return the authenticated title
  // and the foreground user whose Cross edge was consumed.
  virtual bool corroborate_queued_intent(std::string_view,
      std::uint64_t, std::uint64_t,
      std::chrono::steady_clock::time_point, std::string &, int &) {
    return false;
  }
  // A queued intent cannot be submitted after the title, user, or Store
  // foreground changes. This does not consume a second Cross edge.
  virtual bool revalidate_queued_intent(std::string_view,
      std::string_view, int) { return false; }
};

// Fixed, short ConsoleLog handoff from the pinned #1457 Store renderer shim.
// Its 128-bit message capability is derived from the private native action
// key but is never the key itself. Only push_message_utf16 runs on the Store
// JS thread; dispatch_pending runs on a native worker. This class is not
// linked into the current visual ELF.
class StorePressMessageChannel {
public:
  StorePressMessageChannel() = default;
  ~StorePressMessageChannel();
  StorePressMessageChannel(const StorePressMessageChannel &) = delete;
  StorePressMessageChannel &operator=(const StorePressMessageChannel &) = delete;

  bool arm(const StoreInstallBridge &bridge, std::string_view executor_name);
  StorePressMessageResult push_message_utf16(const std::uint16_t *message,
                                             int length,
                                             std::uint64_t *ready_epoch = nullptr);
  StoreInstallOutcome dispatch_pending(StoreResidentIo &io,
                                       StoreInstallBridge &bridge,
                                       StorePressNativeCorroborator *native = nullptr,
                                       std::string *dispatched_product_id = nullptr);
  // Consume one marker and physical Cross immediately, bind it to an exact
  // Store detail/title/user, and register its sequence with the bridge. This
  // does not send KFCQI; the native coordinator owns the bounded queue.
  bool capture_pending_intent(StoreResidentIo &io, StoreInstallBridge &bridge,
      StorePressNativeCorroborator &native,
      StoreVerifiedInstallIntent &intent,
      std::uint64_t *handled_sequence = nullptr);
  // A dedicated native dispatch thread waits here instead of sharing the
  // account/catalog worker's potentially long network and IME operations.
  bool wait_for_pending(std::chrono::milliseconds timeout);
  bool armed_for_epoch(std::uint64_t epoch) const;
  StorePressDiagnosticSnapshot diagnostic_snapshot() const;
  void disarm();

private:
  struct Ticket {
    std::array<char, 37> product_id{};
    std::uint64_t epoch = 0;
    std::uint64_t sequence = 0;
    std::chrono::steady_clock::time_point observed_at{};
  };

  mutable std::mutex mutex_;
  std::condition_variable changed_;
  std::array<char, 33> capability_{};
  std::string executor_name_;
  Ticket ticket_{};
  std::uint64_t epoch_ = 0;
  std::uint64_t last_sequence_ = 0;
  bool armed_ = false;
  bool ready_reported_ = false;
  bool pending_ = false;
  bool dispatching_ = false;
  std::uint64_t diagnostic_count_ = 0;
  unsigned last_diagnostic_reason_ = 0;
  std::uint64_t press_seen_ = 0;
  std::uint64_t press_queued_ = 0;
  std::uint64_t press_rejected_ = 0;
  unsigned last_press_reject_reason_ = 0;
  void finish_dispatch();
};

} // namespace homebrew_tab
