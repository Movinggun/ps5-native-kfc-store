#pragma once

#include "store_press_message_channel.hpp"

#include <atomic>
#include <cstdint>
#include <string_view>

namespace homebrew_tab {

// Called on the dedicated dispatch thread. The callback must only copy a
// bounded native report; it must not perform account/catalog I/O or EvalScript.
class StoreInstallDispatchObserver {
public:
  virtual ~StoreInstallDispatchObserver() = default;
  virtual void on_dispatch(StoreInstallOutcome outcome,
                           std::string_view synthetic_product_id,
                           std::uint64_t bridge_epoch) noexcept = 0;
};

// Run on a dedicated native thread *after* activation/observer script
// preparation. This loop owns bridge, corroborator, resident I/O, and status
// reconciliation until it exits. Other threads may only enqueue ConsoleLog
// markers or copy an independently synchronized numeric report. Before
// replacing/stopping the helper: set stop, disarm the channel, join this
// thread, and only then modify/disarm the bridge or private key lease.
class StoreInstallDispatchLoop final {
public:
  StoreInstallDispatchLoop(StorePressMessageChannel &channel,
                           StoreInstallBridge &bridge, StoreResidentIo &io,
                           StorePressNativeCorroborator &native,
                           StoreInstallDispatchObserver &observer);

  // A condition-variable wake handles a marker immediately, independent of
  // the 1-second account/catalog worker and its longer network operations.
  // The 250 ms timeout exists only to observe stop if no marker arrives.
  void run(std::atomic<bool> &stop);

private:
  StorePressMessageChannel &channel_;
  StoreInstallBridge &bridge_;
  StoreResidentIo &io_;
  StorePressNativeCorroborator &native_;
  StoreInstallDispatchObserver &observer_;
};

} // namespace homebrew_tab
