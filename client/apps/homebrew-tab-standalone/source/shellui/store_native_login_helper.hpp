#pragma once

#include "store_native_login_adapters.hpp"
#include "store_resident_client.hpp"
#include "store_resident_launcher.hpp"

#include <array>
#include <cstdint>

namespace homebrew_tab {

class StoreLoginHelperRuntime {
public:
  virtual ~StoreLoginHelperRuntime() = default;
  // Called before a live helper receives KFCQX. The install owner must
  // invalidate the old key lease and disarm its press path even if the stop
  // reply is lost. An implementation without install support may do nothing.
  virtual void before_helper_stop() {}
  virtual bool launch_pinned(StoreResidentIo &io) = 0;
  virtual void wait_100ms() = 0;
};

// Worker-thread-only callback. A fresh launch candidate is delivered only
// here; the runtime scrubs the caller's copy after this method returns.
// A preexisting helper and every failed launch must also be reported so a
// stale install key cannot survive an account transition.
class StoreLoginHelperLifecycle {
public:
  virtual ~StoreLoginHelperLifecycle() = default;
  virtual void before_helper_stop() noexcept = 0;
  virtual void after_helper_launch(StoreResidentLaunchKeyResult result,
      std::array<std::uint8_t, 32> &candidate) noexcept = 0;
};

// Worker-only handoff. The old helper is stopped only when its status says no
// install is in flight. The replacement loads pairing.json at launch and its
// native account query must confirm signed_in before login is reported done.
class NativeStoreLoginHelperAdopter final : public StoreLoginHelperAdopter {
public:
  NativeStoreLoginHelperAdopter(StoreResidentIo &io,
                                StoreLoginHelperRuntime &runtime);
  bool can_adopt_now() override;
  bool adopt_saved_pairing() override;
  bool stop_for_sign_out() override;
  bool relaunch_after_sign_out() override;

private:
  StoreResidentIo &io_;
  StoreLoginHelperRuntime &runtime_;
};

class Ps5StoreLoginHelperRuntime final : public StoreLoginHelperRuntime {
public:
  explicit Ps5StoreLoginHelperRuntime(
      StoreLoginHelperLifecycle *lifecycle = nullptr) : lifecycle_(lifecycle) {}
  void before_helper_stop() override;
  bool launch_pinned(StoreResidentIo &io) override;
  void wait_100ms() override;

private:
  StoreLoginHelperLifecycle *lifecycle_ = nullptr;
};

} // namespace homebrew_tab
