#pragma once

#include "../include/transport.hpp"

#include <string>
#include <string_view>

namespace kfc::store_broker::store_queue {

// A read-only candidate for a future loopback queue operation. The caller
// keeps the authenticated pairing bearer native and must clear its session on
// unauthorized. No installer operation is reachable through this interface.
enum class State { available, unauthorized, unavailable, invalid };

struct Snapshot {
    State state = State::unavailable;
    std::string store_safe_json;
};

// Join the authenticated install list to the validated, native-only selection
// table. The returned JSON contains synthetic product IDs and status fields,
// never package IDs, job IDs, paths, tickets, or the bearer.
Snapshot from_responses(const StoreProjection &projection,
                        std::string_view installs_json);

// Performs exactly two bounded GETs: projection, then per-account installs.
Snapshot fetch(HttpClient &http, JsonCodec &codec,
               std::string_view origin, std::string_view bearer);

} // namespace kfc::store_broker::store_queue
