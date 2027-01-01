#include "store_resident_client.hpp"

#include "onion_cjson.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace homebrew_tab {
namespace {

constexpr std::size_t max_projection = 2 * 1024 * 1024;
constexpr auto max_exchange = std::chrono::seconds(30);

struct SocketGuard {
  StoreResidentIo &io;
  int fd;
  ~SocketGuard() { if (fd >= 0) io.close_socket(fd); }
};

bool send_exact(StoreResidentIo &io, int fd, const void *data,
                std::size_t size, std::chrono::steady_clock::time_point start) {
  const auto *cursor = static_cast<const std::uint8_t *>(data);
  while (size) {
    if (std::chrono::steady_clock::now() - start > max_exchange) return false;
    const int sent = io.send_bytes(fd, cursor, size);
    if (sent <= 0 || static_cast<std::size_t>(sent) > size) return false;
    cursor += sent;
    size -= static_cast<std::size_t>(sent);
  }
  return true;
}

bool recv_exact(StoreResidentIo &io, int fd, void *data,
                std::size_t size, std::chrono::steady_clock::time_point start) {
  auto *cursor = static_cast<std::uint8_t *>(data);
  while (size) {
    if (std::chrono::steady_clock::now() - start > max_exchange) return false;
    const int got = io.recv_bytes(fd, cursor, std::min<std::size_t>(size, 16384));
    if (got <= 0 || static_cast<std::size_t>(got) > size) return false;
    cursor += got;
    size -= static_cast<std::size_t>(got);
  }
  return true;
}

bool forbidden_key(std::string_view key) {
  std::string lower(key);
  for (char &c : lower)
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
  return lower == "packageselections" || lower == "packageid" ||
         lower == "downloadurl" || lower == "ticket" ||
         lower == "bearer" || lower == "token" ||
         lower == "authorization";
}

bool synthetic_product_id(std::string_view id) {
  constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
  return id.size() == prefix.size() + 16 && id.starts_with(prefix) &&
      std::all_of(id.begin() + prefix.size(), id.end(), [](char value) {
        return (value >= '0' && value <= '9') ||
               (value >= 'A' && value <= 'F');
      });
}

bool safe_tree(const cJSON *node, unsigned depth, std::size_t &nodes) {
  if (!node || depth > 32 || ++nodes > 40000) return false;
  if (!cJSON_IsObject(node) && !cJSON_IsArray(node)) return true;
  std::set<std::string> keys;
  for (const cJSON *child = node->child; child; child = child->next) {
    if (cJSON_IsObject(node)) {
      if (!child->string || forbidden_key(child->string) ||
          !keys.insert(child->string).second) return false;
    }
    if (!safe_tree(child, depth + 1, nodes)) return false;
  }
  return true;
}

bool native_layout_shape(const cJSON *layout) {
  if (!cJSON_IsObject(layout)) return false;
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(layout, "version");
  const cJSON *tabs = cJSON_GetObjectItemCaseSensitive(layout, "tabs");
  const cJSON *sections = cJSON_GetObjectItemCaseSensitive(layout, "sections");
  unsigned keys = 0;
  for (const cJSON *item = layout->child; item; item = item->next) ++keys;
  if (keys != 3 || !cJSON_IsNumber(version) || version->valuedouble != 1 ||
      !cJSON_IsArray(tabs) || cJSON_GetArraySize(tabs) != 5 ||
      !cJSON_IsArray(sections) || cJSON_GetArraySize(sections) != 35)
    return false;
  std::set<std::string> tab_ids, section_keys;
  for (const cJSON *tab = tabs->child; tab; tab = tab->next) {
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(tab, "id");
    const cJSON *label = cJSON_GetObjectItemCaseSensitive(tab, "label");
    const cJSON *visible = cJSON_GetObjectItemCaseSensitive(tab, "visible");
    if (!cJSON_IsObject(tab) || !cJSON_IsString(id) || !id->valuestring ||
        !cJSON_IsString(label) || !label->valuestring ||
        std::strlen(label->valuestring) > 160 || !*label->valuestring ||
        !cJSON_IsBool(visible) || !tab_ids.insert(id->valuestring).second)
      return false;
  }
  if (tab_ids != std::set<std::string>{"LATEST", "CLLCTNS", "DEALS",
                                      "SUBSCRIPTIONS", "BROWSE"}) return false;
  for (const cJSON *section = sections->child; section;
       section = section->next) {
    const cJSON *key = cJSON_GetObjectItemCaseSensitive(section, "key");
    const cJSON *title = cJSON_GetObjectItemCaseSensitive(section, "title");
    const cJSON *pins =
        cJSON_GetObjectItemCaseSensitive(section, "pinnedProductIds");
    const cJSON *excluded =
        cJSON_GetObjectItemCaseSensitive(section, "excludedProductIds");
    const cJSON *featured =
        cJSON_GetObjectItemCaseSensitive(section, "featuredProductId");
    const cJSON *headline =
        cJSON_GetObjectItemCaseSensitive(section, "headline");
    const cJSON *summary =
        cJSON_GetObjectItemCaseSensitive(section, "summary");
    const cJSON *pool = cJSON_GetObjectItemCaseSensitive(section, "pool");
    const cJSON *art = cJSON_GetObjectItemCaseSensitive(section, "artworkMode");
    const cJSON *limit = cJSON_GetObjectItemCaseSensitive(section, "limit");
    const cJSON *visible = cJSON_GetObjectItemCaseSensitive(section, "visible");
    const cJSON *include_new =
        cJSON_GetObjectItemCaseSensitive(section, "includeNew");
    unsigned field_count = 0;
    if (cJSON_IsObject(section))
      for (const cJSON *item = section->child; item; item = item->next)
        ++field_count;
    const bool legacy_fields = field_count == 11 && !excluded;
    const bool excluded_fields = field_count == 12 &&
        cJSON_IsArray(excluded) && cJSON_GetArraySize(excluded) <= 50;
    if (!cJSON_IsObject(section) ||
        (!legacy_fields && !excluded_fields) ||
        !cJSON_IsString(key) || !key->valuestring ||
        std::strlen(key->valuestring) > 100 ||
        !section_keys.insert(key->valuestring).second ||
        !cJSON_IsString(title) || !title->valuestring || !*title->valuestring ||
        std::strlen(title->valuestring) > 320 ||
        !cJSON_IsArray(pins) || cJSON_GetArraySize(pins) > 100 ||
        !cJSON_IsString(featured) || !featured->valuestring ||
        (!synthetic_product_id(featured->valuestring) &&
         *featured->valuestring) ||
        !cJSON_IsString(headline) || !headline->valuestring ||
        std::strlen(headline->valuestring) > 320 ||
        !cJSON_IsString(summary) || !summary->valuestring ||
        std::strlen(summary->valuestring) > 1120 ||
        !cJSON_IsString(pool) || !pool->valuestring ||
        !std::set<std::string>{"auto", "all", "base", "ps5", "ps4",
                               "update", "dlc", "extras"}.contains(pool->valuestring) ||
        !cJSON_IsString(art) || !art->valuestring ||
        !std::set<std::string>{"auto", "campaign", "hero", "cover"}.contains(
            art->valuestring) || !cJSON_IsBool(visible) ||
        !cJSON_IsBool(include_new) ||
        (!cJSON_IsNull(limit) && (!cJSON_IsNumber(limit) ||
         limit->valuedouble < 1 || limit->valuedouble > 100 ||
         std::trunc(limit->valuedouble) != limit->valuedouble))) return false;
    std::set<std::string> pinned;
    for (const cJSON *pin = pins->child; pin; pin = pin->next) {
      if (!cJSON_IsString(pin) || !pin->valuestring ||
          !synthetic_product_id(pin->valuestring) ||
          !pinned.insert(pin->valuestring).second) return false;
    }
    std::set<std::string> excluded_ids;
    for (const cJSON *item = excluded_fields ? excluded->child : nullptr;
         item; item = item->next) {
      if (!cJSON_IsString(item) || !item->valuestring ||
          !synthetic_product_id(item->valuestring) ||
          !excluded_ids.insert(item->valuestring).second ||
          pinned.contains(item->valuestring) ||
          std::strcmp(item->valuestring, featured->valuestring) == 0)
        return false;
    }
    const std::string_view name(key->valuestring);
    const auto slash = name.find('/');
    if (slash == std::string_view::npos || slash + 1 == name.size() ||
        !tab_ids.contains(std::string(name.substr(0, slash)))) return false;
  }
  return true;
}

#if defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
unsigned object_fields(const cJSON *value) {
  unsigned count = 0;
  if (cJSON_IsObject(value))
    for (const cJSON *item = value->child; item; item = item->next) ++count;
  return count;
}

bool v2_id(const cJSON *value) {
  if (!cJSON_IsString(value) || !value->valuestring) return false;
  const std::string_view id(value->valuestring);
  if (id.empty() || id.size() > 40 || id.front() < 'a' ||
      id.front() > 'z') return false;
  return std::all_of(id.begin() + 1, id.end(), [](char c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '-';
  });
}

bool v2_string(const cJSON *value, std::size_t max, bool required = false) {
  return cJSON_IsString(value) && value->valuestring &&
      std::strlen(value->valuestring) <= max &&
      (!required || *value->valuestring);
}

bool v2_reference_list(const cJSON *value, int max) {
  if (!cJSON_IsArray(value) || cJSON_GetArraySize(value) > max) return false;
  std::set<std::string> ids;
  for (const cJSON *item = value->child; item; item = item->next) {
    if (!cJSON_IsString(item) || !item->valuestring ||
        !synthetic_product_id(item->valuestring) ||
        !ids.insert(item->valuestring).second) return false;
  }
  return true;
}

bool native_layout_v2_shape(const cJSON *layout) {
  if (object_fields(layout) != 2) return false;
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(layout, "version");
  const cJSON *tabs = cJSON_GetObjectItemCaseSensitive(layout, "tabs");
  if (!cJSON_IsNumber(version) || version->valuedouble != 2 ||
      !cJSON_IsArray(tabs) || cJSON_GetArraySize(tabs) < 1 ||
      cJSON_GetArraySize(tabs) > 12) return false;
  unsigned section_count = 0;
  bool any_visible_tab = false;
  std::set<std::string> tab_ids;
  for (const cJSON *tab = tabs->child; tab; tab = tab->next) {
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(tab, "id");
    const cJSON *label = cJSON_GetObjectItemCaseSensitive(tab, "label");
    const cJSON *visible = cJSON_GetObjectItemCaseSensitive(tab, "visible");
    const cJSON *sections = cJSON_GetObjectItemCaseSensitive(tab, "sections");
    if (object_fields(tab) != 4 || !v2_id(id) ||
        !tab_ids.insert(id->valuestring).second ||
        !v2_string(label, 160, true) || !cJSON_IsBool(visible) ||
        !cJSON_IsArray(sections) || cJSON_GetArraySize(sections) < 1 ||
        cJSON_GetArraySize(sections) > 20) return false;
    const bool tab_visible = cJSON_IsTrue(visible);
    any_visible_tab |= tab_visible;
    section_count += static_cast<unsigned>(cJSON_GetArraySize(sections));
    if (section_count > 96) return false;
    bool any_visible_section = false;
    std::set<std::string> section_ids;
    for (const cJSON *section = sections->child; section;
         section = section->next) {
      const cJSON *section_id =
          cJSON_GetObjectItemCaseSensitive(section, "id");
      const cJSON *type = cJSON_GetObjectItemCaseSensitive(section, "type");
      const cJSON *title = cJSON_GetObjectItemCaseSensitive(section, "title");
      const cJSON *headline =
          cJSON_GetObjectItemCaseSensitive(section, "headline");
      const cJSON *summary =
          cJSON_GetObjectItemCaseSensitive(section, "summary");
      const cJSON *shown =
          cJSON_GetObjectItemCaseSensitive(section, "visible");
      const cJSON *placement =
          cJSON_GetObjectItemCaseSensitive(section, "layout");
      const cJSON *featured =
          cJSON_GetObjectItemCaseSensitive(section, "featuredProductId");
      const cJSON *art =
          cJSON_GetObjectItemCaseSensitive(section, "artworkMode");
      const cJSON *pool =
          cJSON_GetObjectItemCaseSensitive(section, "pool");
      const cJSON *pins =
          cJSON_GetObjectItemCaseSensitive(section, "pinnedProductIds");
      const cJSON *excluded =
          cJSON_GetObjectItemCaseSensitive(section, "excludedProductIds");
      const cJSON *include_new =
          cJSON_GetObjectItemCaseSensitive(section, "includeNew");
      const cJSON *limit =
          cJSON_GetObjectItemCaseSensitive(section, "limit");
      if (object_fields(section) != 14 || !v2_id(section_id) ||
          !section_ids.insert(section_id->valuestring).second ||
          !v2_string(type, 8, true) ||
          !std::set<std::string>{"hero", "banner", "shelf", "grid"}.contains(
              type->valuestring) ||
          !v2_string(title, 320, true) ||
          !v2_string(headline, 320) || !v2_string(summary, 1120) ||
          !cJSON_IsBool(shown) || object_fields(placement) != 3 ||
          !v2_string(featured, 36) ||
          (*featured->valuestring &&
           !synthetic_product_id(featured->valuestring)) ||
          !v2_string(art, 20, true) ||
          !std::set<std::string>{"auto", "campaign", "hero", "cover"}.contains(
              art->valuestring) ||
          !v2_string(pool, 20, true) ||
          !std::set<std::string>{"auto", "all", "base", "ps5", "ps4",
                                 "update", "dlc", "extras"}.contains(
              pool->valuestring) ||
          !v2_reference_list(pins, 12) ||
          !v2_reference_list(excluded, 50) ||
          !cJSON_IsBool(include_new) ||
          (!cJSON_IsNull(limit) &&
           (!cJSON_IsNumber(limit) || limit->valuedouble < 1 ||
            limit->valuedouble > 100 ||
            std::trunc(limit->valuedouble) != limit->valuedouble)))
        return false;
      any_visible_section |= cJSON_IsTrue(shown);
      const cJSON *width =
          cJSON_GetObjectItemCaseSensitive(placement, "width");
      const cJSON *height =
          cJSON_GetObjectItemCaseSensitive(placement, "height");
      const cJSON *columns =
          cJSON_GetObjectItemCaseSensitive(placement, "columns");
      if (!v2_string(width, 10, true) ||
          !std::set<std::string>{"full", "half", "third"}.contains(
              width->valuestring) ||
          !v2_string(height, 10, true) ||
          !std::set<std::string>{"compact", "standard", "tall"}.contains(
              height->valuestring) ||
          !cJSON_IsNumber(columns) || columns->valuedouble < 2 ||
          columns->valuedouble > 6 ||
          std::trunc(columns->valuedouble) != columns->valuedouble)
        return false;
      if (tab_visible && cJSON_IsTrue(shown) && cJSON_IsFalse(include_new) &&
          cJSON_GetArraySize(pins) == 0) return false;
    }
    if (tab_visible && !any_visible_section) return false;
  }
  return any_visible_tab;
}
#endif

bool store_safe_shape(const std::string &body, bool &service_error,
                      unsigned &product_count, std::string &category_id) {
  service_error = false;
  product_count = 0;
  category_id.clear();
  if (body.size() < 2 || body.size() > max_projection ||
      body.find('\0') != std::string::npos) return false;
  onion_cjson::Root root(body.data(), body.size());
  if (!root || !cJSON_IsObject(root.get())) return false;
  const cJSON *error = cJSON_GetObjectItemCaseSensitive(root.get(), "error");
  if (cJSON_IsString(error)) {
    service_error = true;
    return false;
  }
  const cJSON *view = cJSON_GetObjectItemCaseSensitive(root.get(), "view");
  const cJSON *category =
      cJSON_GetObjectItemCaseSensitive(root.get(), "categoryResponse");
  const cJSON *pages =
      cJSON_GetObjectItemCaseSensitive(root.get(), "categoryPages");
  const cJSON *layout =
      cJSON_GetObjectItemCaseSensitive(root.get(), "nativeStoreLayout");
#if defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
  const cJSON *layout_v2 =
      cJSON_GetObjectItemCaseSensitive(root.get(), "nativeStoreLayoutV2");
#endif
  unsigned top_keys = 0;
  for (const cJSON *item = root.get()->child; item; item = item->next)
    ++top_keys;
  if (!cJSON_IsObject(view) || !cJSON_IsObject(category) ||
      !cJSON_IsArray(pages) || cJSON_GetArraySize(pages) < 1 ||
      cJSON_GetArraySize(pages) > 50 ||
      (top_keys != 3 && top_keys != 4) ||
      (top_keys == 4 &&
#if defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
       !((layout && !layout_v2 && native_layout_shape(layout)) ||
         (layout_v2 && !layout && native_layout_v2_shape(layout_v2)))
#else
       !native_layout_shape(layout)
#endif
      )) return false;
  std::size_t nodes = 0;
  if (!safe_tree(root.get(), 0, nodes)) return false;
  const cJSON *total =
      cJSON_GetObjectItemCaseSensitive(category, "totalNumProducts");
  if (!cJSON_IsNumber(total) || total->valuedouble < 1 ||
      total->valuedouble > 1000 ||
      total->valuedouble != static_cast<int>(total->valuedouble)) return false;
  product_count = static_cast<unsigned>(total->valuedouble);
  const cJSON *id =
      cJSON_GetObjectItemCaseSensitive(category, "categoryId");
  if (cJSON_IsString(id) && id->valuestring) {
    const std::string_view value(id->valuestring);
    if (value.size() == 36) {
      bool valid = true;
      for (std::size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
        if ((dash && c != '-') || (!dash &&
            !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))) valid = false;
      }
      if (valid) category_id.assign(value);
    }
  }
  return true;
}

