#include "store_guest_preview.hpp"
#include "../include/native_store_layout_v2.hpp"

#include <jansson.h>

#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <string_view>

namespace kfc::store_broker::resident {
namespace {

constexpr std::size_t max_projection = 2 * 1024 * 1024;

bool integer_is(json_t *object, const char *key, json_int_t expected) {
    json_t *value = json_object_get(object, key);
    return json_is_integer(value) && json_integer_value(value) == expected;
}

bool public_tree(json_t *node, unsigned depth = 0) {
    if (!node || depth > 32) return false;
    if (json_is_object(node)) {
        const char *key = nullptr;
        json_t *value = nullptr;
        json_object_foreach(node, key, value) {
            std::string lowered(key);
            for (char &ch : lowered)
                if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            if (lowered == "packageid" || lowered == "packageselections" ||
                lowered == "storeproductid" || lowered == "contentid" ||
                lowered == "downloadurl" || lowered == "ticket" ||
                lowered == "token" || lowered == "bearer" ||
                lowered == "authorization" || lowered == "password" ||
                lowered == "secret" || lowered == "installenabled" ||
                !public_tree(value, depth + 1)) return false;
        }
    } else if (json_is_array(node)) {
        const std::size_t count = json_array_size(node);
        for (std::size_t i = 0; i < count; ++i)
            if (!public_tree(json_array_get(node, i), depth + 1)) return false;
    }
    return true;
}

bool synthetic_product_id(json_t *value) {
    constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
    if (!json_is_string(value) || json_string_length(value) != 36) return false;
    const std::string_view id(json_string_value(value), json_string_length(value));
    if (!id.starts_with(prefix)) return false;
    for (char ch : id.substr(prefix.size()))
        if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')))
            return false;
    return true;
}

} // namespace

bool guest_preview_safe(std::string_view body, std::string &store_safe_json,
                        bool allow_v2) {
    store_safe_json.clear();
    if (body.empty() || body.size() > max_projection) return false;
    json_error_t error{};
    json_t *root = json_loadb(body.data(), body.size(),
                              JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root) json_decref(root);
        return false;
    }
    json_t *safe = json_object_get(root, "storeSafe");
    json_t *pages = json_object_get(safe, "categoryPages");
    json_t *first = json_object_get(safe, "categoryResponse");
    json_t *layout = json_object_get(safe, "nativeStoreLayout");
    json_t *layout_v2 = json_object_get(safe, "nativeStoreLayoutV2");
    const std::size_t safe_count = json_object_size(safe);
    const std::size_t page_count = json_array_size(pages);
    json_t *total_value = json_object_get(first, "totalNumProducts");
    const json_int_t total = json_integer_value(total_value);
    bool valid = json_object_size(root) == 3 && integer_is(root, "version", 1) &&
        json_is_false(json_object_get(root, "installEnabled")) &&
        json_is_object(safe) && (safe_count == 3 || safe_count == 4) &&
        json_is_object(json_object_get(safe, "view")) &&
        json_is_object(first) && json_is_array(pages) &&
        (safe_count == 3 || (json_is_object(layout) && !layout_v2 &&
            json_object_size(layout) == 3 && integer_is(layout, "version", 1) &&
            json_is_array(json_object_get(layout, "tabs")) &&
            json_array_size(json_object_get(layout, "tabs")) == 5 &&
            json_is_array(json_object_get(layout, "sections")) &&
            json_array_size(json_object_get(layout, "sections")) == 35) ||
            (allow_v2 && !layout && json_is_object(layout_v2))) &&
        json_is_integer(total_value) && total > 0 && total <= 1000 &&
        page_count > 0 && page_count <= 50 &&
        page_count == (static_cast<std::size_t>(total) + 19) / 20 &&
        json_equal(first, json_array_get(pages, 0)) && public_tree(safe);
    std::set<std::string> product_ids;
    for (std::size_t p = 0; valid && p < page_count; ++p) {
        json_t *page = json_array_get(pages, p);
        json_t *products = json_object_get(page, "products");
        const std::size_t remaining = static_cast<std::size_t>(total) - p * 20;
        const std::size_t expected = remaining < 20 ? remaining : 20;
        valid = json_is_object(page) && json_is_array(products) &&
            integer_is(page, "totalNumProducts", total) &&
            integer_is(page, "limit", 20) &&
            integer_is(page, "offset", static_cast<json_int_t>(p * 20)) &&
            integer_is(page, "numProducts", static_cast<json_int_t>(expected)) &&
            json_array_size(products) == expected;
        for (std::size_t i = 0; valid && i < expected; ++i) {
            json_t *product = json_array_get(products, i);
            json_t *id = json_object_get(product, "id");
            valid = json_is_object(product) && synthetic_product_id(id) &&
                product_ids.insert(json_string_value(id)).second;
        }
    }
    valid = valid && product_ids.size() == static_cast<std::size_t>(total);
    if (valid && layout_v2)
        valid = allow_v2 && native_store_layout_v2_valid(layout_v2, product_ids);
    if (valid) {
        char *encoded = json_dumps(
            safe, JSON_COMPACT | (layout_v2 ? 0 : JSON_ENSURE_ASCII));
        if (encoded) {
            const std::size_t size = std::strlen(encoded);
            if (size > 0 && size <= max_projection)
                store_safe_json.assign(encoded, size);
            free(encoded);
        }
    }
    json_decref(root);
    return !store_safe_json.empty();
}

} // namespace resident
