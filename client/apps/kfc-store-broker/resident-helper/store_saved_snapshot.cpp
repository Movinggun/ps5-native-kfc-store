#include "store_saved_snapshot.hpp"

#include "install_action_gate.hpp"
#include "../../kfc-shop/native/src/server_origin.hpp"

#include <jansson.h>

#include <cstdlib>
#include <set>
#include <string>
#include <string_view>

namespace kfc::store_broker::store_saved {
namespace {

constexpr std::size_t max_response = 128 * 1024;
constexpr std::size_t max_items = 200;
constexpr std::size_t max_snapshot = 16 * 1024;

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

bool field(json_t *row, const char *key, std::size_t limit,
           bool may_be_empty, std::string &out) {
    json_t *value = json_object_get(row, key);
    if (!json_is_string(value) || json_string_length(value) > limit ||
        (!may_be_empty && json_string_length(value) == 0)) return false;
    out.assign(json_string_value(value), json_string_length(value));
    for (unsigned char ch : out)
        if (ch < 0x20 || ch == 0x7f) return false;
    return true;
}

} // namespace

Snapshot from_response(std::string_view saved_json) {
    JsonRoot source(saved_json);
    json_t *rows = json_object_get(source.value, "items");
    if (!source.value || json_object_size(source.value) != 1 ||
        !json_is_array(rows) || json_array_size(rows) > max_items)
        return {State::invalid, {}};

    json_t *output = json_object();
    json_t *items = json_array();
    if (!output || !items) {
        if (output) json_decref(output);
        if (items) json_decref(items);
        return {State::unavailable, {}};
    }
    std::set<std::string> seen;
    const std::size_t count = json_array_size(rows);
    for (std::size_t index = 0; index < count; ++index) {
        json_t *row = json_array_get(rows, index);
        std::string id, name, kind;
        if (!json_is_object(row) || json_object_size(row) != 3 ||
            !field(row, "id", 36, false, id) ||
            !resident::valid_synthetic_product_id(id) ||
            !field(row, "name", 200, true, name) ||
            !field(row, "packageKind", 6, true, kind) ||
            (kind != "base" && kind != "update" && kind != "dlc" && !kind.empty()) ||
            !seen.insert(id).second ||
            json_array_append_new(items, json_string(id.c_str())) != 0) {
            json_decref(items);
            json_decref(output);
            return {State::invalid, {}};
        }
    }
    if (json_object_set_new(output, "version", json_integer(1)) != 0 ||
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

Snapshot fetch(HttpClient &http, std::string_view origin,
               std::string_view bearer) {
    if (origin.empty() || kfc::normalize_store_origin(origin) != origin ||
        bearer.empty() || bearer.size() > 256) return {State::invalid, {}};
    const HttpReply response = http.request(
        "GET", std::string(origin) + "/api/store/saved", bearer, {}, max_response);
    if (response.status == 401 || response.status == 403)
        return {State::unauthorized, {}};
    if (!response.reached || response.status != 200)
        return {State::unavailable, {}};
    return from_response(response.body);
}

} // namespace kfc::store_broker::store_saved
