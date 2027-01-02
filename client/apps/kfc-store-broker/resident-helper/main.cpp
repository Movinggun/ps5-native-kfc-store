#include "../include/broker.hpp"
#include "../include/ps5_transport.hpp"
#include "../include/session_handoff_protocol.h"
#include "resident_lifecycle.hpp"
#include "install_action_gate.hpp"
#include "device_install_enable_gate.hpp"
#include "store_queue_snapshot.hpp"
#include "store_saved_snapshot.hpp"
#include "store_guest_preview.hpp"
#include "store_authenticated_projection.hpp"
#include "store_account_reply_policy.hpp"
#include "store_auth_policy.hpp"
#include "store_origin_identity_archive.hpp"
#include "../../kfc-shop/native/src/server_origin.hpp"

#include <jansson.h>
#include <sodium/core.h>
#include <sodium/randombytes.h>

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <string>
#include <string_view>
#include <vector>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#ifndef KFC_STORE_DEVICE_INSTALL_ENABLE
#define KFC_STORE_DEVICE_INSTALL_ENABLE 0
#endif
#ifndef KFC_STORE_DEVICE_INSTALL_SHAPE_ONLY
#define KFC_STORE_DEVICE_INSTALL_SHAPE_ONLY 0
#endif
#if KFC_STORE_DEVICE_INSTALL_SHAPE_ONLY && !KFC_STORE_DEVICE_INSTALL_ENABLE
#error Shape-only install requires explicit device-install opt-in
#endif

extern "C" int sceNetInit(void);
extern "C" int sceNetCtlInit(void);

namespace {
using namespace kfc::store_broker;

constexpr int port = 19179;
constexpr std::size_t max_projection = 2 * 1024 * 1024;
// Bound sessions time out after 30 minutes without a successful fresh backend
// permission check; active Store reads renew this idle deadline.
constexpr auto session_lifetime = std::chrono::minutes(30);
constexpr auto device_poll_interval = std::chrono::seconds(3);
constexpr char session_dir[] = "/user/data/KfcStoreRuntime";
constexpr char origin_file[] = "/user/data/KfcStoreRuntime/server-origin.txt";
constexpr char pairing_file[] = "/user/data/KfcStoreRuntime/pairing.json";
constexpr char console_identity_file[] =
    "/user/data/KfcStoreRuntime/console-identity.json";
// The pristine ELF must contain exactly one copy of this marker. The native
// title verifies its pinned SHA-256 before patching its 64 hex digits.
__attribute__((used)) char launch_slot[] = KFC_HANDOFF_NONCE_SLOT;

Ps5HttpClient http;
Ps5JsonCodec json;
#if defined(KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT && \
    (!defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) || !KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT)
#error "Direct V2 transport requires the V2 Store-safe parser"
#endif
#if defined(KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT
// Explicit opt-in for the published flexible V2 graph (header 3). The
// paired transport falls back to the existing V1 response if unavailable.
HttpBackend backend(http, json, 3);
#elif defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
HttpBackend backend(http, json, 2);
#else
HttpBackend backend(http, json);
#endif
Ps5HelperClient helper;
LoopbackInstaller installer(helper);
Broker broker(backend, installer);
std::string origin;
std::string configured_origin;
std::string bearer;
std::chrono::steady_clock::time_point expires;
bool bound = false;
bool stop_requested = false;
bool install_enabled = false;
std::uint8_t install_action_key[32]{};
std::string device_id;
std::string device_secret;
std::string device_code;
std::string verification_uri;
std::string device_expires_at;
std::string device_error;
std::chrono::steady_clock::time_point next_device_poll{};
bool device_persisted_session = false;
std::string console_id;
std::string console_secret;
bool console_identity_present = false;
bool reply_json(int fd, std::string_view body);

void clear_device_request() {
    device_id.clear();
    if (!device_secret.empty())
        kfc_handoff_scrub(device_secret.data(), device_secret.size());
    device_secret.clear();
    device_code.clear();
    verification_uri.clear();
    device_expires_at.clear();
    next_device_poll = {};
}

void clear_console_identity_memory() {
    console_id.clear();
    if (!console_secret.empty())
        kfc_handoff_scrub(console_secret.data(), console_secret.size());
    console_secret.clear();
    console_identity_present = false;
}

void clear_session() {
    broker.clear_session();
    if (!bearer.empty()) kfc_handoff_scrub(bearer.data(), bearer.size());
    bearer.clear();
    origin.clear();
    bound = false;
    install_enabled = false;
    device_persisted_session = false;
    kfc_handoff_scrub(install_action_key, sizeof(install_action_key));
}

bool send_all(int fd, const void *bytes, std::size_t size) {
    const auto *cursor = static_cast<const std::uint8_t *>(bytes);
    while (size) {
        const ssize_t sent = send(fd, cursor, size, 0);
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return false;
        cursor += sent;
        size -= static_cast<std::size_t>(sent);
    }
    return true;
}

bool receive_all(int fd, void *bytes, std::size_t size) {
    auto *cursor = static_cast<std::uint8_t *>(bytes);
    while (size) {
        const ssize_t got = recv(fd, cursor, size, 0);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return false;
        cursor += got;
        size -= static_cast<std::size_t>(got);
    }
    return true;
}

resident::PermissionCheck permissions_status(std::string_view body) {
    json_error_t error{};
    json_t *root = json_loadb(body.data(), body.size(),
                              JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root) json_decref(root);
        return resident::PermissionCheck::malformed;
    }
    json_t *user = json_object_get(root, "user");
    json_t *name = json_object_get(user, "username");
    json_t *permissions = json_object_get(user, "permissions");
    json_t *disabled = json_object_get(user, "disabled");
    bool catalog = false, download = false;
    const bool shaped = json_is_object(user) && json_is_string(name) &&
        json_string_length(name) > 0 && json_is_array(permissions) &&
        json_array_size(permissions) <= 128 &&
        (!disabled || json_is_boolean(disabled));
    if (!shaped) {
        json_decref(root);
        return resident::PermissionCheck::malformed;
    }
    const std::size_t count = json_array_size(permissions);
    for (std::size_t i = 0; i < count; ++i) {
        json_t *item = json_array_get(permissions, i);
        if (!json_is_string(item)) {
            json_decref(root);
            return resident::PermissionCheck::malformed;
        }
        const char *value = json_string_value(item);
        if (std::strcmp(value, "*") == 0) catalog = download = true;
        if (std::strcmp(value, "catalog.read") == 0) catalog = true;
        if (std::strcmp(value, "package.download") == 0) download = true;
    }
    // `disabled` may be omitted by the backend; only an explicit true denies.
    const auto result = catalog && download && !json_is_true(disabled) ?
        resident::PermissionCheck::allowed : resident::PermissionCheck::denied;
    json_decref(root);
    return result;
}