bool status_state(std::string_view state) {
  static constexpr std::string_view allowed[] = {
      "idle", "invalid_id", "not_signed_in", "busy",
      "package_unavailable", "invalid_ticket", "installer_unavailable",
      "installer_rejected", "accepted", "uncertain", "completed",
      "failed", "canceled"};
  return std::find(std::begin(allowed), std::end(allowed), state) !=
         std::end(allowed);
}

bool status_bytes(const cJSON *value) {
  return cJSON_IsNumber(value) && std::isfinite(value->valuedouble) &&
         value->valuedouble >= 0 && value->valuedouble <= 9007199254740991.0 &&
         std::trunc(value->valuedouble) == value->valuedouble;
}

StoreResidentReply query_frame(StoreResidentIo &io, char operation,
                               std::size_t maximum,
                               std::string_view product_id = {}) {
  StoreResidentReply reply;
  if ((!product_id.empty() &&
       (operation != 'L' || !synthetic_product_id(product_id))) ||
      (operation == 'L' && product_id.empty())) return reply;
  const int fd = io.connect_loopback();
  if (fd < 0) return reply;
  SocketGuard socket{io, fd};
  const auto started = std::chrono::steady_clock::now();
  const char request[] = {'K', 'F', 'C', 'Q', operation};
  if (!send_exact(io, fd, request, sizeof(request), started)) {
    reply.result = StoreResidentResult::io_error;
    return reply;
  }
  if (operation == 'L') {
    const std::uint8_t length = 36;
    if (!send_exact(io, fd, &length, 1, started) ||
        !send_exact(io, fd, product_id.data(), product_id.size(), started)) {
      reply.result = StoreResidentResult::io_error;
      return reply;
    }
  }
  std::uint8_t header[8]{};
  if (!recv_exact(io, fd, header, sizeof(header), started)) {
    reply.result = StoreResidentResult::io_error;
    return reply;
  }
  if (std::memcmp(header, "KFC2", 4) != 0) {
    reply.result = StoreResidentResult::invalid_frame;
    return reply;
  }
  const std::uint32_t length =
      (static_cast<std::uint32_t>(header[4]) << 24) |
      (static_cast<std::uint32_t>(header[5]) << 16) |
      (static_cast<std::uint32_t>(header[6]) << 8) | header[7];
  if (!length || length > maximum) {
    reply.result = StoreResidentResult::oversized_frame;
    return reply;
  }
  reply.projection.assign(length, '\0');
  if (!recv_exact(io, fd, reply.projection.data(), length, started)) {
    reply.projection.clear();
    reply.result = StoreResidentResult::io_error;
    return reply;
  }
  reply.result = StoreResidentResult::ready;
  return reply;
}

} // namespace

