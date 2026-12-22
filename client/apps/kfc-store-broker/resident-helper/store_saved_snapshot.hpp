#pragma once

#include "../include/transport.hpp"

#include <string>
#include <string_view>

namespace kfc::store_broker::store_saved {

enum class State { available, unauthorized, unavailable, invalid };

struct Snapshot {
    State state = State::unavailable;
    std::string store_safe_json;
};

// Parse the account-scoped server list and emit only synthetic product IDs.
// The Store obtains display fields from its existing visual projection.
Snapshot from_response(std::string_view saved_json);

// One bounded authenticated GET. The pairing bearer stays in native memory.
Snapshot fetch(HttpClient &http, std::string_view origin,
               std::string_view bearer);

} // namespace kfc::store_broker::store_saved
