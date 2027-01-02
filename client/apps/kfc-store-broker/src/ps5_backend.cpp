#include "ps5_transport.hpp"
#include "native_store_layout_v2.hpp"
#include "secret.hpp"

#include <jansson.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <set>
#include <string>
#include <string_view>

extern "C" {
int sceNetPoolCreate(const char *, int, int);
int sceNetPoolDestroy(int);
int sceSslInit(std::size_t);
int sceSslTerm(int);
int sceHttpInit(int, int, std::size_t);
int sceHttpTerm(int);
int sceHttpCreateTemplate(int, const char *, int, int);
int sceHttpDeleteTemplate(int);
int sceHttpSetAutoRedirect(int, int);
int sceHttpSetResolveTimeOut(int, std::uint32_t);
int sceHttpSetConnectTimeOut(int, std::uint32_t);
int sceHttpSetSendTimeOut(int, std::uint32_t);
int sceHttpSetRecvTimeOut(int, std::uint32_t);
int sceHttpCreateConnectionWithURL(int, const char *, int);
int sceHttpDeleteConnection(int);
int sceHttpCreateRequestWithURL(int, int, const char *, std::uint64_t);
int sceHttpDeleteRequest(int);
int sceHttpAddRequestHeader(int, const char *, const char *, std::uint32_t);
int sceHttpSendRequest(int, const void *, std::size_t);
int sceHttpGetStatusCode(int, int *);
int sceHttpReadData(int, void *, std::size_t);
}

namespace kfc::store_broker {
namespace {

struct Handles {
    int pool = -1;
    int ssl = -1;
    int http = -1;
    int templ = -1;
    int connection = -1;
    int request = -1;
    ~Handles() {
        if (request >= 0) (void)sceHttpDeleteRequest(request);
        if (connection >= 0) (void)sceHttpDeleteConnection(connection);
        if (templ >= 0) (void)sceHttpDeleteTemplate(templ);
        if (http >= 0) (void)sceHttpTerm(http);
        if (ssl >= 0) (void)sceSslTerm(ssl);
        if (pool >= 0) (void)sceNetPoolDestroy(pool);
    }
};

struct JsonRoot {
    json_t *value = nullptr;
    explicit JsonRoot(std::string_view bytes) {
        json_error_t error{};
        value = json_loadb(bytes.data(), bytes.size(), JSON_REJECT_DUPLICATES,
                           &error);
        if (!json_is_object(value)) {
            if (value) json_decref(value);
            value = nullptr;
        }
    }
    ~JsonRoot() { if (value) json_decref(value); }
    JsonRoot(const JsonRoot &) = delete;
    JsonRoot &operator=(const JsonRoot &) = delete;
};

bool field(json_t *object, const char *key, std::size_t max,
           std::string &out) {
    json_t *value = json_object_get(object, key);
    if (!json_is_string(value) || json_string_length(value) > max) return false;
    const char *bytes = json_string_value(value);
    out.assign(bytes, json_string_length(value));
    return out.find('\0') == std::string::npos;
}

bool nonnegative(json_t *object, const char *key, std::uint64_t &out) {
    json_t *value = json_object_get(object, key);
    if (!json_is_integer(value) || json_integer_value(value) < 0) return false;
    out = static_cast<std::uint64_t>(json_integer_value(value));
    return true;
}

bool bounded_unsigned(json_t *object, const char *key, unsigned max,
                      unsigned &out) {
    std::uint64_t value = 0;
    if (!nonnegative(object, key, value) || value > max) return false;
    out = static_cast<unsigned>(value);
    return true;
}

bool product_id_valid(std::string_view id) {
    constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
    if (id.size() != prefix.size() + 16 || !id.starts_with(prefix))
        return false;
    return std::all_of(id.begin() + prefix.size(), id.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
    });
}

bool package_id_valid(std::string_view id) {
    return id.size() == 24 &&
        std::all_of(id.begin(), id.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        });
}

bool game_id_valid(std::string_view id) {
    return id.size() >= 3 && id.size() <= 80 &&
        std::all_of(id.begin(), id.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                   (c >= 'a' && c <= 'z') || c == '_' || c == '-';
        });
}

