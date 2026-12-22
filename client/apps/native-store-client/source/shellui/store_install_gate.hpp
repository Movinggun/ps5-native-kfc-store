#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace homebrew_tab {

// A one-slot handoff from the Store executor to the native worker. The gate is
// inert until a verified Store-only prelude arms it with a fresh capability.
// Neither a console prefix alone nor a raw package ID authorizes an install.
class StoreInstallGate {
public:
  bool arm(std::string_view capability) {
    if (capability.size() != capability_.size()) return false;
    for (char c : capability)
      if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
        return false;
    bool expected = false;
    if (!ever_armed_.compare_exchange_strong(expected, true,
                                              std::memory_order_acq_rel))
      return false;
    for (std::size_t i = 0; i < capability.size(); ++i) {
      capability_[i] = capability[i];
    }
    armed_.store(true, std::memory_order_release);
    return true;
  }

  void disarm() { armed_.store(false, std::memory_order_release); }

  bool push(const std::uint16_t *message, int length) {
    constexpr std::string_view prefix = "kfcsi1|";
    constexpr std::string_view operation = "|install|";
    constexpr std::string_view product_prefix = "KF0000-KFCB00000_00-";
    constexpr int expected = static_cast<int>(prefix.size() + 32 +
                                                operation.size() + 36);
    if (!message || length != expected ||
        !armed_.load(std::memory_order_acquire)) return false;
    int at = 0;
    for (char c : prefix)
      if (message[at++] != static_cast<std::uint16_t>(c)) return false;
    for (char c : capability_)
      if (message[at++] != static_cast<std::uint16_t>(c)) return false;
    for (char c : operation)
      if (message[at++] != static_cast<std::uint16_t>(c)) return false;
    for (char c : product_prefix)
      if (message[at++] != static_cast<std::uint16_t>(c)) return false;
    for (int i = 0; i < 16; ++i) {
      const std::uint16_t c = message[at++];
      if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')))
        return false;
    }
    unsigned expected_state = 0;
    if (!state_.compare_exchange_strong(expected_state, 1,
                                        std::memory_order_acq_rel)) return false;
    at = expected - 36;
    for (std::size_t i = 0; i < product_.size() - 1; ++i)
      product_[i] = static_cast<char>(message[at++]);
    product_.back() = '\0';
    state_.store(2, std::memory_order_release);
    return true;
  }

  bool take(std::array<char, 37> &product) {
    unsigned expected_state = 2;
    if (!state_.compare_exchange_strong(expected_state, 3,
                                        std::memory_order_acq_rel)) return false;
    product = product_;
    state_.store(0, std::memory_order_release);
    return true;
  }

private:
  std::array<char, 32> capability_{};
  std::array<char, 37> product_{};
  std::atomic<bool> ever_armed_{false};
  std::atomic<bool> armed_{false};
  // 0 empty, 1 producer writing, 2 ready, 3 consumer reading.
  std::atomic<unsigned> state_{0};
};

} // namespace homebrew_tab