resident::AuthCheck authenticate_status(std::string_view selected_origin,
                                         std::string_view token) {
    const HttpReply answer = http.request("GET", std::string(selected_origin) +
        "/api/auth/me", token, {}, 64 * 1024);
    const auto permissions = answer.reached && answer.status == 200 ?
        permissions_status(answer.body) : resident::PermissionCheck::malformed;
    const auto result = resident::classify_auth_reply(
        answer.reached, answer.status, permissions);
    if (result == resident::AuthCheck::denied) {
        if (device_persisted_session) (void)unlink(pairing_file);
        clear_session();
    }
    return result;
}

bool authenticate(std::string_view selected_origin, std::string_view token) {
    return authenticate_status(selected_origin, token) ==
        resident::AuthCheck::authenticated;
}

bool restricted_token(std::string_view value, std::string_view prefix) {
    if (value.size() != prefix.size() + 43 ||
        !value.starts_with(prefix)) return false;
    for (char ch : value.substr(prefix.size()))
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-'))
            return false;
    return true;
}

bool uuid(std::string_view value) {
    if (value.size() != 36) return false;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (value[i] != '-') return false;
        } else if (!((value[i] >= '0' && value[i] <= '9') ||
                     (value[i] >= 'a' && value[i] <= 'f'))) return false;
    }
    return true;
}

bool verification_code(std::string_view value) {
    if (value.size() != 11 || value[5] != '-') return false;
    for (std::size_t i = 0; i < value.size(); ++i)
        if (i != 5 && !((value[i] >= 'A' && value[i] <= 'H') ||
                        (value[i] >= 'J' && value[i] <= 'N') ||
                        (value[i] >= 'P' && value[i] <= 'Z') ||
                        (value[i] >= '2' && value[i] <= '9'))) return false;
    return true;
}

bool json_text_field(json_t *object, const char *key, std::size_t max,
                     std::string &out) {
    json_t *item = json_object_get(object, key);
    if (!json_is_string(item) || json_string_length(item) == 0 ||
        json_string_length(item) > max) return false;
    out.assign(json_string_value(item), json_string_length(item));
    return out.find('\0') == std::string::npos;
}

json_t *parse_json(std::string_view body, std::size_t maximum) {
    if (body.empty() || body.size() > maximum) return nullptr;
    json_error_t error{};
    json_t *value = json_loadb(body.data(), body.size(),
                               JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(value)) {
        if (value) json_decref(value);
        return nullptr;
    }
    return value;
}

bool ensure_session_dir() {
    if (mkdir(session_dir, 0700) != 0 && errno != EEXIST) return false;
    struct stat st{};
    return lstat(session_dir, &st) == 0 && S_ISDIR(st.st_mode);
}

bool read_bounded_file(const char *path, std::size_t maximum,
                       std::string &body, bool private_file) {
    body.clear();
    const int fd = open(path, O_RDONLY | O_NOFOLLOW);
    if (fd < 0) return false;
    struct stat st{};
    bool ok = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) &&
              st.st_size > 0 && static_cast<std::size_t>(st.st_size) <= maximum &&
              (!private_file || (st.st_mode & 077) == 0);
    if (ok) {
        body.resize(static_cast<std::size_t>(st.st_size));
        std::size_t done = 0;
        while (done < body.size()) {
            const ssize_t got = read(fd, body.data() + done, body.size() - done);
            if (got > 0) done += static_cast<std::size_t>(got);
            else if (got < 0 && errno == EINTR) continue;
            else { ok = false; break; }
        }
    }
    (void)close(fd);
    if (!ok) body.clear();
    return ok;
}

bool selected_origin(std::string &out) {
    if (!read_bounded_file(origin_file, 256, out, false)) return false;
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r'))
        out.pop_back();
    return !out.empty() && kfc::normalize_store_origin(out) == out;
}

enum class ConsoleIdentityLoad { missing, ready, other_origin, invalid };

ConsoleIdentityLoad load_console_identity(std::string_view selected,
                                          std::string &saved_origin_out,
                                          std::string &saved_id_out) {
    struct stat existing{};
    if (lstat(console_identity_file, &existing) != 0)
        return errno == ENOENT ? ConsoleIdentityLoad::missing :
                                 ConsoleIdentityLoad::invalid;
    std::string body;
    if (!read_bounded_file(console_identity_file, 1024, body, true))
        return ConsoleIdentityLoad::invalid;
    json_t *record = parse_json(body, 1024);
    if (!body.empty()) kfc_handoff_scrub(body.data(), body.size());
    std::string saved_origin, id, secret;
    const bool valid = record && json_object_size(record) == 4 &&
        json_integer_value(json_object_get(record, "version")) == 1 &&
        json_text_field(record, "origin", 255, saved_origin) &&
        json_text_field(record, "consoleId", 36, id) && uuid(id) &&
        json_text_field(record, "consoleSecret", 48, secret) &&
        restricted_token(secret, "kfcd_") &&
        kfc::normalize_store_origin(saved_origin) == saved_origin;
    if (record) json_decref(record);
    if (!valid) {
        if (!secret.empty()) kfc_handoff_scrub(secret.data(), secret.size());
        return ConsoleIdentityLoad::invalid;
    }
    if (saved_origin != selected) {
        saved_origin_out = std::move(saved_origin);
        saved_id_out = std::move(id);
        kfc_handoff_scrub(secret.data(), secret.size());
        return ConsoleIdentityLoad::other_origin;
    }
    console_id = std::move(id);
    console_secret = std::move(secret);
    console_identity_present = true;
    return ConsoleIdentityLoad::ready;
}

