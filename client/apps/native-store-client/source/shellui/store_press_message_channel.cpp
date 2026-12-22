#include "store_press_message_channel.hpp"

#include "store_executor_name.hpp"
#include "store_install_phase_journal.hpp"

#include <cstring>
#include <limits>

namespace homebrew_tab {
namespace {

constexpr std::string_view prefix = "kfcsi3|";
constexpr std::string_view old_prefix = "kfcsi2|";
constexpr std::string_view ready_prefix = "kfcir1|";
constexpr std::string_view diagnostic_prefix = "kfcsg1|";
constexpr std::string_view product_prefix = "KF0000-KFCB00000_00-";
constexpr int message_length = 73;
constexpr int ready_message_length = 56;
constexpr int diagnostic_message_length = 41;

int lower_hex(std::uint16_t ch) {
  if (ch >= '0' && ch <= '9') return static_cast<int>(ch - '0');
  if (ch >= 'a' && ch <= 'f') return static_cast<int>(ch - 'a') + 10;
  return -1;
}

std::uint16_t expected_epoch_hex(std::uint64_t epoch, unsigned index) {
  static constexpr char hex[] = "0123456789abcdef";
  return static_cast<std::uint16_t>(
      hex[(epoch >> ((15 - index) * 4)) & 15]);
}

bool starts_with_prefix(const std::uint16_t *message, int length,
                        std::string_view expected = prefix) {
  if (!message || length < static_cast<int>(expected.size())) return false;
  for (std::size_t i = 0; i < expected.size(); ++i)
    if (message[i] != static_cast<std::uint16_t>(expected[i])) return false;
  return true;
}

} // namespace

StorePressMessageChannel::~StorePressMessageChannel() { disarm(); }

bool StorePressMessageChannel::arm(const StoreInstallBridge &bridge,
                                   std::string_view executor_name) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (armed_ || !bridge.epoch() || !is_store_executor(executor_name))
    return false;
  std::array<char, 33> capability{};
  if (!bridge.press_message_capability(capability)) return false;
  capability_ = capability;
  kfc_handoff_scrub(capability.data(), capability.size());
  executor_name_ = executor_name;
  epoch_ = bridge.epoch();
  last_sequence_ = 0;
  pending_ = false;
  ready_reported_ = false;
  armed_ = true;
  return true;
}

StorePressMessageResult StorePressMessageChannel::push_message_utf16(
    const std::uint16_t *message, int length,
    std::uint64_t *ready_epoch) {
  if (ready_epoch) *ready_epoch = 0;
  if (starts_with_prefix(message, length, diagnostic_prefix)) {
    // Read-only action-gate telemetry. This marker cannot authorize a press.
    // Swallow malformed reserved messages so the capability never reaches logs.
    if (length != diagnostic_message_length || message[39] != '|' ||
        message[40] < '0' || message[40] > '7')
      return StorePressMessageResult::rejected;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!armed_) return StorePressMessageResult::rejected;
    std::uint16_t difference = 0;
    for (unsigned i = 0; i < 32; ++i)
      difference |= message[7 + i] ^
                    static_cast<std::uint16_t>(capability_[i]);
    if (difference) return StorePressMessageResult::rejected;
    if (diagnostic_count_ < std::numeric_limits<std::uint64_t>::max())
      ++diagnostic_count_;
    last_diagnostic_reason_ = static_cast<unsigned>(message[40] - '0');
    return StorePressMessageResult::diagnostic;
  }
  if (starts_with_prefix(message, length, ready_prefix)) {
    // Swallow every reserved marker, including malformed attempts. The
    // capability is derived from this bridge epoch and never logged.
    if (length != ready_message_length || message[39] != '|')
      return StorePressMessageResult::rejected;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!armed_ || pending_ || dispatching_ || ready_reported_)
      return StorePressMessageResult::rejected;
    std::uint16_t difference = 0;
    for (unsigned i = 0; i < 32; ++i)
      difference |= message[7 + i] ^
                    static_cast<std::uint16_t>(capability_[i]);
    for (unsigned i = 0; i < 16; ++i)
      difference |= message[40 + i] ^ expected_epoch_hex(epoch_, i);
    if (difference) return StorePressMessageResult::rejected;
    ready_reported_ = true;
    if (ready_epoch) *ready_epoch = epoch_;
    return StorePressMessageResult::observer_ready;
  }
  const bool current_press = starts_with_prefix(message, length);
  const bool old_press = starts_with_prefix(message, length, old_prefix);
  if (!current_press && !old_press)
    return StorePressMessageResult::unrelated;
  // Swallow even malformed or old-version KFC markers so no capability
  // reaches ordinary logs. Only the current fixed-width marker can enqueue.
  std::lock_guard<std::mutex> lock(mutex_);
  if (press_seen_ < std::numeric_limits<std::uint64_t>::max()) ++press_seen_;
  const auto reject = [this](unsigned reason) {
    if (press_rejected_ < std::numeric_limits<std::uint64_t>::max())
      ++press_rejected_;
    last_press_reject_reason_ = reason;
    return StorePressMessageResult::rejected;
  };
  if (!current_press || length != message_length || message[39] != '|' ||
      message[56] != '|') return reject(1); // version/shape
  if (!armed_) return reject(2);
  if (pending_ || dispatching_) return reject(3);
  std::uint16_t difference = 0;
  for (unsigned i = 0; i < 32; ++i)
    difference |= message[7 + i] ^
                  static_cast<std::uint16_t>(capability_[i]);
  if (difference) return reject(4); // capability
  Ticket ticket;
  std::memcpy(ticket.product_id.data(), product_prefix.data(),
              product_prefix.size());
  for (unsigned i = 0; i < 16; ++i) {
    const std::uint16_t ch = message[40 + i];
    if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')))
      return reject(5); // product suffix
    ticket.product_id[20 + i] = static_cast<char>(ch);
  }
  std::uint64_t sequence = 0;
  for (unsigned i = 0; i < 16; ++i) {
    const int digit = lower_hex(message[57 + i]);
    if (digit < 0) return reject(6); // sequence encoding
    sequence = (sequence << 4) | static_cast<unsigned>(digit);
  }
  if (!sequence || sequence <= last_sequence_)
    return reject(7); // replay or backward clock
  ticket.epoch = epoch_;
  ticket.sequence = sequence;
  ticket.observed_at = std::chrono::steady_clock::now();
  ticket_ = ticket;
  last_sequence_ = sequence;
  pending_ = true;
  if (press_queued_ < std::numeric_limits<std::uint64_t>::max())
    ++press_queued_;
  last_press_reject_reason_ = 0;
  changed_.notify_one();
  return StorePressMessageResult::queued;
}

