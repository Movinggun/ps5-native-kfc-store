#pragma once

#include <cstddef>
#include <string_view>

namespace homebrew_tab {

// Only an exact native scene identity may satisfy the future install gate.
// The current read-only diagnostic does not use this to authorize an install.
enum class StoreNativeSceneKind : unsigned {
  unavailable = 0,
  store = 1,
  other = 2,
};

StoreNativeSceneKind classify_store_native_scene(std::string_view scene);

// The focused leaf can be a generic ReactScene. Select its nearest AppScene
// in the native superScene chain; a farther Store ancestor cannot override a
// nearer Home, Library, or system modal AppScene.
StoreNativeSceneKind classify_store_native_scene_path(
    std::string_view focused, const std::string_view *ancestors,
    std::size_t ancestor_count);

} // namespace homebrew_tab