// Only a pairing bound to the archived identity may follow it into an archive.
// Other malformed or unsafe private state must remain untouched for diagnosis.
bool old_origin_pairing_valid(std::string_view old_origin,
                              std::string_view old_id,
                              bool &present) {
    present = false;
    struct stat existing{};
    if (lstat(pairing_file, &existing) != 0) return errno == ENOENT;
    present = true;
    std::string body;
    if (!read_bounded_file(pairing_file, 1024, body, true)) return false;
    json_t *record = parse_json(body, 1024);
    if (!body.empty()) kfc_handoff_scrub(body.data(), body.size());
    std::string saved_origin, saved_id, token;
    const bool valid = record && json_object_size(record) == 4 &&
        json_integer_value(json_object_get(record, "version")) == 1 &&
        json_text_field(record, "origin", 255, saved_origin) &&
        saved_origin == old_origin &&
        json_text_field(record, "consoleId", 36, saved_id) &&
        saved_id == old_id &&
        json_text_field(record, "token", 64, token) &&
        restricted_token(token, "kfcs_");
    if (record) json_decref(record);
    if (!token.empty()) kfc_handoff_scrub(token.data(), token.size());
    return valid;
}

enum class PairingWithoutIdentity { missing, same_origin, other_origin, invalid };

PairingWithoutIdentity inspect_pairing_without_identity(
    std::string_view selected) {
    struct stat existing{};
    if (lstat(pairing_file, &existing) != 0)
        return errno == ENOENT ? PairingWithoutIdentity::missing :
                                 PairingWithoutIdentity::invalid;
    std::string body;
    if (!read_bounded_file(pairing_file, 1024, body, true))
        return PairingWithoutIdentity::invalid;
    json_t *record = parse_json(body, 1024);
    if (!body.empty()) kfc_handoff_scrub(body.data(), body.size());
    std::string saved_origin, token;
    const bool valid = record && json_object_size(record) == 3 &&
        json_integer_value(json_object_get(record, "version")) == 1 &&
        json_text_field(record, "origin", 255, saved_origin) &&
        kfc::normalize_store_origin(saved_origin) == saved_origin &&
        json_text_field(record, "token", 64, token) &&
        restricted_token(token, "kfcs_");
    if (record) json_decref(record);
    if (!token.empty()) kfc_handoff_scrub(token.data(), token.size());
    if (!valid) return PairingWithoutIdentity::invalid;
    return saved_origin == selected ? PairingWithoutIdentity::same_origin :
                                      PairingWithoutIdentity::other_origin;
}

bool save_console_identity(std::string_view selected,
                           std::string_view id, std::string_view secret) {
    struct stat directory{};
    if (!uuid(id) || !restricted_token(secret, "kfcd_") ||
        lstat(session_dir, &directory) != 0 || !S_ISDIR(directory.st_mode) ||
        (directory.st_mode & 077) != 0) return false;
    std::string origin_check;
    if (!selected_origin(origin_check) || origin_check != selected) return false;
    json_t *record = json_object();
    if (!record) return false;
    json_object_set_new(record, "version", json_integer(1));
    json_object_set_new(record, "origin", json_stringn(selected.data(), selected.size()));
    json_object_set_new(record, "consoleId", json_stringn(id.data(), id.size()));
    json_object_set_new(record, "consoleSecret",
                        json_stringn(secret.data(), secret.size()));
    char *serialized = json_dumps(record, JSON_COMPACT);
    json_decref(record);
    if (!serialized) return false;
    char temporary[] = "/user/data/KfcStoreRuntime/console-identity.json.XXXXXX";
    const int fd = mkstemp(temporary);
    bool ok = fd >= 0;
    if (ok) ok = fchmod(fd, 0600) == 0;
    const std::size_t size = std::strlen(serialized);
    std::size_t done = 0;
    while (ok && done < size) {
        const ssize_t wrote = write(fd, serialized + done, size - done);
        if (wrote > 0) done += static_cast<std::size_t>(wrote);
        else if (wrote < 0 && errno == EINTR) continue;
        else ok = false;
    }
    if (ok) ok = fsync(fd) == 0;
    if (fd >= 0) ok = close(fd) == 0 && ok;
    if (ok) ok = rename(temporary, console_identity_file) == 0;
    if (!ok) (void)unlink(temporary);
    kfc_handoff_scrub(serialized, size);
    free(serialized);
    return ok;
}

bool save_pairing(std::string_view selected, std::string_view token) {
    if (!ensure_session_dir() || !restricted_token(token, "kfcs_"))
        return false;
    json_t *record = json_object();
    if (!record) return false;
    json_object_set_new(record, "version", json_integer(1));
    json_object_set_new(record, "origin", json_stringn(selected.data(), selected.size()));
    json_object_set_new(record, "token", json_stringn(token.data(), token.size()));
    if (console_identity_present)
        json_object_set_new(record, "consoleId", json_string(console_id.c_str()));
    char *serialized = json_dumps(record, JSON_COMPACT);
    json_decref(record);
    if (!serialized) return false;
    char temporary[] = "/user/data/KfcStoreRuntime/pairing.json.XXXXXX";
    const int fd = mkstemp(temporary);
    bool ok = fd >= 0;
    if (ok) ok = fchmod(fd, 0600) == 0;
    const std::size_t size = std::strlen(serialized);
    std::size_t done = 0;
    while (ok && done < size) {
        const ssize_t wrote = write(fd, serialized + done, size - done);
        if (wrote > 0) done += static_cast<std::size_t>(wrote);
        else if (wrote < 0 && errno == EINTR) continue;
        else ok = false;
    }
    if (ok) ok = fsync(fd) == 0;
    if (fd >= 0) ok = close(fd) == 0 && ok;
    if (ok) ok = rename(temporary, pairing_file) == 0;
    if (!ok) (void)unlink(temporary);
    kfc_handoff_scrub(serialized, size);
    free(serialized);
    return ok;
}