bool safe_store_tree(json_t *node, unsigned depth = 0) {
    if (!node || depth > 32) return false;
    if (json_is_object(node)) {
        const char *key = nullptr;
        json_t *value = nullptr;
        json_object_foreach(node, key, value) {
            std::string lowered(key);
            for (char &c : lowered)
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            if (lowered == "packageid" || lowered == "packageselections" ||
                lowered == "token" || lowered == "bearer" ||
                lowered == "authorization" || lowered == "ticket" ||
                !safe_store_tree(value, depth + 1)) return false;
        }
    } else if (json_is_array(node)) {
        const std::size_t count = json_array_size(node);
        for (std::size_t i = 0; i < count; ++i)
            if (!safe_store_tree(json_array_get(node, i), depth + 1))
                return false;
    }
    return true;
}

bool valid_native_layout(json_t *layout,
                         const std::set<std::string> &visible_ids) {
    if (!json_is_object(layout) || json_object_size(layout) != 3 ||
        !json_is_integer(json_object_get(layout, "version")) ||
        json_integer_value(json_object_get(layout, "version")) != 1)
        return false;
    json_t *tabs = json_object_get(layout, "tabs");
    json_t *sections = json_object_get(layout, "sections");
    if (!json_is_array(tabs) || json_array_size(tabs) != 5 ||
        !json_is_array(sections) || json_array_size(sections) != 35)
        return false;
    const std::set<std::string> allowed_tabs = {
        "LATEST", "CLLCTNS", "DEALS", "SUBSCRIPTIONS", "BROWSE"};
    const std::set<std::string> allowed_pools = {
        "auto", "all", "base", "ps5", "ps4", "update", "dlc", "extras"};
    const std::set<std::string> allowed_art = {
        "auto", "campaign", "hero", "cover"};
    std::set<std::string> tab_ids, section_keys;
    for (std::size_t i = 0; i < json_array_size(tabs); ++i) {
        json_t *tab = json_array_get(tabs, i);
        std::string id, label;
        if (!json_is_object(tab) || json_object_size(tab) != 3 ||
            !field(tab, "id", 20, id) || !field(tab, "label", 160, label) ||
            label.empty() || !json_is_boolean(json_object_get(tab, "visible")) ||
            !allowed_tabs.contains(id) || !tab_ids.insert(id).second)
            return false;
    }
    for (std::size_t i = 0; i < json_array_size(sections); ++i) {
        json_t *section = json_array_get(sections, i);
        std::string key, title, featured, headline, summary, art, pool;
        const std::size_t section_fields = json_object_size(section);
        if (!json_is_object(section) ||
            (section_fields != 11 && section_fields != 12) ||
            !field(section, "key", 100, key) || !field(section, "title", 320, title) ||
            !field(section, "featuredProductId", 36, featured) ||
            !field(section, "headline", 320, headline) ||
            !field(section, "summary", 1120, summary) ||
            !field(section, "artworkMode", 20, art) ||
            !field(section, "pool", 20, pool) || title.empty() ||
            !allowed_art.contains(art) || !allowed_pools.contains(pool) ||
            !json_is_boolean(json_object_get(section, "visible")) ||
            !json_is_boolean(json_object_get(section, "includeNew")) ||
            (!featured.empty() &&
             (!product_id_valid(featured) || !visible_ids.contains(featured))) ||
            !section_keys.insert(key).second)
            return false;
        const auto slash = key.find('/');
        if (slash == std::string::npos ||
            !tab_ids.contains(key.substr(0, slash)) || slash + 1 == key.size())
            return false;
        json_t *pins = json_object_get(section, "pinnedProductIds");
        if (!json_is_array(pins) || json_array_size(pins) > 12) return false;
        std::set<std::string> pinned;
        for (std::size_t p = 0; p < json_array_size(pins); ++p) {
            json_t *value = json_array_get(pins, p);
            if (!json_is_string(value)) return false;
            const std::string_view id(json_string_value(value), json_string_length(value));
            if (!product_id_valid(id) || !visible_ids.contains(std::string(id)) ||
                !pinned.insert(std::string(id)).second)
                return false;
        }
        json_t *excluded = json_object_get(section, "excludedProductIds");
        if (section_fields == 12 &&
            (!json_is_array(excluded) || json_array_size(excluded) > 50 ||
             json_array_size(excluded) >= visible_ids.size())) return false;
        std::set<std::string> excluded_ids;
        if (excluded) {
            if (!json_is_array(excluded)) return false;
            for (std::size_t p = 0; p < json_array_size(excluded); ++p) {
                json_t *value = json_array_get(excluded, p);
                if (!json_is_string(value)) return false;
                const std::string_view id(json_string_value(value),
                                          json_string_length(value));
                if (!product_id_valid(id) || !visible_ids.contains(std::string(id)) ||
                    id == featured || pinned.contains(std::string(id)) ||
                    !excluded_ids.insert(std::string(id)).second) return false;
            }
        }
        json_t *limit = json_object_get(section, "limit");
        if (!json_is_null(limit) && (!json_is_integer(limit) ||
            json_integer_value(limit) < 1 || json_integer_value(limit) > 100))
            return false;
    }
    return true;
}

