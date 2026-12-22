#pragma once

#include "store_resident_launcher.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace homebrew_tab {

// Worker-thread-only handoff for the key derived from a fresh, pinned helper
// launch. A preexisting helper has no known launch nonce and cannot contribute
// a key. This class never enables the helper, authorizes an install, or exposes
// its key to Store JavaScript, a file, or a diagnostic report.
class StoreResidentPrivateKey final {
public:
  StoreResidentPrivateKey() = default;
  ~StoreResidentPrivateKey() { invalidate(); }
  StoreResidentPrivateKey(const StoreResidentPrivateKey &) = delete;
  StoreResidentPrivateKey &operator=(const StoreResidentPrivateKey &) = delete;

  // Call for every helper launch/adoption attempt, including failed and
  // preexisting results. The caller's candidate is wiped on every path.
  bool replace(StoreResidentLaunchKeyResult result,
               std::array<std::uint8_t, 32> &candidate) {
    invalidate();
    if (exhausted_ || result != StoreResidentLaunchKeyResult::fresh_launch_with_key ||
        !nonzero(candidate)) {
      scrub(candidate);
      return false;
    }
    key_ = candidate;
    scrub(candidate);
    pending_ = true;
    return true;
  }

  // Exactly one native caller may take the key for KFS2 corroboration. The
  // epoch must still match the launch that produced it. The output is wiped
  // first, including when the call fails. The caller must wipe it after use.
  bool take(std::uint64_t expected_epoch,
            std::array<std::uint8_t, 32> &output) {
    scrub(output);
    if (!pending_ || !expected_epoch || expected_epoch != epoch_) return false;
    output = key_;
    scrub(key_);
    pending_ = false;
    return true;
  }

  void invalidate() {
    scrub(key_);
    pending_ = false;
    if (epoch_ == std::numeric_limits<std::uint64_t>::max()) exhausted_ = true;
    else ++epoch_;
  }

  std::uint64_t epoch() const { return pending_ ? epoch_ : 0; }
  bool pending() const { return pending_; }

private:
  static bool nonzero(const std::array<std::uint8_t, 32> &value) {
    std::uint8_t any = 0;
    for (std::uint8_t byte : value) any |= byte;
    return any != 0;
  }
  static void scrub(std::array<std::uint8_t, 32> &value) {
    volatile std::uint8_t *bytes = value.data();
    for (std::size_t i = 0; i < value.size(); ++i) bytes[i] = 0;
  }

  std::array<std::uint8_t, 32> key_{};
  std::uint64_t epoch_ = 0;
  bool pending_ = false;
  bool exhausted_ = false;
};

} // namespace homebrew_tab
