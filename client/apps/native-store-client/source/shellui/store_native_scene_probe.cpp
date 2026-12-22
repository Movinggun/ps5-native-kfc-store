#include "store_native_scene_probe.hpp"

namespace homebrew_tab {

StoreNativeSceneKind classify_store_native_scene(std::string_view scene) {
  if (scene.empty()) return StoreNativeSceneKind::unavailable;
  return scene == "Render.NPXS40047 : AppScene"
      ? StoreNativeSceneKind::store : StoreNativeSceneKind::other;
}

StoreNativeSceneKind classify_store_native_scene_path(
    std::string_view focused, const std::string_view *ancestors,
    std::size_t ancestor_count) {
  if (focused.ends_with(" : AppScene"))
    return classify_store_native_scene(focused);
  if (!ancestors && ancestor_count) return StoreNativeSceneKind::unavailable;
  for (std::size_t i = 0; i < ancestor_count; ++i)
    if (ancestors[i].ends_with(" : AppScene"))
      return classify_store_native_scene(ancestors[i]);
  return StoreNativeSceneKind::unavailable;
}

} // namespace homebrew_tab