bool v2_id(std::string_view id) {
    if (id.empty() || id.size() > 40 || id.front() < 'a' ||
        id.front() > 'z') return false;
    return std::all_of(id.begin() + 1, id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') ||
               (c >= '0' && c <= '9') || c == '-';
    });
}

// Jansson guarantees UTF-8. Count UTF-16 units to match the server's string
// limits, and reject controls or leading/trailing ASCII whitespace.
bool v2_text(json_t *object, const char *key, unsigned max_units,
             bool required, std::string &out) {
    if (!field(object, key, 4 * max_units, out) ||
        (required && out.empty()) ||
        (!out.empty() && (out.front() == ' ' || out.back() == ' ')))
        return false;
    unsigned units = 0;
    for (std::size_t i = 0; i < out.size();) {
        const unsigned char lead = static_cast<unsigned char>(out[i]);
        std::uint32_t cp = 0;
        unsigned width = 0;
        if (lead < 0x80) { cp = lead; width = 1; }
        else if ((lead & 0xe0) == 0xc0) { cp = lead & 0x1f; width = 2; }
        else if ((lead & 0xf0) == 0xe0) { cp = lead & 0x0f; width = 3; }
        else if ((lead & 0xf8) == 0xf0) { cp = lead & 0x07; width = 4; }
        else return false;
        if (i + width > out.size()) return false;
        for (unsigned n = 1; n < width; ++n) {
            const unsigned char next = static_cast<unsigned char>(out[i+n]);
            if ((next & 0xc0) != 0x80) return false;
            cp = (cp << 6) | (next & 0x3f);
        }
        if (cp <= 0x1f || (cp >= 0x7f && cp <= 0x9f) ||
            cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
            return false;
        units += cp >= 0x10000 ? 2 : 1;
        if (units > max_units) return false;
        i += width;
    }
    return true;
}

bool v2_product_list(json_t *section, const char *key, std::size_t max,
                     const std::set<std::string> &visible_ids,
                     std::set<std::string> &out) {
    json_t *values = json_object_get(section, key);
    if (!json_is_array(values) || json_array_size(values) > max) return false;
    for (std::size_t i = 0; i < json_array_size(values); ++i) {
        json_t *value = json_array_get(values, i);
        if (!json_is_string(value)) return false;
        const std::string_view id(json_string_value(value),
                                  json_string_length(value));
        if (!product_id_valid(id) || !visible_ids.contains(std::string(id)) ||
            !out.insert(std::string(id)).second) return false;
    }
    return true;
}

bool valid_native_layout_v2(json_t *layout,
                            const std::set<std::string> &visible_ids) {
    if (!json_is_object(layout) || json_object_size(layout) != 2 ||
        !json_is_integer(json_object_get(layout, "version")) ||
        json_integer_value(json_object_get(layout, "version")) != 2)
        return false;
    json_t *tabs = json_object_get(layout, "tabs");
    if (!json_is_array(tabs) || json_array_size(tabs) < 1 ||
        json_array_size(tabs) > 12) return false;
    // The server caps the published v2 layout at 64 KiB independently of the
    // catalog payload. Do not let a large, nested layout reach the renderer.
    char *compact = json_dumps(layout, JSON_COMPACT);
    if (!compact) return false;
    const std::size_t layout_size = std::strlen(compact);
    std::free(compact);
    if (layout_size > 64 * 1024) return false;
    const std::set<std::string> types = {"hero", "banner", "shelf", "grid"};
    const std::set<std::string> widths = {"full", "half", "third"};
    const std::set<std::string> heights = {"compact", "standard", "tall"};
    const std::set<std::string> artwork = {"auto", "campaign", "hero", "cover"};
    const std::set<std::string> pools = {
        "auto", "all", "base", "ps5", "ps4", "update", "dlc", "extras"};
    std::set<std::string> tab_ids;
    std::size_t section_count = 0;
    bool any_visible_tab = false;
    for (std::size_t t = 0; t < json_array_size(tabs); ++t) {
        json_t *tab = json_array_get(tabs, t);
        std::string tab_id, label;
        if (!json_is_object(tab) || json_object_size(tab) != 4 ||
            !field(tab, "id", 40, tab_id) || !v2_id(tab_id) ||
            !tab_ids.insert(tab_id).second ||
            !v2_text(tab, "label", 40, true, label) ||
            !json_is_boolean(json_object_get(tab, "visible")))
            return false;
        const bool tab_visible = json_is_true(json_object_get(tab, "visible"));
        any_visible_tab |= tab_visible;
        json_t *sections = json_object_get(tab, "sections");
        if (!json_is_array(sections) || json_array_size(sections) < 1 ||
            json_array_size(sections) > 20) return false;
        section_count += json_array_size(sections);
        if (section_count > 96) return false;
        std::set<std::string> section_ids;
        bool any_visible_section = false;
        for (std::size_t s = 0; s < json_array_size(sections); ++s) {
            json_t *section = json_array_get(sections, s);
            std::string id, type, title, headline, summary, featured, art, pool;
            if (!json_is_object(section) || json_object_size(section) != 14 ||
                !field(section, "id", 40, id) || !v2_id(id) ||
                !section_ids.insert(id).second ||
                !field(section, "type", 8, type) || !types.contains(type) ||
                !v2_text(section, "title", 80, true, title) ||
                !v2_text(section, "headline", 80, false, headline) ||
                !v2_text(section, "summary", 280, false, summary) ||
                !field(section, "featuredProductId", 36, featured) ||
                (!featured.empty() &&
                 (!product_id_valid(featured) ||
                  !visible_ids.contains(featured))) ||
                !field(section, "artworkMode", 20, art) ||
                !artwork.contains(art) ||
                !field(section, "pool", 20, pool) ||
                !pools.contains(pool) ||
                !json_is_boolean(json_object_get(section, "visible")) ||
                !json_is_boolean(json_object_get(section, "includeNew")))
                return false;
            const bool visible = json_is_true(json_object_get(section, "visible"));
            any_visible_section |= visible;
            json_t *placement = json_object_get(section, "layout");
            std::string width, height;
            unsigned columns = 0;
            if (!json_is_object(placement) ||
                json_object_size(placement) != 3 ||
                !field(placement, "width", 10, width) ||
                !widths.contains(width) ||
                !field(placement, "height", 10, height) ||
                !heights.contains(height) ||
                !bounded_unsigned(placement, "columns", 6, columns) ||
                columns < 2) return false;
            std::set<std::string> pinned, excluded;
            if (!v2_product_list(section, "pinnedProductIds", 12,
                                 visible_ids, pinned) ||
                !v2_product_list(section, "excludedProductIds", 50,
                                 visible_ids, excluded) ||
                (!visible_ids.empty() &&
                 excluded.size() >= visible_ids.size()) ||
                (!featured.empty() && excluded.contains(featured)) ||
                std::any_of(pinned.begin(), pinned.end(),
                    [&](const std::string &value) {
                        return excluded.contains(value);
                    }) ||
                (tab_visible && visible &&
                 json_is_false(json_object_get(section, "includeNew")) &&
                 pinned.empty())) return false;
            json_t *limit = json_object_get(section, "limit");
            if (!json_is_null(limit) &&
                (!json_is_integer(limit) ||
                 json_integer_value(limit) < 1 ||
                 json_integer_value(limit) > 100))
                return false;
        }
        if (tab_visible && !any_visible_section) return false;
    }
    return any_visible_tab;
}

} // namespace

