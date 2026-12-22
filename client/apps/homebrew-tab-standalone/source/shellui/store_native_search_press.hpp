#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StoreSearchPressResult { unrelated, rejected, queued };

// Accepts only the fixed in-Store Search entry action. The message carries no
// query or account data; it merely authorizes opening the native keyboard.
class StoreNativeSearchPressChannel {
public:
  bool arm(std::string_view nonce);
  void retire(std::string_view nonce);
  StoreSearchPressResult push_message_utf16(const std::uint16_t *message,
                                            int length);
  bool take_recent(std::uint32_t *press_sequence = nullptr,
                   std::string *base_nonce = nullptr);
  void disarm();

private:
  static constexpr std::size_t max_sessions = 64;
  struct Session {
    char nonce[33]{};
    std::uint32_t last_sequence = 0;
    bool armed = false;
  };
  std::mutex mutex_;
  std::array<Session, max_sessions> sessions_{};
  std::size_t next_session_ = 0;
  std::size_t pending_session_ = max_sessions;
  std::chrono::steady_clock::time_point observed_at_{};
  bool pending_ = false;
};

} // namespace homebrew_tab