StoreInstallOutcome StorePressMessageChannel::dispatch_pending(
    StoreResidentIo &io, StoreInstallBridge &bridge,
    StorePressNativeCorroborator *native,
    std::string *dispatched_product_id) {
  if (dispatched_product_id) dispatched_product_id->clear();
  Ticket ticket;
  std::string executor;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!armed_ || !pending_ || dispatching_)
      return StoreInstallOutcome::unauthorized_action;
    ticket = ticket_;
    executor = executor_name_;
    kfc_handoff_scrub(ticket_.product_id.data(), ticket_.product_id.size());
    ticket_.epoch = 0;
    ticket_.sequence = 0;
    ticket_.observed_at = {};
    pending_ = false;
    dispatching_ = true;
  }
  const std::string_view id(ticket.product_id.data(), 36);
  write_store_install_phase(1); // marker dequeued; before corroboration
  if (!native || !native->corroborate(id, ticket.epoch, ticket.sequence,
                                     ticket.observed_at)) {
    write_store_install_phase(8); // action refused without KFCQI
    kfc_handoff_scrub(ticket.product_id.data(), ticket.product_id.size());
    finish_dispatch();
    return StoreInstallOutcome::unauthorized_action;
  }
  // Sign-out or helper replacement can disarm this channel while native
  // consent is open. Never send KFCQI after that lifecycle change.
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!armed_ || !dispatching_ || epoch_ != ticket.epoch) {
      kfc_handoff_scrub(ticket.product_id.data(), ticket.product_id.size());
      return StoreInstallOutcome::unauthorized_action;
    }
  }
  if (dispatched_product_id) *dispatched_product_id = id;
  const std::string detail = StoreInstallBridge::detail_view_id(id);
  const std::string component = StoreInstallBridge::install_component_id(id);
  const std::string confirmation =
      StoreInstallBridge::confirmation_view_id(id);
  StoreInstallPress press;
  press.source = StorePressSource::pinned_store_content_on_action;
  press.executor_name = executor;
  press.active_view_id = detail;
  press.component_id = component;
  press.model_type = "BUTTON_OR_TEXT";
  press.layout_type = "BUTTON";
  press.action_type = "NAVIGATE";
  press.action_target_type = "EMS_VIEW";
  press.action_target = confirmation;
  press.synthetic_product_id = id;
  press.action_count = 1;
  press.bridge_epoch = ticket.epoch;
  press.native_press_sequence = ticket.sequence;
  // The corroborator has already checked the original marker's 5-second
  // freshness. Record the time of the final native check for the bridge.
  if (!native->recheck_current_store()) {
    write_store_install_phase(8); // scene/user changed before KFCQI
    kfc_handoff_scrub(ticket.product_id.data(), ticket.product_id.size());
    finish_dispatch();
    return StoreInstallOutcome::unauthorized_action;
  }
  press.observed_at = std::chrono::steady_clock::now();
  write_store_install_phase(6); // about to issue KFCQI
  const StoreInstallOutcome outcome =
      bridge.request_from_native_press(io, press);
  write_store_install_phase(7); // KFCQI call returned
  kfc_handoff_scrub(ticket.product_id.data(), ticket.product_id.size());
  finish_dispatch();
  if (!bridge.epoch()) disarm();
  return outcome;
}

