#include "ten20_compact_visual.hpp"

#include "store_visual_probe.hpp"
#include "cJSON.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

namespace homebrew_tab {
namespace {

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

cJSON *field(const cJSON *object, const char *name) {
  return cJSON_GetObjectItemCaseSensitive(object, name);
}

const char *string_field(const cJSON *object, const char *name) {
  cJSON *value = field(object, name);
  return cJSON_IsString(value) ? value->valuestring : nullptr;
}

bool printable(std::string_view value, std::size_t limit) {
  if (value.empty() || value.size() > limit) return false;
  for (unsigned char ch : value)
    if (ch < 0x20 || ch == 0x7f) return false;
  return true;
}

bool image_url(std::string_view value) {
  if (value.empty() || value.size() >= 512 ||
      !(value.starts_with("http://") || value.starts_with("https://")))
    return false;
  const std::size_t host = value.find("//") + 2;
  const std::size_t slash = value.find('/', host);
  if (slash == std::string_view::npos || slash == host ||
      slash + 1 == value.size()) return false;
  for (unsigned char ch : value)
    if (ch <= 0x20 || ch >= 0x7f || ch == '@' || ch == '?' ||
        ch == '#' || ch == '\\' || ch == '"') return false;
  return true;
}

bool append(cJSON *parent, const char *key, cJSON *value) {
  if (!value) return false;
  if (cJSON_AddItemToObject(parent, key, value)) return true;
  cJSON_Delete(value);
  return false;
}

bool append(cJSON *parent, cJSON *value) {
  if (!value) return false;
  if (cJSON_AddItemToArray(parent, value)) return true;
  cJSON_Delete(value);
  return false;
}

bool add_text(cJSON *parent, const char *key, const char *value) {
  return value && append(parent, key, cJSON_CreateString(value));
}

bool add_images(cJSON *product_out, const cJSON *product_in) {
  cJSON *media_in = field(product_in, "media");
  cJSON *images_in = field(media_in, "images");
  if (!cJSON_IsArray(images_in)) return false;
  Json media(cJSON_CreateObject(), cJSON_Delete);
  Json images(cJSON_CreateArray(), cJSON_Delete);
  if (!media || !images) return false;
  const char *wanted[] = {"GAMEHUB_COVER_ART", "HERO_BANNER"};
  for (const char *kind : wanted) {
    cJSON *match = nullptr;
    cJSON *candidate = nullptr;
    cJSON_ArrayForEach(candidate, images_in) {
      const char *type = string_field(candidate, "type");
      const char *url = string_field(candidate, "url");
      if (type && url && std::strcmp(type, kind) == 0 && image_url(url)) {
        match = candidate;
        break;
      }
    }
    if (!match) continue;
    Json image(cJSON_CreateObject(), cJSON_Delete);
    if (!image || !add_text(image.get(), "type", kind) ||
        !add_text(image.get(), "url", string_field(match, "url")) ||
        !append(images.get(), image.release())) return false;
  }
  if (cJSON_GetArraySize(images.get()) == 0) {
    cJSON *candidate = nullptr;
    cJSON_ArrayForEach(candidate, images_in) {
      const char *type = string_field(candidate, "type");
      const char *url = string_field(candidate, "url");
      if (!type || !printable(type, 50) || !url || !image_url(url))
        continue;
      Json image(cJSON_CreateObject(), cJSON_Delete);
      if (!image || !add_text(image.get(), "type", type) ||
          !add_text(image.get(), "url", url) ||
          !append(images.get(), image.release())) return false;
      break;
    }
  }
  if (cJSON_GetArraySize(images.get()) == 0) return false;
  if (!append(media.get(), "images", images.release())) return false;
  return append(product_out, "media", media.release());
}

} // namespace

bool prepare_ten20_compact_visual(std::string_view validated_body,
                                  std::vector<std::string> &stage_scripts,
                                  std::size_t &compact_bytes) {
  stage_scripts.clear();
  compact_bytes = 0;
  if (validated_body.empty() || validated_body.size() > 256u * 1024u ||
      validated_body.find('\0') != std::string_view::npos) return false;
  const char *end = nullptr;
  Json root(cJSON_ParseWithLengthOpts(validated_body.data(),
      validated_body.size(), &end, 0), cJSON_Delete);
  if (!root || !cJSON_IsObject(root.get()) ||
      end != validated_body.data() + validated_body.size()) return false;
  cJSON *layout = field(root.get(), "nativeStoreLayoutV2");
  if (!layout) layout = field(root.get(), "nativeStoreLayout");
  cJSON *tabs_in = field(layout, "tabs");
  cJSON *pages_in = field(root.get(), "categoryPages");
  if (!cJSON_IsArray(tabs_in) || !cJSON_IsArray(pages_in) ||
      !field(root.get(), "view") || !field(root.get(), "categoryResponse"))
    return false;

  Json output(cJSON_CreateObject(), cJSON_Delete);
  Json compact_layout(cJSON_CreateObject(), cJSON_Delete);
  Json tabs(cJSON_CreateArray(), cJSON_Delete);
  Json pages(cJSON_CreateArray(), cJSON_Delete);
  Json page(cJSON_CreateObject(), cJSON_Delete);
  Json products(cJSON_CreateArray(), cJSON_Delete);
  if (!output || !compact_layout || !tabs || !pages || !page || !products)
    return false;

  cJSON *tab = nullptr;
  cJSON_ArrayForEach(tab, tabs_in) {
    cJSON *visible = field(tab, "visible");
    cJSON *enabled = field(tab, "enabled");
    if (cJSON_IsFalse(visible) || cJSON_IsFalse(enabled)) continue;
    const char *label = string_field(tab, "label");
    if (!label || !printable(label, 50)) continue;
    Json selected(cJSON_CreateObject(), cJSON_Delete);
    if (!selected || !add_text(selected.get(), "label", label) ||
        !append(tabs.get(), selected.release())) return false;
    if (cJSON_GetArraySize(tabs.get()) == 2) break;
  }
  if (cJSON_GetArraySize(tabs.get()) != 2) return false;

  std::vector<std::string> ids;
  cJSON *page_in = nullptr;
  cJSON_ArrayForEach(page_in, pages_in) {
    cJSON *products_in = field(page_in, "products");
    if (!cJSON_IsArray(products_in)) continue;
    cJSON *item = nullptr;
    cJSON_ArrayForEach(item, products_in) {
      const char *id = string_field(item, "id");
      const char *name = string_field(item, "name");
      const char *kind = string_field(item, "packageKind");
      // The backend can label an update GAME.FULL_GAME. Keep its explicit
      // package classification; never promote it to an interactive base game.
      const bool base = kind && std::strcmp(kind, "base") == 0;
      if (!id || !name || !printable(id, 256) ||
          !printable(name, 100) || !base ||
          std::find(ids.begin(), ids.end(), id) != ids.end()) continue;
      Json selected(cJSON_CreateObject(), cJSON_Delete);
      if (!selected || !add_text(selected.get(), "id", id) ||
          !add_text(selected.get(), "name", name) ||
          !add_text(selected.get(), "packageKind", "base") ||
          !add_images(selected.get(), item)) continue;
      if (!append(products.get(), selected.release())) return false;
      ids.emplace_back(id);
      if (ids.size() == 5) break;
    }
    if (ids.size() == 5) break;
  }
  if (ids.empty()) return false;

  if (!append(compact_layout.get(), "tabs", tabs.release()) ||
      !append(output.get(), "nativeStoreLayout", compact_layout.release()) ||
      !append(page.get(), "products", products.release()) ||
      !append(pages.get(), page.release()) ||
      !append(output.get(), "categoryPages", pages.release()) ||
      !append(output.get(), "categoryResponse", cJSON_CreateObject()) ||
      !append(output.get(), "view", cJSON_CreateObject())) return false;
  char *printed = cJSON_PrintUnformatted(output.get());
  if (!printed) return false;
  const std::string compact(printed);
  cJSON_free(printed);
  if (compact.size() > 8192) return false;
  std::string unused_install;
  const auto result = prepare_store_visual_json(compact, stage_scripts,
                                                 unused_install,
                                                 compact_bytes);
  return result == StoreVisualLoad::ready && stage_scripts.size() <= 24;
}

} // namespace homebrew_tab