bool native_store_layout_v2_valid(
    json_t *layout, const std::set<std::string> &visible_ids) {
    return valid_native_layout_v2(layout, visible_ids);
}

HttpReply Ps5HttpClient::request(std::string_view method, std::string_view url,
                                  std::string_view bearer,
                                  std::string_view body,
                                  std::size_t max_body) {
    return request_with_native_layout(method, url, bearer, body, max_body, 1);
}

HttpReply Ps5HttpClient::store_projection_request(
    std::string_view url, std::string_view bearer,
    unsigned layout_version, std::size_t max_body) {
    if (!url.ends_with("/api/store/projection") ||
        (layout_version != 1 && layout_version != 2 &&
         layout_version != 3)) return {};
    return request_with_native_layout("GET", url, bearer, {}, max_body,
                                      layout_version);
}

HttpReply Ps5HttpClient::store_preview_request(
    std::string_view url, unsigned layout_version, std::size_t max_body) {
    if (!url.ends_with("/api/store/preview") ||
        (layout_version != 1 && layout_version != 2 &&
         layout_version != 3)) return {};
    return request_with_native_layout("GET", url, {}, {}, max_body,
                                      layout_version);
}

HttpReply Ps5HttpClient::request_with_native_layout(
    std::string_view method, std::string_view url,
    std::string_view bearer, std::string_view body,
    std::size_t max_body, unsigned layout_version) {
    HttpReply out;
    if ((method != "GET" && method != "POST") || url.empty() ||
        url.size() > 2048 || url.find('\0') != std::string_view::npos ||
        bearer.size() > 256 ||
        body.size() > 4096 || max_body > 2 * 1024 * 1024) return out;
    const std::string url_string(url);
    SensitiveString auth;
    if (!bearer.empty()) {
        auth.value.reserve(7 + bearer.size());
        auth.value.append("Bearer ");
        auth.value.append(bearer.data(), bearer.size());
    }
    const auto started = std::chrono::steady_clock::now();
    Handles h;
    int rc = h.pool = sceNetPoolCreate("KFC Store broker", 1024 * 1024, 0);
    if (rc >= 0) rc = h.ssl = sceSslInit(1024 * 1024);
    if (rc >= 0) rc = h.http = sceHttpInit(h.pool, h.ssl, 2 * 1024 * 1024);
    if (rc >= 0) rc = h.templ = sceHttpCreateTemplate(h.http, "KFCBroker/1.0", 2, 0);
    if (rc >= 0) rc = sceHttpSetAutoRedirect(h.templ, 0);
    if (rc >= 0) rc = sceHttpSetResolveTimeOut(h.templ, 3000000);
    if (rc >= 0) rc = sceHttpSetConnectTimeOut(h.templ, 3000000);
    if (rc >= 0) rc = sceHttpSetSendTimeOut(h.templ, 5000000);
    if (rc >= 0) rc = sceHttpSetRecvTimeOut(h.templ, 5000000);
    if (rc >= 0) rc = h.connection = sceHttpCreateConnectionWithURL(
        h.templ, url_string.c_str(), 0);
    if (rc >= 0) rc = h.request = sceHttpCreateRequestWithURL(
        h.connection, method == "POST" ? 1 : 0, url_string.c_str(), body.size());
    if (rc >= 0 && !bearer.empty()) rc = sceHttpAddRequestHeader(
        h.request, "Authorization", auth.value.c_str(), 0);
    // Only newly built helpers opt into the fourth, admin-curated Store-safe
    // field. Existing running helpers keep receiving the exact three-key
    // projection that their validators require.
    if (rc >= 0 && method == "GET" &&
        (url.ends_with("/api/store/projection") ||
         url.ends_with("/api/store/preview"))) rc = sceHttpAddRequestHeader(
        h.request, "X-KFC-Native-Layout",
        layout_version == 3 ? "3" : layout_version == 2 ? "2" : "1", 0);
    // A matching ShellUI client accepts a larger staged visual snapshot.
    // Old brokers omit this header and keep the backend's 128 KiB response.
    if (rc >= 0 && method == "GET" &&
        (url.ends_with("/api/store/projection") ||
         url.ends_with("/api/store/preview"))) rc = sceHttpAddRequestHeader(
        h.request, "X-KFC-Native-Visual-Cap", "262144", 0);
    if (rc >= 0 && method == "POST") rc = sceHttpAddRequestHeader(
        h.request, "Content-Type", "application/json", 0);
    if (rc >= 0) rc = sceHttpAddRequestHeader(
        h.request, "Accept-Encoding", "identity", 0);
    if (rc >= 0) rc = sceHttpSendRequest(
        h.request, body.empty() ? nullptr : body.data(), body.size());
    if (rc >= 0) rc = sceHttpGetStatusCode(h.request, &out.status);
    if (rc < 0) return out;
    std::array<char, 16384> chunk{};
    for (;;) {
        if (std::chrono::steady_clock::now() - started >
            std::chrono::seconds(20)) return {};
        const int got = sceHttpReadData(h.request, chunk.data(), chunk.size());
        if (got < 0) return {};
        if (got == 0) break;
        const auto count = static_cast<std::size_t>(got);
        if (count > max_body - out.body.size()) return {};
        out.body.append(chunk.data(), count);
    }
    out.reached = true;
    return out;
}