namespace {

StoreResidentReply fetch_projection(StoreResidentIo &io, char operation) {
  StoreResidentReply reply = query_frame(io, operation, max_projection);
  if (reply.result != StoreResidentResult::ready) return reply;
  bool service_error = false;
  if (!store_safe_shape(reply.projection, service_error,
                        reply.product_count, reply.category_id)) {
    reply.projection.clear();
    reply.result = service_error ? StoreResidentResult::service_error :
                                   StoreResidentResult::unsafe_projection;
    return reply;
  }
  return reply;
}

} // namespace

StoreResidentReply fetch_store_safe_projection(StoreResidentIo &io) {
  return fetch_projection(io, 'P');
}

StoreResidentReply fetch_store_authenticated_projection(StoreResidentIo &io) {
  return fetch_projection(io, 'R');
}

StoreResidentStatus fetch_store_resident_status(StoreResidentIo &io) {
  StoreResidentStatus status;
  StoreResidentReply frame = query_frame(io, 'S', 2048);
  status.result = frame.result;
  if (frame.result != StoreResidentResult::ready) return status;
  onion_cjson::Root root(frame.projection.data(), frame.projection.size());
  const cJSON *ready = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "ready") : nullptr;
  const cJSON *install = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "installEnabled") : nullptr;
  const cJSON *state = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "state") : nullptr;
  const cJSON *downloaded = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "downloadedBytes") : nullptr;
  const cJSON *total = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "totalBytes") : nullptr;
  const cJSON *product = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "productId") : nullptr;
  const cJSON *native_result = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "nativeResult") : nullptr;
  const cJSON *active_product = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "activeStoreProductId") :
      nullptr;
  const cJSON *reinstallable = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "reinstallableProductIds") :
      nullptr;
  unsigned fields = 0;
  if (root && cJSON_IsObject(root.get()))
    for (const cJSON *item = root.get()->child; item; item = item->next)
      ++fields;
  if (!cJSON_IsBool(ready) || !cJSON_IsBool(install) ||
      !cJSON_IsString(state) || !state->valuestring ||
      !status_state(state->valuestring) ||
      !status_bytes(downloaded) || !status_bytes(total) ||
      downloaded->valuedouble > total->valuedouble ||
      fields != (6u + (product ? 1u : 0u) + (native_result ? 1u : 0u) +
                 (active_product ? 1u : 0u)) ||
      (native_result && (!cJSON_IsNumber(native_result) ||
       native_result->valuedouble < -2147483648.0 ||
       native_result->valuedouble > 2147483647.0 ||
       native_result->valuedouble != native_result->valueint ||
       std::string_view(state->valuestring) != "failed")) ||
      (product && (!cJSON_IsString(product) || !product->valuestring ||
       (product->valuestring[0] && !synthetic_product_id(product->valuestring)))) ||
      (active_product && (!cJSON_IsString(active_product) ||
          !active_product->valuestring ||
          (active_product->valuestring[0] &&
           (!synthetic_product_id(active_product->valuestring) ||
            (std::strcmp(state->valuestring, "accepted") != 0 &&
             std::strcmp(state->valuestring, "completed") != 0 &&
             std::strcmp(state->valuestring, "failed") != 0 &&
             std::strcmp(state->valuestring, "canceled") != 0))))) ||
      !cJSON_IsArray(reinstallable) ||
      cJSON_GetArraySize(reinstallable) > 32) {
    status.result = StoreResidentResult::unsafe_projection;
    return status;
  }
  std::set<std::string> unique_ids;
  for (const cJSON *item = reinstallable->child; item; item = item->next) {
    if (!cJSON_IsString(item) || !item->valuestring ||
        !synthetic_product_id(item->valuestring) ||
        !unique_ids.insert(item->valuestring).second) {
      status.result = StoreResidentResult::unsafe_projection;
      return status;
    }
    status.reinstallable_product_ids.emplace_back(item->valuestring);
  }
  status.ready = cJSON_IsTrue(ready);
  status.install_enabled = cJSON_IsTrue(install);
  status.state = state->valuestring;
  if (active_product)
    status.active_store_product_id = active_product->valuestring;
  status.downloaded_bytes =
      static_cast<std::uint64_t>(downloaded->valuedouble);
  status.total_bytes = static_cast<std::uint64_t>(total->valuedouble);
  status.native_result = native_result ? native_result->valueint : 0;
  return status;
}

