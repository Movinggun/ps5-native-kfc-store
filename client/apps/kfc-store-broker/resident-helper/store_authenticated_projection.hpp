#pragma once

#include <cstddef>
#include <string>

namespace kfc::store_broker::resident {

// KFCQR may return only a fresh private broker projection. A public preview
// must never satisfy an install-side projection read.
template <class Ready, class Refresh, class Bound, class Clear>
bool load_authenticated_projection(Ready ready, Refresh refresh, Bound bound,
                                   Clear clear, std::string &output,
                                   std::size_t maximum) {
    output.clear();
    if (!ready()) return false;
    const bool refreshed = refresh(output);
    if (!refreshed || output.empty() || output.size() > maximum) {
        output.clear();
        if (!bound()) clear();
        return false;
    }
    return true;
}

} // namespace kfc::store_broker::resident
