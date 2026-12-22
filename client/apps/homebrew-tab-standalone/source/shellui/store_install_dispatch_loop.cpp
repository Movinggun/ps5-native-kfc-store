#include "store_install_dispatch_loop.hpp"

#include <chrono>
#include <string>

namespace homebrew_tab {

StoreInstallDispatchLoop::StoreInstallDispatchLoop(
    StorePressMessageChannel &channel, StoreInstallBridge &bridge,
    StoreResidentIo &io, StorePressNativeCorroborator &native,
    StoreInstallDispatchObserver &observer)
    : channel_(channel), bridge_(bridge), io_(io), native_(native),
      observer_(observer) {}

void StoreInstallDispatchLoop::run(std::atomic<bool> &stop) {
  const std::uint64_t epoch = bridge_.epoch();
  if (!epoch || !channel_.armed_for_epoch(epoch)) return;
  while (!stop.load(std::memory_order_acquire) &&
         channel_.armed_for_epoch(epoch)) {
    if (!channel_.wait_for_pending(std::chrono::milliseconds(250))) continue;
    if (stop.load(std::memory_order_acquire) ||
        !channel_.armed_for_epoch(epoch)) break;
    std::string product_id;
    const StoreInstallOutcome outcome = channel_.dispatch_pending(
        io_, bridge_, &native_, &product_id);
    if (outcome != StoreInstallOutcome::unauthorized_action ||
        bridge_.pending_reconciliation() || !bridge_.epoch())
      channel_.disarm(); // one press per activation; no retry on ambiguity
    observer_.on_dispatch(outcome, product_id, epoch);
  }
}

} // namespace homebrew_tab