StoreResidentProductAbsence fetch_store_product_absence(
    StoreResidentIo &io, std::string_view product_id) {
  StoreResidentProductAbsence absence;
  if (!synthetic_product_id(product_id)) return absence;
  const StoreResidentReply frame = query_frame(io, 'L', 64, product_id);
  absence.result = frame.result;
  if (frame.result != StoreResidentResult::ready) return absence;
  onion_cjson::Root root(frame.projection.data(), frame.projection.size());
  const cJSON *value = root ?
      cJSON_GetObjectItemCaseSensitive(root.get(), "reinstallable") : nullptr;
  unsigned fields = 0;
  if (root && cJSON_IsObject(root.get()))
    for (const cJSON *item = root.get()->child; item; item = item->next)
      ++fields;
  if (fields != 1 || !cJSON_IsBool(value)) {
    absence.result = StoreResidentResult::unsafe_projection;
    return absence;
  }
  absence.reinstallable = cJSON_IsTrue(value);
  return absence;
}

StoreResidentAccount fetch_store_account_state(StoreResidentIo &io) {
  StoreResidentAccount account;
  StoreResidentReply frame = query_frame(io, 'A', 1024);
  account.result = frame.result;
  if (frame.result != StoreResidentResult::ready) return account;
  onion_cjson::Root root(frame.projection.data(), frame.projection.size());
  if (!root || !cJSON_IsObject(root.get())) {
    account.result = StoreResidentResult::unsafe_projection;
    return account;
  }
  std::size_t nodes = 0;
  if (!safe_tree(root.get(), 0, nodes)) {
    account.result = StoreResidentResult::unsafe_projection;
    return account;
  }
  const cJSON *state = cJSON_GetObjectItemCaseSensitive(root.get(), "state");
  if (!cJSON_IsString(state) || !state->valuestring) {
    account.result = StoreResidentResult::unsafe_projection;
    return account;
  }
  unsigned fields = 0;
  for (const cJSON *item = root.get()->child; item; item = item->next)
    ++fields;
  const cJSON *console_id =
      cJSON_GetObjectItemCaseSensitive(root.get(), "consoleId");
  if (console_id) {
    if (!cJSON_IsString(console_id) || !console_id->valuestring ||
        std::strlen(console_id->valuestring) != 36) {
      account.result = StoreResidentResult::unsafe_projection;
      return account;
    }
    const std::string_view id(console_id->valuestring);
    for (std::size_t i = 0; i < id.size(); ++i) {
      const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
      if ((dash && id[i] != '-') || (!dash &&
          !((id[i] >= '0' && id[i] <= '9') ||
            (id[i] >= 'a' && id[i] <= 'f')))) {
        account.result = StoreResidentResult::unsafe_projection;
        return account;
      }
    }
    account.console_id = std::string(id);
  }
  const std::string_view value(state->valuestring);
  if (value == "signed_out" && fields == 1) {
    account.state = StoreAccountState::signed_out;
  } else if (value == "signed_in" &&
             (fields == 1 || (fields == 2 && console_id))) {
    account.state = StoreAccountState::signed_in;
  } else if (value == "pending" && fields == 2 && console_id) {
    account.state = StoreAccountState::pending;
  } else if (value == "pending" && fields == 4) {
    const cJSON *code = cJSON_GetObjectItemCaseSensitive(root.get(), "code");
    const cJSON *uri = cJSON_GetObjectItemCaseSensitive(root.get(), "verificationUri");
    const cJSON *expires = cJSON_GetObjectItemCaseSensitive(root.get(), "expiresAt");
    if (!cJSON_IsString(code) || !code->valuestring ||
        !cJSON_IsString(uri) || !uri->valuestring ||
        !cJSON_IsString(expires) || !expires->valuestring) {
      account.result = StoreResidentResult::unsafe_projection;
      return account;
    }
    account.code = code->valuestring;
    account.verification_uri = uri->valuestring;
    account.expires_at = expires->valuestring;
    const auto valid_code = [](std::string_view code) {
      if (code.size() != 11 || code[5] != '-') return false;
      for (std::size_t i = 0; i < code.size(); ++i) {
        if (i == 5) continue;
        const char ch = code[i];
        if (!((ch >= 'A' && ch <= 'H') || (ch >= 'J' && ch <= 'N') ||
              (ch >= 'P' && ch <= 'Z') || (ch >= '2' && ch <= '9')))
          return false;
      }
      return true;
    };
    const std::size_t pairing_path = account.verification_uri.find("/pair?code=");
    const std::string_view scheme = account.verification_uri.starts_with("https://") ?
        "https://" : "http://";
    if (!valid_code(account.code) || pairing_path == std::string::npos ||
        pairing_path <= scheme.size() || pairing_path > 255 ||
        !account.verification_uri.starts_with(scheme) ||
        account.verification_uri.size() > 512 ||
        account.verification_uri.find_first_of("@# \t\r\n") != std::string::npos ||
        account.verification_uri.substr(pairing_path) !=
            std::string("/pair?code=") + account.code ||
        account.expires_at.size() != 24 ||
        account.expires_at[10] != 'T' ||
        account.expires_at[23] != 'Z') {
      account.result = StoreResidentResult::unsafe_projection;
      return account;
    }
    account.state = StoreAccountState::pending;
  } else if (value == "error" &&
             (fields == 2 || (fields == 3 && console_id))) {
    const cJSON *reason = cJSON_GetObjectItemCaseSensitive(root.get(), "reason");
    if (!cJSON_IsString(reason) || !reason->valuestring) {
      account.result = StoreResidentResult::unsafe_projection;
      return account;
    }
    account.reason = reason->valuestring;
    static constexpr std::string_view allowed[] = {
      "server_not_configured", "pairing_unavailable", "pairing_invalid",
      "pairing_expired", "pairing_denied", "pairing_failed", "pairing_limit",
      "secure_transport_required", "console_invalid", "console_denied",
      "console_unavailable"};
    if (std::find(std::begin(allowed), std::end(allowed), account.reason) ==
        std::end(allowed)) {
      account.result = StoreResidentResult::unsafe_projection;
      return account;
    }
    account.state = StoreAccountState::error;
  } else {
    account.result = StoreResidentResult::unsafe_projection;
  }
  return account;
}

