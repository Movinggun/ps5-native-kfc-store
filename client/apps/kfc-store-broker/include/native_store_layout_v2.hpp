#pragma once

#include <set>
#include <string>

struct json_t;

namespace kfc::store_broker {

// Shared strict parser for authenticated projections and public previews.
// Product IDs must come from the validated visible catalog, not the layout.
bool native_store_layout_v2_valid(json_t *layout,
                                  const std::set<std::string> &visible_ids);

} // namespace kfc::store_broker
