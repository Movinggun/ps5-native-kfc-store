#include "store_queue_snapshot.hpp"

#include "../../kfc-shop/native/src/server_origin.hpp"

#include <jansson.h>

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <string_view>

namespace kfc::store_broker::store_queue {
namespace {

constexpr std::size_t max_response = 512 * 1024;
constexpr std::size_t max_jobs = 1000;
constexpr std::size_t max_visible = 50;
constexpr std::size_t max_snapshot = 16 * 1024;
constexpr std::string_view product_prefix = "KF0000-KFCB00000_00-";

struct JsonRoot {
    json_t *value = nullptr;
    explicit JsonRoot(std::string_view bytes) {
        if (bytes.empty() || bytes.size() > max_response) return;
        json_error_t error{};
        value = json_loadb(bytes.data(), bytes.size(), JSON_REJECT_DUPLICATES, &error);
        if (!json_is_object(value)) {
            if (value) json_decref(value);
            value = nullptr;
        }
    }
    ~JsonRoot() { if (value) json_decref(value); }
    JsonRoot(const JsonRoot &) = delete;
    JsonRoot &operator=(const JsonRoot &) = delete;
};

bool package_id(std::string_view id) {
    return id.size() == 24 && std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

bool product_id(std::string_view id) {
    return id.size() == product_prefix.size() + 16 &&
        id.starts_with(product_prefix) &&
        std::all_of(id.begin() + product_prefix.size(), id.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
        });
}

bool phase_valid(std::string_view phase) {
    return phase == "queued" || phase == "downloading" ||
        phase == "installing" || phase == "canceling" ||
        phase == "submitted" || phase == "completed" ||
        phase == "failed" || phase == "canceled";
}

bool field(json_t *row, const char *key, std::size_t limit, std::string &out) {
    json_t *value = json_object_get(row, key);
    if (!json_is_string(value) || json_string_length(value) == 0 ||
        json_string_length(value) > limit) return false;
    out.assign(json_string_value(value), json_string_length(value));
    return out.find('\0') == std::string::npos;
}

bool nonnegative(json_t *row, const char *key, json_int_t &out) {
    json_t *value = json_object_get(row, key);
    if (!json_is_integer(value)) return false;
    out = json_integer_value(value);
    return out >= 0;
}

bool add(json_t *object, const char *key, json_t *value) {
    return value && json_object_set_new(object, key, value) == 0;
}

} // namespace

Snapshot from_responses(const StoreProjection &projection,
                        std::string_view installs_json) {
    if (!projection.valid || projection.store_safe_json.empty() ||
        projection.selections.empty() || projection.selections.size() > 1000)
        return {State::invalid, {}};

    std::map<std::string, std::string, std::less<>> products;
    std::set<std::string> seen_products;
    for (const ProductSelection &selection : projection.selections) {
        if (!product_id(selection.store_product_id) ||
            !package_id(selection.package_id) ||
            !seen_products.insert(selection.store_product_id).second ||
            !products.emplace(selection.package_id, selection.store_product_id).second)
            return {State::invalid, {}};
    }

    JsonRoot source(installs_json);
    json_t *rows = json_object_get(source.value, "items");
    json_t *online = json_object_get(source.value, "online");
    if (!source.value || !json_is_array(rows) || !json_is_boolean(online) ||
        json_array_size(rows) > max_jobs) return {State::invalid, {}};

    json_t *output = json_object();
    json_t *items = json_array();
    if (!output || !items) {
        if (output) json_decref(output);
        if (items) json_decref(items);
        return {State::unavailable, {}};
    }
    std::size_t unmapped = 0;
    bool truncated = false;
    const bool live = json_is_true(online);
    const std::size_t count = json_array_size(rows);
    for (std::size_t index = 0; index < count; ++index) {
        json_t *row = json_array_get(rows, index);
        std::string package, phase;
        json_int_t bytes = 0, total = 0, progress = 0;
        json_t *stalled = json_object_get(row, "stalled");
        if (!json_is_object(row) || !field(row, "packageId", 24, package) ||
            !package_id(package) || !field(row, "phase", 24, phase) ||
            !phase_valid(phase) || !nonnegative(row, "bytes", bytes) ||
            !nonnegative(row, "total", total) || !nonnegative(row, "progress", progress) ||
            progress > 100 || bytes > total ||
            !json_is_boolean(stalled)) {
            json_decref(items);
            json_decref(output);
            return {State::invalid, {}};
        }
        const auto found = products.find(package);
        if (found == products.end()) { ++unmapped; continue; }
        if (json_array_size(items) == max_visible) { truncated = true; continue; }
        json_t *item = json_object();
        if (!item || !add(item, "productId", json_string(found->second.c_str())) ||
            !add(item, "phase", json_string(phase.c_str())) ||
            !add(item, "bytes", json_integer(bytes)) ||
            !add(item, "total", json_integer(total)) ||
            !add(item, "progress", json_integer(progress)) ||
            !add(item, "stalled", json_boolean(live && json_is_true(stalled))) ||
            json_array_append(items, item) != 0) {
            if (item) json_decref(item);
            json_decref(items);
            json_decref(output);
            return {State::unavailable, {}};
        }
        json_decref(item);
    }
    if (!add(output, "version", json_integer(1)) ||
        !add(output, "online", json_boolean(live)) ||
        !add(output, "truncated", json_boolean(truncated)) ||
        !add(output, "unmappedCount", json_integer(static_cast<json_int_t>(unmapped))) ||
        json_object_set(output, "items", items) != 0) {
        json_decref(items);
        json_decref(output);
        return {State::unavailable, {}};
    }
    json_decref(items);
    char *encoded = json_dumps(output, JSON_COMPACT | JSON_ENSURE_ASCII);
    json_decref(output);
    if (!encoded) return {State::unavailable, {}};
    std::string result(encoded);
    std::free(encoded);
    if (result.empty() || result.size() > max_snapshot)
        return {State::unavailable, {}};
    return {State::available, std::move(result)};
}

Snapshot fetch(HttpClient &http, JsonCodec &codec,
               std::string_view origin, std::string_view bearer) {
    if (origin.empty() || kfc::normalize_store_origin(origin) != origin ||
        bearer.empty() || bearer.size() > 256) return {State::invalid, {}};
    const HttpReply projection_reply = http.request(
        "GET", std::string(origin) + "/api/store/projection", bearer, {}, 2 * 1024 * 1024);
    if (projection_reply.status == 401 || projection_reply.status == 403)
        return {State::unauthorized, {}};
    if (!projection_reply.reached || projection_reply.status != 200)
        return {State::unavailable, {}};
    const StoreProjection projection = codec.store_projection(projection_reply.body);
    if (!projection.valid) return {State::invalid, {}};
    const HttpReply installs_reply = http.request(
        "GET", std::string(origin) + "/api/installs", bearer, {}, max_response);
    if (installs_reply.status == 401 || installs_reply.status == 403)
        return {State::unauthorized, {}};
    if (!installs_reply.reached || installs_reply.status != 200)
        return {State::unavailable, {}};
    return from_responses(projection, installs_reply.body);
}

} // namespace kfc::store_broker::store_queue