resident::PairingRestore restore_pairing(std::string_view selected) {
    std::string body;
    if (!read_bounded_file(pairing_file, 1024, body, true))
        return resident::PairingRestore::unavailable;
    json_t *record = parse_json(body, 1024);
    if (!body.empty()) kfc_handoff_scrub(body.data(), body.size());
    if (!record) {
        (void)unlink(pairing_file);
        return resident::PairingRestore::unavailable;
    }
    std::string saved_origin, token;
    const json_t *saved_console = json_object_get(record, "consoleId");
    const bool identity_matches = console_identity_present ?
        json_is_string(saved_console) &&
            std::string_view(json_string_value(saved_console)) == console_id :
        saved_console == nullptr;
    const bool valid = json_integer_value(json_object_get(record, "version")) == 1 &&
        json_text_field(record, "origin", 255, saved_origin) &&
        json_text_field(record, "token", 64, token) &&
        saved_origin == selected && restricted_token(token, "kfcs_") &&
        identity_matches;
    json_decref(record);
    if (!valid) {
        if (!token.empty()) kfc_handoff_scrub(token.data(), token.size());
        (void)unlink(pairing_file);
        return resident::PairingRestore::unavailable;
    }
    const auto auth = authenticate_status(selected, token);
    const bool broker_bound = auth == resident::AuthCheck::authenticated &&
        broker.bind_session(selected, selected, token);
    const auto result = resident::pairing_restore_result(auth, broker_bound);
    if (result == resident::PairingRestore::restored) {
        origin.assign(selected);
        bearer.assign(token);
        bound = true;
        expires = std::chrono::steady_clock::now() + session_lifetime;
        device_persisted_session = true;
        device_error.clear();
    } else if (result == resident::PairingRestore::unavailable)
        (void)unlink(pairing_file);
    kfc_handoff_scrub(token.data(), token.size());
    return result;
}

void start_device_pairing(std::string_view selected) {
    clear_device_request();
    device_error.clear();
    const HttpReply response = http.request("POST",
        std::string(selected) + "/api/store/device/start", {},
        R"({"label":"PlayStation Store"})", 2048);
    if (!response.reached || response.status != 201) {
        device_error = "pairing_unavailable";
        return;
    }
    json_t *record = parse_json(response.body, 2048);
    if (!record) { device_error = "pairing_invalid"; return; }
    const bool valid = json_text_field(record, "deviceId", 36, device_id) &&
        uuid(device_id) &&
        json_text_field(record, "deviceSecret", 48, device_secret) &&
        restricted_token(device_secret, "kfcd_") &&
        json_text_field(record, "code", 11, device_code) &&
        verification_code(device_code) &&
        json_text_field(record, "verificationUri", 512, verification_uri) &&
        verification_uri == std::string(selected) + "/pair?code=" + device_code &&
        json_text_field(record, "expiresAt", 32, device_expires_at);
    json_decref(record);
    if (!valid) {
        clear_device_request();
        device_error = "pairing_invalid";
        return;
    }
    next_device_poll = std::chrono::steady_clock::now() + device_poll_interval;
}

void poll_device_pairing(std::string_view selected) {
    if (device_id.empty() || device_secret.empty() || bound ||
        std::chrono::steady_clock::now() < next_device_poll) return;
    next_device_poll = std::chrono::steady_clock::now() + device_poll_interval;
    const std::string request = "{\"deviceId\":\"" + device_id +
        "\",\"deviceSecret\":\"" + device_secret + "\"}";
    const HttpReply response = http.request("POST",
        std::string(selected) + "/api/store/device/poll", {}, request, 2048);
    if (!response.reached) return;
    if (response.status == 404) {
        clear_device_request();
        device_error = "pairing_expired";
        return;
    }
    if (response.status != 200) return;
    json_t *record = parse_json(response.body, 2048);
    if (!record) return;
    std::string state;
    if (!json_text_field(record, "state", 32, state)) {
        json_decref(record);
        return;
    }
    if (state == "expired" || state == "denied") {
        clear_device_request();
        device_error = state == "expired" ? "pairing_expired" : "pairing_denied";
    } else if (state == "approved") {
        std::string token;
        if (json_text_field(record, "token", 48, token) &&
            restricted_token(token, "kfcs_") &&
            authenticate(selected, token) &&
            save_pairing(selected, token) &&
            broker.bind_session(selected, selected, token)) {
            origin.assign(selected);
            bearer.assign(token);
            bound = true;
            expires = std::chrono::steady_clock::now() + session_lifetime;
            device_persisted_session = true;
            clear_device_request();
            device_error.clear();
        } else {
            clear_device_request();
            device_error = "pairing_failed";
        }
        if (!token.empty()) kfc_handoff_scrub(token.data(), token.size());
    } else if (state == "pairing_limit") {
        device_error = "pairing_limit";
    }
    json_decref(record);
}

enum class ConsoleStart { started, unsupported, failed };

ConsoleStart start_console_identity(std::string_view selected) {
    const HttpReply response = http.request("POST",
        std::string(selected) + "/api/store/console/start", {}, "{}", 1024);
    if (response.reached && response.status == 404)
        return ConsoleStart::unsupported;
    if (!response.reached || response.status != 201)
        return ConsoleStart::failed;
    json_t *record = parse_json(response.body, 1024);
    std::string id, secret;
    const bool valid = record && json_object_size(record) == 2 &&
        json_text_field(record, "consoleId", 36, id) && uuid(id) &&
        json_text_field(record, "consoleSecret", 48, secret) &&
        restricted_token(secret, "kfcd_");
    if (record) json_decref(record);
    if (!valid || !save_console_identity(selected, id, secret)) {
        if (!secret.empty()) kfc_handoff_scrub(secret.data(), secret.size());
        return ConsoleStart::failed;
    }
    console_id = std::move(id);
    console_secret = std::move(secret);
    console_identity_present = true;
    next_device_poll = std::chrono::steady_clock::now();
    return ConsoleStart::started;
}

void poll_console_identity(std::string_view selected) {
    if (!console_identity_present || console_id.empty() ||
        console_secret.empty() || bound ||
        std::chrono::steady_clock::now() < next_device_poll) return;
    next_device_poll = std::chrono::steady_clock::now() + device_poll_interval;
    const std::string request = "{\"consoleId\":\"" + console_id +
        "\",\"consoleSecret\":\"" + console_secret + "\"}";
    const HttpReply response = http.request("POST",
        std::string(selected) + "/api/store/console/poll", {}, request, 1024);
    if (!response.reached) return;
    if (response.status == 404) {
        device_error = "console_invalid";
        return;
    }
    if (response.status != 200) {
        device_error = "console_unavailable";
        return;
    }
    json_t *record = parse_json(response.body, 1024);
    std::string state;
    if (!record || !json_text_field(record, "state", 32, state)) {
        if (record) json_decref(record);
        device_error = "console_unavailable";
        return;
    }
    if (state == "pending" && json_object_size(record) == 1) {
        device_error.clear();
    } else if (state == "denied" && json_object_size(record) == 1) {
        device_error = "console_denied";
    } else if (state == "approved" && json_object_size(record) == 2) {
        std::string token;
        if (json_text_field(record, "token", 48, token) &&
            restricted_token(token, "kfcs_") &&
            authenticate(selected, token) &&
            save_pairing(selected, token) &&
            broker.bind_session(selected, selected, token)) {
            origin.assign(selected);
            bearer.assign(token);
            bound = true;
            expires = std::chrono::steady_clock::now() + session_lifetime;
            device_persisted_session = true;
            device_error.clear();
        } else {
            device_error = "pairing_failed";
        }
        if (!token.empty()) kfc_handoff_scrub(token.data(), token.size());
    } else {
        device_error = "console_unavailable";
    }
    json_decref(record);
}