StoreResidentQueue fetch_store_queue(StoreResidentIo &io) {
  StoreResidentQueue queue;
  StoreResidentReply frame = query_frame(io, 'Q', 16 * 1024);
  queue.result = frame.result;
  if (frame.result != StoreResidentResult::ready) return queue;
  onion_cjson::Root root(frame.projection.data(), frame.projection.size());
  if (!root || !cJSON_IsObject(root.get())) {
    queue.result = StoreResidentResult::unsafe_projection;
    return queue;
  }
  const cJSON *error = cJSON_GetObjectItemCaseSensitive(root.get(), "error");
  if (error) {
    queue.result = StoreResidentResult::service_error;
    return queue;
  }
  std::size_t nodes = 0;
  if (!safe_tree(root.get(), 0, nodes)) {
    queue.result = StoreResidentResult::unsafe_projection;
    return queue;
  }
  const auto field_count = [](const cJSON *object) {
    unsigned count = 0;
    for (const cJSON *item = object->child; item; item = item->next) ++count;
    return count;
  };
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(root.get(), "version");
  const cJSON *online = cJSON_GetObjectItemCaseSensitive(root.get(), "online");
  const cJSON *truncated = cJSON_GetObjectItemCaseSensitive(root.get(), "truncated");
  const cJSON *unmapped = cJSON_GetObjectItemCaseSensitive(root.get(), "unmappedCount");
  const cJSON *items = cJSON_GetObjectItemCaseSensitive(root.get(), "items");
  if (field_count(root.get()) != 5 || !cJSON_IsNumber(version) ||
      version->valuedouble != 1 || !cJSON_IsBool(online) ||
      !cJSON_IsBool(truncated) || !status_bytes(unmapped) ||
      unmapped->valuedouble > 1000 || !cJSON_IsArray(items) ||
      cJSON_GetArraySize(items) > 50) {
    queue.result = StoreResidentResult::unsafe_projection;
    return queue;
  }
  static constexpr std::string_view phases[] = {
      "queued", "downloading", "installing", "canceling", "submitted",
      "completed", "failed", "canceled"};
  for (const cJSON *item = items->child; item; item = item->next) {
    if (!cJSON_IsObject(item) || field_count(item) != 6) {
      queue.result = StoreResidentResult::unsafe_projection;
      return queue;
    }
    const cJSON *product = cJSON_GetObjectItemCaseSensitive(item, "productId");
    const cJSON *phase = cJSON_GetObjectItemCaseSensitive(item, "phase");
    const cJSON *bytes = cJSON_GetObjectItemCaseSensitive(item, "bytes");
    const cJSON *total = cJSON_GetObjectItemCaseSensitive(item, "total");
    const cJSON *progress = cJSON_GetObjectItemCaseSensitive(item, "progress");
    const cJSON *stalled = cJSON_GetObjectItemCaseSensitive(item, "stalled");
    if (!cJSON_IsString(product) || !product->valuestring ||
        !synthetic_product_id(product->valuestring) ||
        !cJSON_IsString(phase) || !phase->valuestring ||
        std::find(std::begin(phases), std::end(phases),
                  std::string_view(phase->valuestring)) == std::end(phases) ||
        !status_bytes(bytes) || !status_bytes(total) ||
        bytes->valuedouble > total->valuedouble ||
        !status_bytes(progress) || progress->valuedouble > 100 ||
        !cJSON_IsBool(stalled)) {
      queue.result = StoreResidentResult::unsafe_projection;
      return queue;
    }
  }
  queue.json = std::move(frame.projection);
  return queue;
}

