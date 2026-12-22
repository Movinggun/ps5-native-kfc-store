#pragma once

#include "store_resident_client.hpp"

namespace homebrew_tab {

// The resident helper deliberately exits when its bound session expires. A
// transient backend error still produces a helper reply, so only repeated
// failures to connect to the local helper may reopen the launch path.
class StoreResidentHelperLiveness final {
public:
  bool account_result(StoreResidentResult result, bool helper_control_ready) {
    if (!helper_control_ready || result != StoreResidentResult::unavailable) {
      missed_connections_ = 0;
      return false;
    }
    if (++missed_connections_ < 3) return false;
    missed_connections_ = 0;
    return true;
  }

  void other_result(StoreResidentResult result) {
    if (result != StoreResidentResult::unavailable)
      missed_connections_ = 0;
  }

private:
  unsigned missed_connections_ = 0;
};

} // namespace homebrew_tab
