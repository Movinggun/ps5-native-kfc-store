#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {

// Worker-owned, one-shot key recovery for a helper ELF whose loader send
// completed before the helper could answer its first account query. This is
// never proof of the helper's identity; KFS2 must still verify the key before
// enabling installation.
class StorePendingHelperLaunch final {
public:
  using Clock = std::chrono::steady_clock;
  using TimePoint = Clock::time_point;
  static constexpr auto lifetime = std::chrono::minutes(2);

  StorePendingHelperLaunch() = default;
  ~StorePendingHelperLaunch() { clear(); }
  StorePendingHelperLaunch(const StorePendingHelperLaunch &) = delete;
  StorePendingHelperLaunch &operator=(const StorePendingHelperLaunch &) = delete;

  bool remember(const std::array<std::uint8_t, 32> &key, TimePoint now) {
    clear();
    std::uint8_t any = 0;
    for (const auto byte : key) any |= byte;
    if (!any) return false;
    key_ = key;
    expires_ = now + lifetime;
    pending_ = true;
    return true;
  }

  bool pending(TimePoint now) {
    if (pending_ && now >= expires_) clear();
    return pending_;
  }

  bool take_after_account_reply(bool account_ready, TimePoint now,
                                std::array<std::uint8_t, 32> &output) {
    scrub(output);
    if (!pending(now) || !account_ready) return false;
    output = key_;
    clear();
    return true;
  }

  void clear() {
    scrub(key_);
    expires_ = {};
    pending_ = false;
  }

private:
  static void scrub(std::array<std::uint8_t, 32> &value) {
    volatile std::uint8_t *bytes = value.data();
    for (std::size_t i = 0; i < value.size(); ++i) bytes[i] = 0;
  }

  std::array<std::uint8_t, 32> key_{};
  TimePoint expires_{};
  bool pending_ = false;
};

} // namespace homebrew_tab
