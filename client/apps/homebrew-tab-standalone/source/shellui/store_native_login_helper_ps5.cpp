#include "store_native_login_helper.hpp"

#include "store_resident_launcher.hpp"

#include <array>
#include <cstdint>

extern "C" int sceKernelUsleep(std::uint32_t);

namespace homebrew_tab {

void Ps5StoreLoginHelperRuntime::before_helper_stop() {
  if (lifecycle_) lifecycle_->before_helper_stop();
}

bool Ps5StoreLoginHelperRuntime::launch_pinned(StoreResidentIo &io) {
  if (!lifecycle_) return ensure_store_resident_helper(io);
  std::array<std::uint8_t, 32> candidate{};
  const auto result =
      ensure_store_resident_helper_with_private_key(io, candidate);
  lifecycle_->after_helper_launch(result, candidate);
  volatile std::uint8_t *bytes = candidate.data();
  for (std::size_t i = 0; i < candidate.size(); ++i) bytes[i] = 0;
  return result != StoreResidentLaunchKeyResult::failed;
}

void Ps5StoreLoginHelperRuntime::wait_100ms() {
  (void)sceKernelUsleep(100000);
}

} // namespace homebrew_tab