StoreProjection Ps5JsonCodec::store_projection(std::string_view response) {
    StoreProjection out;
    if (response.empty() || response.size() > 2 * 1024 * 1024) return out;
    JsonRoot root(response);
    if (!root.value || json_object_size(root.value) != 3 ||
        !json_is_integer(json_object_get(root.value, "version")) ||
        json_integer_value(json_object_get(root.value, "version")) != 1)
        return out;
    json_t *safe = json_object_get(root.value, "storeSafe");
    json_t *selections = json_object_get(root.value, "packageSelections");
    const std::size_t safe_count = json_object_size(safe);
    json_t *layout_v1 = json_object_get(safe, "nativeStoreLayout");
    json_t *layout_v2 = json_object_get(safe, "nativeStoreLayoutV2");
    if (!json_is_object(safe) || (safe_count != 3 && safe_count != 4) ||
        !json_is_object(json_object_get(safe, "view")) ||
        !json_is_object(json_object_get(safe, "categoryResponse")) ||
        !json_is_array(json_object_get(safe, "categoryPages")) ||
        (safe_count == 4 &&
         (json_is_object(layout_v1) == json_is_object(layout_v2))) ||
        (safe_count == 3 && (layout_v1 || layout_v2)) ||
        !json_is_array(selections) || !safe_store_tree(safe)) return {};
    const std::size_t count = json_array_size(selections);
    json_t *pages = json_object_get(safe, "categoryPages");
    const std::size_t page_count = json_array_size(pages);
    if (count == 0 || count > 1000 || page_count == 0 || page_count > 50 ||
        page_count != (count + 19) / 20 ||
        !json_equal(json_object_get(safe, "categoryResponse"),
                    json_array_get(pages, 0))) return {};

    std::set<std::string> visible_ids;
    for (std::size_t p = 0; p < page_count; ++p) {
        json_t *page = json_array_get(pages, p);
        unsigned total = 0, limit = 0, offset = 0, num = 0;
        if (!json_is_object(page) ||
            !bounded_unsigned(page, "totalNumProducts", 1000, total) ||
            !bounded_unsigned(page, "limit", 20, limit) ||
            !bounded_unsigned(page, "offset", 1000, offset) ||
            !bounded_unsigned(page, "numProducts", 20, num) ||
            total != count || limit != 20 || offset != p * 20)
            return {};
        json_t *products = json_object_get(page, "products");
        if (!json_is_array(products) || json_array_size(products) != num ||
            num != std::min<std::size_t>(20, count - p * 20)) return {};
        for (std::size_t i = 0; i < num; ++i) {
            json_t *product = json_array_get(products, i);
            std::string id;
            if (!json_is_object(product) || !field(product, "id", 36, id) ||
                !product_id_valid(id) || !visible_ids.insert(id).second)
                return {};
        }
    }
    if (visible_ids.size() != count) return {};
    if (safe_count == 4 &&
        ((layout_v1 && !valid_native_layout(layout_v1, visible_ids)) ||
         (layout_v2 && !valid_native_layout_v2(layout_v2, visible_ids))))
        return {};
    std::set<std::string> selected_ids;
    std::set<std::string> package_ids;
    out.selections.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        json_t *row = json_array_get(selections, i);
        std::string product, package, game, kind;
        if (!json_is_object(row) || json_object_size(row) != 4 ||
            !field(row, "storeProductId", 36, product) ||
            !field(row, "packageId", 24, package) ||
            !field(row, "gameId", 80, game) ||
            !field(row, "kind", 8, kind) ||
            !product_id_valid(product) || !package_id_valid(package) ||
            !game_id_valid(game) ||
            (kind != "base" && kind != "update" && kind != "dlc") ||
            !visible_ids.contains(product) ||
            !selected_ids.insert(product).second ||
            !package_ids.insert(package).second) return {};
        out.selections.push_back({std::move(product), std::move(package)});
    }
    // Version 2 is size-checked by the server as UTF-8 JSON. Preserve that
    // representation so an otherwise valid 128 KiB layout is not inflated
    // by ASCII escaping before ShellUI stages it.
    char *encoded = json_dumps(
        safe, JSON_COMPACT | (layout_v2 ? 0 : JSON_ENSURE_ASCII));
    if (!encoded) return {};
    const std::size_t length = std::strlen(encoded);
    if (length > 0 && length <= 2 * 1024 * 1024)
        out.store_safe_json.assign(encoded, length);
    std::free(encoded);
    out.valid = !out.store_safe_json.empty();
    if (out.valid && safe_count == 4)
        out.native_layout_version = layout_v2 ? 2 : 1;
    return out;
}

