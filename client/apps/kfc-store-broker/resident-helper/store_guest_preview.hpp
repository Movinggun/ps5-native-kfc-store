#pragma once

#include <string>
#include <string_view>

namespace kfc::store_broker::resident {

// Accept only the public, non-installable Store preview envelope and return
// its bare Store-safe subtree for the existing KFCQP wire format.
bool guest_preview_safe(std::string_view body, std::string &store_safe_json,
                        bool allow_v2 = false);

// A failed paired fetch must not blank the public catalog. The paired fetch
// may revoke a rejected token; a transient error leaves the pairing intact.
// Guest data never populates the broker's private package selection map.
template <class Ready, class Paired, class Bound, class Clear, class Guest>
bool load_visual_projection(Ready ready, Paired paired, Bound bound,
                            Clear clear, Guest guest, std::string &output) {
    output.clear();
    if (ready()) {
        if (paired(output)) return true;
        if (!bound()) clear();
    }
    output.clear();
    if (guest(output)) return true;
    output.clear();
    return false;
}

} // namespace resident
