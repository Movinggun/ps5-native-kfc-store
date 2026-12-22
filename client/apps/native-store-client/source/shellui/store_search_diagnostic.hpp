#pragma once

#include <cstdint>
#include <mutex>
#include <string_view>

namespace homebrew_tab {

enum class StoreSearchDiagnosticResult { unrelated, rejected, accepted };

struct StoreSearchDiagnosticSnapshot {
  std::uint8_t phase = 0;
  std::uint8_t observer_state = 0;
  std::uint16_t observer_presses = 0;
  std::uint16_t observer_rejected = 0;
  std::uint16_t observer_errors = 0;
  std::uint8_t utility_state = 0;
  std::uint8_t utility_decorated = 0;
  std::uint16_t utility_routed_search = 0;
  bool full_active = false;
  bool utility_views_committed = false;
  std::uint16_t button_navigations = 0;
};

// Parses only fixed-width numeric Search diagnostics from this Store load.
// No user text, URL, credential, or dynamic message body is retained.
class StoreSearchDiagnosticChannel {
public:
  bool arm(std::string_view nonce);
  StoreSearchDiagnosticResult push_message_utf16(const std::uint16_t *message,
                                                 int length);
  bool take_latest(StoreSearchDiagnosticSnapshot &snapshot);
  void disarm();

private:
  std::mutex mutex_;
  char nonce_[33]{};
  std::uint16_t last_sequence_ = 0;
  StoreSearchDiagnosticSnapshot latest_{};
  bool armed_ = false;
  bool has_latest_ = false;
};

} // namespace homebrew_tab