void account_reply(int fd, bool authenticated) {
    json_t *record = json_object();
    if (!record) return;
    const auto decision = resident::account_reply_decision(
        bound, authenticated, console_identity_present, !device_id.empty(),
        !device_error.empty());
    json_object_set_new(record, "state", json_string(decision.state));
    if (console_identity_present)
        json_object_set_new(record, "consoleId", json_string(console_id.c_str()));
    if (std::strcmp(decision.state, "pending") == 0 &&
        !console_identity_present && !device_id.empty()) {
        json_object_set_new(record, "code", json_string(device_code.c_str()));
        json_object_set_new(record, "verificationUri",
                            json_string(verification_uri.c_str()));
        json_object_set_new(record, "expiresAt",
                            json_string(device_expires_at.c_str()));
    }
    if (std::strcmp(decision.state, "error") == 0)
        json_object_set_new(record, "reason",
            json_string(decision.transient_auth_failure ?
                        "console_unavailable" : device_error.c_str()));
    char *body = json_dumps(record, JSON_COMPACT);
    json_decref(record);
    if (!body) return;
    (void)reply_json(fd, body);
    free(body);
}

bool ready() {
    if (!bound) return false;
    const auto now = std::chrono::steady_clock::now();
    if (now >= expires) {
        clear_session();
        stop_requested = true;
        return false;
    }
    if (!authenticate(origin, bearer)) return false;
    // This is an idle deadline, not a fixed lifetime for a live download.
    // Every renewal follows a fresh backend permission check, so revocation
    // still takes effect on the next read without retaining stale access.
    expires = std::chrono::steady_clock::now() + session_lifetime;
    return true;
}

bool reply_json(int fd, std::string_view body) {
    if (body.size() > max_projection) return false;
    std::uint8_t header[8] = {'K', 'F', 'C', '2',
        static_cast<std::uint8_t>(body.size() >> 24),
        static_cast<std::uint8_t>(body.size() >> 16),
        static_cast<std::uint8_t>(body.size() >> 8),
        static_cast<std::uint8_t>(body.size())};
    return send_all(fd, header, sizeof(header)) &&
        send_all(fd, body.data(), body.size());
}

bool guest_projection(std::string &safe) {
    if (configured_origin.empty()) return false;
    const std::string url = configured_origin + "/api/store/preview";
#if defined(KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_DIRECT_V2_TRANSPORT
    const HttpReply direct_v2 = http.store_preview_request(url, 3,
                                                            max_projection);
    if (direct_v2.reached && direct_v2.status == 200 &&
        resident::guest_preview_safe(direct_v2.body, safe, true) &&
        safe.find("\"nativeStoreLayoutV2\"") != std::string::npos)
        return true;
    safe.clear();
#endif
#if defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
    const HttpReply v2 = http.store_preview_request(url, 2, max_projection);
    if (v2.reached && v2.status == 200 &&
        resident::guest_preview_safe(v2.body, safe, true) &&
        safe.find("\"nativeStoreLayoutV2\"") != std::string::npos)
        return true;
    safe.clear();
#endif
    // Use the same bounded visual-cap negotiation as the authenticated path.
    // A raw preview request can exceed ShellUI's visual staging limit when a
    // signed-out account opens a large catalog.
    const HttpReply response = http.store_preview_request(url, 1,
                                                          max_projection);
    if (!response.reached || response.status != 200 ||
        !resident::guest_preview_safe(response.body, safe)) return false;
    return true;
}

const char *state_name(State state) {
    switch (state) {
    case State::idle: return "idle";
    case State::invalid_id: return "invalid_id";
    case State::not_signed_in: return "not_signed_in";
    case State::busy: return "busy";
    case State::package_unavailable: return "package_unavailable";
    case State::invalid_ticket: return "invalid_ticket";
    case State::installer_unavailable: return "installer_unavailable";
    case State::installer_rejected: return "installer_rejected";
    case State::accepted: return "accepted";
    case State::uncertain: return "uncertain";
    case State::completed: return "completed";
    case State::failed: return "failed";
    case State::canceled: return "canceled";
    }
    return "unknown";
}

void status_reply(int fd) {
    const bool active = ready();
    const Status status = active && install_enabled ? broker.status() : Status{};
    const std::uint64_t bytes = status.helper.total_bytes > 0 ?
        status.helper.downloaded_bytes : status.backend.bytes;
    const std::uint64_t total = status.helper.total_bytes > 0 ?
        status.helper.total_bytes : status.backend.total;
    char prefix[288];
    const int count = std::snprintf(prefix, sizeof(prefix),
        "{\"ready\":%s,\"installEnabled\":%s,\"state\":\"%s\","
        "\"downloadedBytes\":%llu,\"totalBytes\":%llu,"
        "\"activeStoreProductId\":\"%s\",\"reinstallableProductIds\":[",
        active ? "true" : "false", active && install_enabled ? "true" : "false",
        state_name(status.state), static_cast<unsigned long long>(bytes),
        static_cast<unsigned long long>(total),
        status.active_store_product_id.c_str());
    if (count <= 0 || static_cast<std::size_t>(count) >= sizeof(prefix)) return;
    std::string body(prefix, static_cast<std::size_t>(count));
    const auto available = active && install_enabled ?
        broker.reinstallable_product_ids() : std::vector<std::string>{};
    if (available.size() > 32) return;
    for (std::size_t i = 0; i < available.size(); ++i) {
        if (i) body += ',';
        body += '"';
        body += available[i];
        body += '"';
    }
    body += "]}";
    if (body.size() <= 2048) (void)reply_json(fd, body);
}