bool StorePressMessageChannel::capture_pending_intent(
    StoreResidentIo &io, StoreInstallBridge &bridge,
    StorePressNativeCorroborator &native,
    StoreVerifiedInstallIntent &intent,
    std::uint64_t *handled_sequence) {
  intent = {};
  if (handled_sequence) *handled_sequence = 0;
  Ticket ticket;
  std::string executor;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!armed_ || !pending_ || dispatching_) return false;
    ticket = ticket_;
    if (handled_sequence) *handled_sequence = ticket.sequence;
    executor = executor_name_;
    kfc_handoff_scrub(ticket_.product_id.data(), ticket_.product_id.size());
    ticket_.epoch = ticket_.sequence = 0;
    ticket_.observed_at = {};
    pending_ = false;
    dispatching_ = true;
  }
  const std::string_view id(ticket.product_id.data(), 36);
  std::string title;
  int user_id = -1;
  write_store_install_phase(1);
  const bool corroborated = native.corroborate_queued_intent(id,
      ticket.epoch, ticket.sequence, ticket.observed_at, title, user_id);
  bool still_armed = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    still_armed = armed_ && dispatching_ && epoch_ == ticket.epoch;
  }
  bool admitted = false;
  if (corroborated && still_armed && native.recheck_current_store() &&
      bridge.refresh_authenticated_projection(io)) {
    const std::string detail = StoreInstallBridge::detail_view_id(id);
    const std::string component = StoreInstallBridge::install_component_id(id);
    const std::string confirmation =
        StoreInstallBridge::confirmation_view_id(id);
    StoreInstallPress press;
    press.source = StorePressSource::pinned_store_content_on_action;
    press.executor_name = executor;
    press.active_view_id = detail;
    press.component_id = component;
    press.model_type = "BUTTON_OR_TEXT";
    press.layout_type = "BUTTON";
    press.action_type = "NAVIGATE";
    press.action_target_type = "EMS_VIEW";
    press.action_target = confirmation;
    press.synthetic_product_id = id;
    press.action_count = 1;
    press.bridge_epoch = ticket.epoch;
    press.native_press_sequence = ticket.sequence;
    press.observed_at = std::chrono::steady_clock::now();
    admitted = bridge.admit_verified_press(press);
    if (admitted) {
      intent.product_id = id;
      intent.title = std::move(title);
      intent.user_id = user_id;
      intent.bridge_epoch = ticket.epoch;
      intent.sequence = ticket.sequence;
    }
  }
  kfc_handoff_scrub(ticket.product_id.data(), ticket.product_id.size());
  finish_dispatch();
  return admitted;
}

bool StorePressMessageChannel::wait_for_pending(
    std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock(mutex_);
  changed_.wait_for(lock, timeout, [this] {
    return (pending_ && !dispatching_) || !armed_;
  });
  return armed_ && pending_ && !dispatching_;
}

void StorePressMessageChannel::finish_dispatch() {
  std::lock_guard<std::mutex> lock(mutex_);
  dispatching_ = false;
  changed_.notify_all();
}

bool StorePressMessageChannel::armed_for_epoch(std::uint64_t epoch) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return epoch != 0 && armed_ && epoch_ == epoch;
}

StorePressDiagnosticSnapshot StorePressMessageChannel::diagnostic_snapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return {diagnostic_count_, last_diagnostic_reason_, press_seen_,
          press_queued_, press_rejected_, last_press_reject_reason_,
          last_sequence_, pending_, dispatching_};
}

void StorePressMessageChannel::disarm() {
  std::lock_guard<std::mutex> lock(mutex_);
  kfc_handoff_scrub(capability_.data(), capability_.size());
  kfc_handoff_scrub(ticket_.product_id.data(), ticket_.product_id.size());
  ticket_.epoch = 0;
  ticket_.sequence = 0;
  ticket_.observed_at = {};
  executor_name_.clear();
  epoch_ = 0;
  last_sequence_ = 0;
  armed_ = false;
  pending_ = false;
  dispatching_ = false;
  ready_reported_ = false;
  changed_.notify_all();
}

} // namespace homebrew_tab