StoreResidentSaved fetch_store_saved(StoreResidentIo &io) {
  StoreResidentSaved saved;
  StoreResidentReply frame = query_frame(io, 'W', 16 * 1024);
  saved.result = frame.result;
  if (frame.result != StoreResidentResult::ready) return saved;
  onion_cjson::Root root(frame.projection.data(), frame.projection.size());
  if (!root || !cJSON_IsObject(root.get())) {
    saved.result = StoreResidentResult::unsafe_projection;
    return saved;
  }
  if (cJSON_GetObjectItemCaseSensitive(root.get(), "error")) {
    saved.result = StoreResidentResult::service_error;
    return saved;
  }
  std::size_t nodes = 0;
  if (!safe_tree(root.get(), 0, nodes)) {
    saved.result = StoreResidentResult::unsafe_projection;
    return saved;
  }
  const cJSON *version = cJSON_GetObjectItemCaseSensitive(root.get(), "version");
  const cJSON *items = cJSON_GetObjectItemCaseSensitive(root.get(), "items");
  unsigned keys = 0;
  for (const cJSON *item = root.get()->child; item; item = item->next) ++keys;
  if (keys != 2 || !cJSON_IsNumber(version) ||
      version->valuedouble != 1 || !cJSON_IsArray(items) ||
      cJSON_GetArraySize(items) > 200) {
    saved.result = StoreResidentResult::unsafe_projection;
    return saved;
  }
  std::set<std::string> unique;
  for (const cJSON *item = items->child; item; item = item->next) {
    if (!cJSON_IsString(item) || !item->valuestring ||
        !synthetic_product_id(item->valuestring) ||
        !unique.insert(item->valuestring).second) {
      saved.result = StoreResidentResult::unsafe_projection;
      return saved;
    }
  }
  saved.json = std::move(frame.projection);
  return saved;
}

} // namespace homebrew_tab