void reinstall_probe_request(int fd) {
    std::uint8_t length = 0;
    char id[36]{};
    const bool valid = receive_all(fd, &length, 1) && length == sizeof(id) &&
        receive_all(fd, id, sizeof(id)) &&
        resident::valid_synthetic_product_id(std::string_view(id, sizeof(id)));
    const bool reinstallable = valid && install_enabled && ready() &&
        broker.reinstallable_product_fresh(std::string_view(id, sizeof(id)));
    (void)reply_json(fd, reinstallable ? R"({"reinstallable":true})" :
                                    R"({"reinstallable":false})");
}

void queue_reply(int fd) {
    if (!ready()) {
        (void)reply_json(fd, R"({"error":"not_signed_in"})");
        return;
    }
    const store_queue::Snapshot snapshot =
        store_queue::fetch(http, json, origin, bearer);
    if (snapshot.state == store_queue::State::unauthorized) {
        clear_session();
        (void)reply_json(fd, R"({"error":"not_signed_in"})");
    } else if (snapshot.state == store_queue::State::available) {
        (void)reply_json(fd, snapshot.store_safe_json);
    } else {
        (void)reply_json(fd, R"({"error":"queue_unavailable"})");
    }
}

void saved_reply(int fd) {
    if (!ready()) {
        (void)reply_json(fd, R"({"error":"not_signed_in"})");
        return;
    }
    const store_saved::Snapshot snapshot =
        store_saved::fetch(http, origin, bearer);
    if (snapshot.state == store_saved::State::unauthorized) {
        clear_session();
        (void)reply_json(fd, R"({"error":"not_signed_in"})");
    } else if (snapshot.state == store_saved::State::available) {
        (void)reply_json(fd, snapshot.store_safe_json);
    } else {
        (void)reply_json(fd, R"({"error":"saved_unavailable"})");
    }
}

void install_request(int fd) {
    std::uint8_t length = 0;
    if (!receive_all(fd, &length, 1) || length != 36) {
        (void)reply_json(fd, R"({"state":"invalid_id"})");
        return;
    }
    char id[36];
    if (!receive_all(fd, id, sizeof(id)) ||
        !resident::valid_synthetic_product_id(
            std::string_view(id, sizeof(id)))) {
        (void)reply_json(fd, R"({"state":"invalid_id"})");
        return;
    }
    if (!install_enabled) {
        (void)reply_json(fd, R"({"state":"disabled"})");
        return;
    }
    if (!ready()) {
        (void)reply_json(fd, R"({"state":"not_signed_in"})");
        return;
    }
    std::uint8_t proof[32]{};
    std::uint8_t challenge_reply[36] = {'K','F','I','C'};
    randombytes_buf(challenge_reply + 4, 32);
    resident::InstallActionGate action;
    if (!action.begin(install_enabled, install_action_key,
                      std::string_view(id, sizeof(id)), challenge_reply + 4)) {
        kfc_handoff_scrub(challenge_reply, sizeof(challenge_reply));
        (void)reply_json(fd, R"({"state":"unauthorized"})");
        return;
    }
    const bool authorized = send_all(fd, challenge_reply,
                                     sizeof(challenge_reply)) &&
        receive_all(fd, proof, sizeof(proof)) &&
        action.consume(install_action_key, std::string_view(id, sizeof(id)),
                       proof);
    char attempt_id[33]{};
    static constexpr char hex[] = "0123456789abcdef";
    if (authorized) for (unsigned i = 0; i < 16; ++i) {
        const std::uint8_t byte = challenge_reply[4 + i];
        attempt_id[2 * i] = hex[byte >> 4];
        attempt_id[2 * i + 1] = hex[byte & 15];
    }
    kfc_handoff_scrub(proof, sizeof(proof));
    kfc_handoff_scrub(challenge_reply, sizeof(challenge_reply));
    if (!authorized) {
        (void)reply_json(fd, R"({"state":"unauthorized"})");
        return;
    }
    // Refresh the authenticated native selection map immediately before a
    // request. Only the synthetic product ID arrived over this socket.
    std::string safe;
    if (!broker.refresh_store_projection(safe)) {
        kfc_handoff_scrub(attempt_id, sizeof(attempt_id));
        if (!broker.session_bound()) clear_session();
        (void)reply_json(fd, R"({"state":"catalog_unavailable"})");
        return;
    }
    const InstallResult result = broker.install_product(
        std::string_view(id, sizeof(id)), attempt_id);
    kfc_handoff_scrub(attempt_id, sizeof(attempt_id));
    if (!broker.session_bound()) clear_session();
    char body[96];
    const int count = result.state == State::installer_rejected ?
        std::snprintf(body, sizeof(body),
            "{\"state\":\"installer_rejected\",\"nativeResult\":%d}",
            result.native_result) :
        std::snprintf(body, sizeof(body),
            "{\"state\":\"%s\"}", state_name(result.state));
    if (count > 0 && static_cast<std::size_t>(count) < sizeof(body))
        (void)reply_json(fd, std::string_view(body, static_cast<std::size_t>(count)));
}

void handle_query(int fd) {
    std::uint8_t operation = 0;
    if (!receive_all(fd, &operation, 1)) return;
    if (operation == 'X') {
        (void)reply_json(fd, R"({"stopping":true})");
        stop_requested = true;
        return;
    }
    if (operation == 'A') {
        const bool authenticated = !bound || ready();
        account_reply(fd, authenticated);
        return;
    }
    if (operation == 'S' || operation == 'T') { status_reply(fd); return; }
    if (operation == 'L') { reinstall_probe_request(fd); return; }
    if (operation == 'Q') { queue_reply(fd); return; }
    if (operation == 'W') { saved_reply(fd); return; }
    if (operation == 'I') { install_request(fd); return; }
    if (operation == 'R') {
        std::string projection;
        const bool available = resident::load_authenticated_projection(
            [] { return ready(); },
            [](std::string &out) { return broker.refresh_store_projection(out); },
            [] { return broker.session_bound(); },
            [] { clear_session(); }, projection, max_projection);
        if (available) (void)reply_json(fd, projection);
        else (void)reply_json(fd, R"({"error":"catalog_unavailable"})");
        return;
    }
    if (operation != 'P') {
        (void)reply_json(fd, R"({"error":"unsupported"})");
        return;
    }
    std::string projection;
    const bool available = resident::load_visual_projection(
        [] { return ready(); },
        [](std::string &out) {
            return broker.refresh_store_projection(out) &&
                   out.size() <= max_projection;
        },
        [] { return broker.session_bound(); },
        [] { clear_session(); },
        [](std::string &out) { return guest_projection(out); },
        projection);
    if (available) (void)reply_json(fd, projection);
    else (void)reply_json(fd, R"({"error":"catalog_unavailable"})");
}