CatalogPage Ps5JsonCodec::catalog_page(std::string_view json,
                                        std::string_view package_id) {
    CatalogPage out;
    JsonRoot root(json);
    if (!root.value ||
        !bounded_unsigned(root.value, "page", 2000, out.page) ||
        !bounded_unsigned(root.value, "pageSize", 500, out.page_size) ||
        !bounded_unsigned(root.value, "total", 100000, out.total)) return {};
    json_t *games = json_object_get(root.value, "games");
    if (!json_is_array(games) || json_array_size(games) > 500) return {};
    const std::size_t count = json_array_size(games);
    for (std::size_t g = 0; g < count; ++g) {
        json_t *game = json_array_get(games, g);
        json_t *packages = json_object_get(game, "packages");
        if (!json_is_object(game) || !json_is_array(packages) ||
            json_array_size(packages) > 500) return {};
        const std::size_t pkg_count = json_array_size(packages);
        for (std::size_t p = 0; p < pkg_count; ++p) {
            json_t *pkg = json_array_get(packages, p);
            if (!json_is_object(pkg)) return {};
            std::string id;
            if (!field(pkg, "id", 24, id)) return {};
            if (id != package_id) continue;
            PackageInfo candidate;
            candidate.id = id;
            if (!field(pkg, "name", 160, candidate.name) ||
                !field(pkg, "contentId", 47, candidate.content_id)) return {};
            // Optional for older catalog fixtures. Reinstall absence proof is
            // available only when all three fields validate in the broker.
            (void)field(pkg, "titleId", 9, candidate.title_id);
            (void)field(pkg, "platform", 3, candidate.platform);
            (void)field(pkg, "kind", 6, candidate.kind);
            out.package = candidate;
            out.found = true;
        }
    }
    out.valid = true;
    return out;
}

