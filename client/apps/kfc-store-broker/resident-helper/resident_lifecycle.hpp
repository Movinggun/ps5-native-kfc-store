#pragma once

#include <chrono>

namespace kfc::store_broker::resident {

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

// Wakes at least once a second while idle and no later than the bound
// session's monotonic deadline. A 1 ms floor avoids a busy select loop.
inline int accept_wait_ms(bool bound, TimePoint deadline, TimePoint now) {
    if (!bound) return 1000;
    if (now >= deadline) return 0;
    const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
        deadline - now + std::chrono::milliseconds(1) - Clock::duration(1));
    if (remaining.count() <= 0) return 1;
    return remaining.count() > 1000 ? 1000 :
        static_cast<int>(remaining.count());
}

template <typename Clear>
bool expire_if_due(bool bound, TimePoint deadline, TimePoint now,
                   Clear clear) {
    if (!bound || now < deadline) return false;
    clear();
    return true;
}

} // namespace kfc::store_broker::resident