void handle_bind(int fd, std::uint8_t nonce[32]) {
    std::uint8_t client_challenge[32]{};
    std::uint8_t helper_challenge[32]{};
    std::uint8_t server_proof[32]{};
    std::uint8_t bind_proof[32]{};
    std::uint8_t enable_proof[32]{};
    char candidate_origin[256]{};
    char candidate_bearer[257]{};
    bool accepted = false;
    do {
        if (bound || !receive_all(fd, client_challenge, sizeof(client_challenge))) break;
        randombytes_buf(helper_challenge, sizeof(helper_challenge));
        kfc_handoff_server_proof(nonce, client_challenge, helper_challenge,
                                 server_proof);
        std::uint8_t answer[68] = {'K','F','H','1'};
        std::memcpy(answer + 4, helper_challenge, 32);
        std::memcpy(answer + 36, server_proof, 32);
        if (!send_all(fd, answer, sizeof(answer))) break;
        kfc_handoff_scrub(answer, sizeof(answer));

        std::uint8_t prefix[7]{};
        if (!receive_all(fd, prefix, sizeof(prefix)) ||
            std::memcmp(prefix, "KFB1", 4) != 0) break;
        const std::size_t origin_size = prefix[4];
        const std::size_t bearer_size =
            (static_cast<std::size_t>(prefix[5]) << 8) | prefix[6];
        if (!origin_size || origin_size > 255 ||
            bearer_size < 20 || bearer_size > 256 ||
            !receive_all(fd, candidate_origin, origin_size) ||
            !receive_all(fd, candidate_bearer, bearer_size) ||
            !receive_all(fd, bind_proof, sizeof(bind_proof))) break;
        std::uint8_t features = 0;
        if (!receive_all(fd, &features, 1) || features > 1 ||
            !receive_all(fd, enable_proof, sizeof(enable_proof))) break;
        std::uint8_t enable_any = 0;
        for (std::uint8_t ch : enable_proof) enable_any |= ch;
        if ((features == 0 && enable_any != 0) ||
            (features == 1 &&
             !kfc_handoff_verify_install_enable_proof(nonce,
                 client_challenge, helper_challenge, enable_proof))) break;
        const std::string_view selected(candidate_origin, origin_size);
        const std::string_view token(candidate_bearer, bearer_size);
        if (kfc::normalize_store_origin(selected) != selected ||
            !kfc_handoff_verify_bind_proof(nonce, client_challenge,
                helper_challenge, candidate_origin, origin_size,
                candidate_bearer, bearer_size, bind_proof) ||
            !authenticate(selected, token) ||
            !broker.bind_session(selected, selected, token)) break;
        origin.assign(selected);
        bearer.assign(token);
        expires = std::chrono::steady_clock::now() + session_lifetime;
        bound = true;
        install_enabled = features == 1;
        clear_device_request();
        device_error.clear();
        if (install_enabled)
            kfc_handoff_install_action_key(nonce, client_challenge,
                helper_challenge, install_action_key);
        accepted = true;
    } while (false);
    const char result[5] = {'K','F','A','1', accepted ? '\1' : '\0'};
    (void)send_all(fd, result, sizeof(result));
    if (accepted) kfc_handoff_scrub(nonce, 32); // single successful bind
    kfc_handoff_scrub(client_challenge, sizeof(client_challenge));
    kfc_handoff_scrub(helper_challenge, sizeof(helper_challenge));
    kfc_handoff_scrub(server_proof, sizeof(server_proof));
    kfc_handoff_scrub(bind_proof, sizeof(bind_proof));
    kfc_handoff_scrub(enable_proof, sizeof(enable_proof));
    kfc_handoff_scrub(candidate_origin, sizeof(candidate_origin));
    kfc_handoff_scrub(candidate_bearer, sizeof(candidate_bearer));
}

#if KFC_STORE_DEVICE_INSTALL_ENABLE
// One-use, native-only feature handshake for a helper launched by ShellUI.
// The scoped pairing token remains in the helper; this message contains no
// bearer, package URL, product ID, or installer ticket.
void handle_device_install_enable(int fd, std::uint8_t nonce[32]) {
    std::uint8_t request[33]{};
    std::uint8_t challenge[32]{};
    std::uint8_t proof[32]{};
    std::array<std::uint8_t, 32> action_key{};
    resident::DeviceInstallEnableGate gate;
    bool accepted = false;
    do {
        if (!receive_all(fd, request, sizeof(request)) ||
            !bound || !device_persisted_session || install_enabled ||
            !ready()) break;
        randombytes_buf(challenge, sizeof(challenge));
        const resident::DeviceInstallEnableContext context{
            true, KFC_STORE_DEVICE_INSTALL_SHAPE_ONLY != 0,
            bound, true, install_enabled, request[0]};
        if (!gate.begin(context, std::span<const std::uint8_t, 32>(nonce, 32),
                        std::span<const std::uint8_t, 32>(request + 1, 32),
                        challenge)) break;
        std::uint8_t answer[36] = {'K','F','E','2'};
        std::memcpy(answer + 4, challenge, sizeof(challenge));
        const bool sent = send_all(fd, answer, sizeof(answer));
        kfc_handoff_scrub(answer, sizeof(answer));
        if (!sent || !receive_all(fd, proof, sizeof(proof)) ||
            !gate.complete(proof, action_key) || !ready()) break;
        std::memcpy(install_action_key, action_key.data(), action_key.size());
        install_enabled = true;
        accepted = true;
    } while (false);
    const char result[5] = {'K','F','A','2', accepted ? '\1' : '\0'};
    (void)send_all(fd, result, sizeof(result));
    if (accepted) kfc_handoff_scrub(nonce, 32);
    kfc_handoff_scrub(request, sizeof(request));
    kfc_handoff_scrub(challenge, sizeof(challenge));
    kfc_handoff_scrub(proof, sizeof(proof));
    kfc_handoff_scrub(action_key.data(), action_key.size());
}
#endif