TicketReply Ps5JsonCodec::ticket(std::string_view json) {
    TicketReply out;
    JsonRoot root(json);
    if (!root.value || !field(root.value, "mode", 32, out.mode) ||
        !field(root.value, "url", 2048, out.url) ||
        !field(root.value, "packageId", 24, out.package_id) ||
        !field(root.value, "jobId", 36, out.job_id) ||
        !field(root.value, "expiresAt", 24, out.expires_at) ||
        !field(root.value, "filename", 255, out.filename)) return {};
    return out;
}

JobStatus Ps5JsonCodec::job(std::string_view json,
                             std::string_view expected_job_id) {
    JobStatus out;
    JsonRoot root(json);
    if (!root.value) return out;
    json_t *job = json_object_get(root.value, "job");
    if (!json_is_object(job)) return out;
    std::string id;
    if (!field(job, "id", 36, id) || id != expected_job_id ||
        !field(job, "phase", 32, out.phase) ||
        !nonnegative(job, "bytes", out.bytes) ||
        !nonnegative(job, "total", out.total) || out.bytes > out.total)
        return {};
    out.available = true;
    return out;
}

bool Ps5JsonCodec::session(std::string_view config_json,
                            std::string_view session_json,
                            NativeSessionInput &out) {
    JsonRoot config(config_json);
    JsonRoot session(session_json);
    if (!config.value || !session.value ||
        !json_is_integer(json_object_get(config.value, "version")) ||
        json_integer_value(json_object_get(config.value, "version")) != 1 ||
        !json_is_integer(json_object_get(session.value, "version")) ||
        json_integer_value(json_object_get(session.value, "version")) != 2 ||
        !field(config.value, "url", 255, out.selected_origin) ||
        !field(session.value, "serverUrl", 255, out.saved_origin) ||
        !field(session.value, "token", 256, out.bearer)) return false;
    return true;
}

bool Ps5JsonCodec::auth_me(std::string_view json) {
    JsonRoot root(json);
    if (!root.value) return false;
    json_t *user = json_object_get(root.value, "user");
    if (!json_is_object(user)) return false;
    std::string username;
    return field(user, "username", 120, username) && !username.empty();
}

} // namespace kfc::store_broker
