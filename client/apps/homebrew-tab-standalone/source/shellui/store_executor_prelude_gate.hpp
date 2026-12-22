// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "executor_name_probe.hpp"
#include "store_executor_name.hpp"

#include <atomic>
#include <string_view>

namespace homebrew_tab {

// Each Elysion instance has a distinct GetName UUID. Instrument each exact
// Store instance once, up to the bounded name table. A concurrent RunScript
// proceeds without injection rather than interleaving the shared probe state.
class StoreExecutorPreludeGate {
public:
  bool try_enter(std::string_view name) {
    if (!is_store_executor(name)) return false;
    bool expected = false;
    if (!in_flight_.compare_exchange_strong(expected, true,
                                            std::memory_order_acq_rel,
                                            std::memory_order_acquire))
      return false;
    if (!seen_.record(name)) {
      in_flight_.store(false, std::memory_order_release);
      return false;
    }
    return true;
  }

  void leave() { in_flight_.store(false, std::memory_order_release); }

  std::size_t instrumented_count() const { return seen_.snapshot().count; }

private:
  ExecutorNameProbe seen_{};
  std::atomic<bool> in_flight_{false};
};

class StoreExecutorPreludeLease {
public:
  StoreExecutorPreludeLease(StoreExecutorPreludeGate &gate,
                            std::string_view name)
      : gate_(gate), active_(gate.try_enter(name)) {}
  ~StoreExecutorPreludeLease() {
    if (active_) gate_.leave();
  }
  StoreExecutorPreludeLease(const StoreExecutorPreludeLease &) = delete;
  StoreExecutorPreludeLease &operator=(const StoreExecutorPreludeLease &) = delete;
  bool active() const { return active_; }

private:
  StoreExecutorPreludeGate &gate_;
  bool active_;
};

} // namespace homebrew_tab