void handle_client(int fd, std::uint8_t nonce[32]) {
    const timeval timeout{5, 0};
    (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    std::uint8_t magic[4]{};
    if (!receive_all(fd, magic, sizeof(magic))) return;
    if (std::memcmp(magic, "KFCQ", 4) == 0) handle_query(fd);
    else if (std::memcmp(magic, "KFS1", 4) == 0) {
        const timeval bind_timeout{20, 0};
        (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                         &bind_timeout, sizeof(bind_timeout));
        (void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                         &bind_timeout, sizeof(bind_timeout));
        handle_bind(fd, nonce);
    }
#if KFC_STORE_DEVICE_INSTALL_ENABLE
    else if (std::memcmp(magic, "KFS2", 4) == 0) {
        const timeval enable_timeout{20, 0};
        (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                         &enable_timeout, sizeof(enable_timeout));
        (void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                         &enable_timeout, sizeof(enable_timeout));
        handle_device_install_enable(fd, nonce);
    }
#endif
}
} // namespace

int main() {
    signal(SIGPIPE, SIG_IGN);
    (void)sceNetCtlInit();
    (void)sceNetInit();
    if (sodium_init() < 0) return 1;
    std::uint8_t nonce[32]{};
    if (!kfc_handoff_read_nonce_slot(launch_slot, nonce)) return 1;
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) return 1;
    int reuse = 1;
    (void)setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
                     &reuse, sizeof(reuse));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, reinterpret_cast<sockaddr *>(&address),
             sizeof(address)) != 0 || listen(listener, 4) != 0) {
        close(listener);
        return 1;
    }
    if (listener >= FD_SETSIZE) {
        close(listener);
        return 1;
    }
    bool retry_saved_pairing = false;
    std::chrono::steady_clock::time_point next_saved_pairing_retry{};
    const auto schedule_saved_pairing_retry = [&] {
        retry_saved_pairing = true;
        next_saved_pairing_retry =
            std::chrono::steady_clock::now() + device_poll_interval;
        device_error = resident::pairing_retry_reason(console_identity_present);
    };
    if (ensure_session_dir() && selected_origin(configured_origin)) {
        std::string previous_origin, previous_id;
        const ConsoleIdentityLoad loaded = load_console_identity(
            configured_origin, previous_origin, previous_id);
        bool rotated_origin = false;
        bool rotation_blocked = loaded == ConsoleIdentityLoad::invalid;
        if (loaded == ConsoleIdentityLoad::other_origin) {
            bool pairing_present = false;
            rotated_origin = old_origin_pairing_valid(
                previous_origin, previous_id, pairing_present) &&
                kfc::resident::archive_origin_identity(session_dir,
                                                      pairing_present);
            rotation_blocked = !rotated_origin;
        } else if (loaded == ConsoleIdentityLoad::missing) {
            const auto pairing = inspect_pairing_without_identity(
                configured_origin);
            if (pairing == PairingWithoutIdentity::other_origin) {
                rotated_origin = kfc::resident::archive_origin_pairing_only(
                    session_dir);
                rotation_blocked = !rotated_origin;
            } else if (pairing == PairingWithoutIdentity::invalid) {
                rotation_blocked = true;
            }
        }
        if (rotation_blocked) {
            device_error = "console_invalid";
        } else if (loaded == ConsoleIdentityLoad::ready) {
            const auto restored = restore_pairing(configured_origin);
            if (restored == resident::PairingRestore::retry)
                schedule_saved_pairing_retry();
            else if (restored != resident::PairingRestore::restored)
                next_device_poll = std::chrono::steady_clock::now();
        } else {
            // Enroll this console before considering a saved human pairing.
            // A prior pairing has no consoleId and must not bypass Admin
            // approval of the new, persistent console identity.
            const ConsoleStart started =
                start_console_identity(configured_origin);
            if (started == ConsoleStart::started) {
                if (!rotated_origin) (void)unlink(pairing_file);
            } else if (started == ConsoleStart::unsupported) {
                if (rotated_origin) {
                    start_device_pairing(configured_origin);
                } else {
                    const auto restored = restore_pairing(configured_origin);
                    if (restored == resident::PairingRestore::retry)
                        schedule_saved_pairing_retry();
                    else if (restored != resident::PairingRestore::restored)
                        start_device_pairing(configured_origin);
                }
            } else {
                device_error = "console_unavailable";
            }
        }
    } else device_error = "server_not_configured";
    while (!stop_requested) {
        const auto now = resident::Clock::now();
        if (resident::expire_if_due(bound, expires, now, [] {
                clear_session();
            })) {
            stop_requested = true;
            break;
        }
        if (!bound && !configured_origin.empty()) {
            if (retry_saved_pairing &&
                std::chrono::steady_clock::now() >= next_saved_pairing_retry) {
                const auto restored = restore_pairing(configured_origin);
                if (restored == resident::PairingRestore::retry)
                    schedule_saved_pairing_retry();
                else {
                    retry_saved_pairing = false;
                    if (restored != resident::PairingRestore::restored) {
                        if (console_identity_present)
                            next_device_poll = std::chrono::steady_clock::now();
                        else
                            start_device_pairing(configured_origin);
                    }
                }
            }
            if (!retry_saved_pairing && !bound) {
                if (console_identity_present)
                    poll_console_identity(configured_origin);
                else
                    poll_device_pairing(configured_origin);
            }
        }
        const int wait_ms = resident::accept_wait_ms(bound, expires, now);
        timeval wait_time{wait_ms / 1000, (wait_ms % 1000) * 1000};
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(listener, &readable);
        const int selected = select(listener + 1, &readable, nullptr, nullptr,
                                    &wait_time);
        if (selected < 0) { if (errno == EINTR) continue; break; }
        if (selected == 0) continue;
        int fd = accept(listener, nullptr, nullptr);
        if (fd < 0) { if (errno == EINTR) continue; break; }
        handle_client(fd, nonce);
        close(fd);
    }
    close(listener);
    clear_device_request();
    clear_console_identity_memory();
    clear_session();
    kfc_handoff_scrub(nonce, sizeof(nonce));
    return 0;
}
