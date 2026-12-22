#pragma once

#include "store_native_login_adapters.hpp"
#include "store_press_message_channel.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <pthread.h>
#include <string>
#include <string_view>

namespace homebrew_tab {

// Production must resolve this from a measured native Store foreground
// callback, not from JS, a ConsoleLog message, or a stale cached view.
class StoreInstallForeground {
public:
  virtual ~StoreInstallForeground() = default;
  virtual bool is_current_store() = 0;
};

class StoreInstallConsentDialog {
public:
  virtual ~StoreInstallConsentDialog() = default;
  virtual bool confirm_exact_title(std::string_view title) = 0;
};

enum class StoreCrossPressResult { unavailable, unmatched, matched };

// The Store action marker is emitted by JavaScript and cannot prove a physical
// press. A production one-press path must also consume one recent native Cross
// edge from the foreground PS5 user. Failure is terminal for that action.
class StorePhysicalCrossEvidence {
public:
  virtual ~StorePhysicalCrossEvidence() = default;
  virtual StoreCrossPressResult consume_recent_cross(
      std::chrono::steady_clock::time_point action_at) = 0;
  virtual bool matched_user_still_current() = 0;
  virtual int matched_user_id() const { return -1; }
};

// Pure, testable edge reducer. It never accepts a held button at first sample,
// an edge from another user, or a Cross press outside the tightly bounded
// action/sampler scheduling window.
class StoreNativeCrossPressTracker final {
public:
  bool observe(int user, bool connected, std::uint32_t buttons,
      std::chrono::steady_clock::time_point sampled_at);
  StoreCrossPressResult consume(int user,
      std::chrono::steady_clock::time_point action_at,
      std::chrono::steady_clock::time_point checked_at);
  void reset();
  bool ready() const;

private:
  mutable std::mutex mutex_;
  std::chrono::steady_clock::time_point last_sample_{};
  std::chrono::steady_clock::time_point edge_at_{};
  int user_ = -1;
  bool ready_ = false;
  bool cross_held_ = false;
  bool edge_pending_ = false;
};

// Reads the foreground user's PS5 pad state on a dedicated, owned handle.
// The host build is inert. If a separate pad handle is unavailable, direct
// install fails closed rather than reading ShellUI's controller handle.
class StoreNativePadCrossEvidence final : public StorePhysicalCrossEvidence {
public:
  StoreNativePadCrossEvidence();
  ~StoreNativePadCrossEvidence() override;
  StoreNativePadCrossEvidence(const StoreNativePadCrossEvidence &) = delete;
  StoreNativePadCrossEvidence &operator=(const StoreNativePadCrossEvidence &) = delete;
  StoreCrossPressResult consume_recent_cross(
      std::chrono::steady_clock::time_point action_at) override;
  bool matched_user_still_current() override;
  int matched_user_id() const override {
    return matched_user_.load(std::memory_order_acquire);
  }
  std::string numeric_report() const;
  bool ready() const {
    return owned_handle_.load(std::memory_order_acquire) != 0 &&
        tracker_.ready();
  }

private:
  static void *thread_entry(void *self) noexcept;
  void sample_loop() noexcept;
  mutable std::mutex pad_mutex_;
  StoreNativeCrossPressTracker tracker_;
  pthread_t thread_{};
  std::atomic<bool> stop_{false};
  bool started_ = false;
  std::atomic<unsigned> open_ok_{0};
  std::atomic<unsigned> open_fail_{0};
  std::atomic<int> owned_handle_{0};
  std::atomic<int> owned_user_{-1};
  std::atomic<int> last_foreground_user_{-1};
  std::atomic<int> last_open_error_{0};
  std::atomic<int> last_read_error_{0};
  std::atomic<unsigned> foreground_query_fail_{0};
  std::atomic<unsigned> foreground_user_change_{0};
  std::atomic<unsigned> close_user_change_{0};
  std::atomic<unsigned> close_read_error_{0};
  std::atomic<unsigned> read_ok_{0};
  std::atomic<unsigned> read_fail_{0};
  std::atomic<unsigned> edges_{0};
  std::atomic<unsigned> matched_{0};
  std::atomic<unsigned> unmatched_{0};
  std::atomic<unsigned> unavailable_{0};
  std::atomic<int> matched_user_{-1};
};

// Legacy title-specific keyboard consent adapter for host tests and builds
// that deliberately construct the corroborator without physical evidence.
// Direct-install production rejects pad failures without opening this dialog.
class StoreInstallImeConsent final : public StoreInstallConsentDialog {
public:
  explicit StoreInstallImeConsent(StoreImePlatform &platform);
  ~StoreInstallImeConsent() override;
  bool confirm_exact_title(std::string_view title) override;

private:
  StoreImePlatform &platform_;
  std::array<std::uint16_t, 16> input_{};
};

// A ConsoleLog/renderer marker alone cannot install. This adapter checks the
// live native Store foreground, consumes a fresh physical Cross edge when
// configured, and verifies the exact product/title against authenticated
// helper projections twice. It permits one pending action and does not submit
// an install itself.
class StoreNativeInstallCorroborator final : public StorePressNativeCorroborator {
public:
  StoreNativeInstallCorroborator(StoreResidentIo &io,
      StoreInstallForeground &foreground, StoreInstallConsentDialog &dialog);
  StoreNativeInstallCorroborator(StoreResidentIo &io,
    StoreInstallForeground &foreground, StoreInstallConsentDialog &dialog,
    StorePhysicalCrossEvidence &physical);
  bool corroborate(std::string_view synthetic_product_id,
      std::uint64_t epoch, std::uint64_t sequence,
      std::chrono::steady_clock::time_point observed_at) override;
  bool recheck_current_store() override;
  bool corroborate_queued_intent(std::string_view synthetic_product_id,
      std::uint64_t epoch, std::uint64_t sequence,
      std::chrono::steady_clock::time_point observed_at,
      std::string &title, int &user_id) override;
  bool revalidate_queued_intent(std::string_view synthetic_product_id,
      std::string_view title, int user_id) override;
  unsigned last_result_code() const {
    return last_result_code_.load(std::memory_order_acquire);
  }

private:
  StoreResidentIo &io_;
  StoreInstallForeground &foreground_;
  StoreInstallConsentDialog &dialog_;
  StorePhysicalCrossEvidence *physical_ = nullptr;
  std::atomic_flag pending_ = ATOMIC_FLAG_INIT;
  std::atomic<unsigned> last_result_code_{0};
};

} // namespace homebrew_tab
