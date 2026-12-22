#pragma once

#include "store_native_login_adapters.hpp"

#include <array>
#include <chrono>

namespace homebrew_tab {

// Numeric dialog lifecycle only. Never records input text or buffer contents.
struct Ps5StoreImeDiagnostic {
  bool active = false;
  unsigned opens = 0;
  unsigned polls = 0;
  unsigned result_reads = 0;
  unsigned term_attempts = 0;
  unsigned term_failures = 0;
  unsigned abort_attempts = 0;
  unsigned pending_term_ms = 0;
  int last_status = 0;
  int last_result_rc = 0;
  int last_outcome = 0;
  int last_term_rc = 0;
  int last_abort_rc = 0;
};

// PS5 system keyboard. Input remains in NativeStoreLoginPrompt's private UTF-16
// buffer; password mode uses the firmware's masked basic-Latin dialog.
class Ps5StoreImePlatform final : public StoreImePlatform {
public:
  ~Ps5StoreImePlatform() override;
  bool open(std::u16string_view title, std::uint16_t *input,
            std::uint32_t maximum, bool password) override;
  StorePromptResult poll() override;
  void close() override;
  Ps5StoreImeDiagnostic diagnostic() const;

private:
  bool prepare();
  bool prepared_ = false;
  bool active_ = false;
  StorePromptResult decided_ = StorePromptResult::open;
  std::chrono::steady_clock::time_point opened_{};
  std::chrono::steady_clock::time_point terminal_since_{};
  Ps5StoreImeDiagnostic diagnostic_{};
  std::array<std::uint16_t, 96> title_{};
};

} // namespace homebrew_tab
