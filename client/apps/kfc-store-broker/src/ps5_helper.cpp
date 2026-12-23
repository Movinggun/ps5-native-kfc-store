#include "ps5_transport.hpp"
#include "secret.hpp"

#include <jansson.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <sys/time.h>

extern "C" {
int sceNetSocket(const char *, int, int, int);
int sceNetConnect(int, const void *, unsigned int);
int sceNetSend(int, const void *, std::size_t, int);
int sceNetRecv(int, void *, std::size_t, int);
int sceNetSocketClose(int);
int sceNetShutdown(int, int);
int sceNetSetsockopt(int, int, int, const void *, unsigned int);
int sceNetInetPton(int, const char *, void *);
int sceNetHtons(int);
int sceKernelUsleep(std::uint32_t);
extern const unsigned char kfc_broker_helper_elf[];
extern const unsigned char kfc_broker_helper_elf_end[];
}

namespace kfc::store_broker {
namespace {

constexpr int helper_port = 19178;
constexpr int elfldr_port = 9021;
constexpr std::size_t max_reply = 4096;

struct SceAddress {
    std::uint8_t length = 16;
    std::uint8_t family = 2;
    std::uint16_t port = 0;
    std::uint32_t address = 0;
    std::uint16_t virtual_port = 0;
    char padding[6]{};
};

struct Socket {
    int fd = -1;
    explicit Socket(int value = -1) : fd(value) {}
    ~Socket() { if (fd >= 0) (void)sceNetSocketClose(fd); }
    Socket(const Socket &) = delete;
    Socket &operator=(const Socket &) = delete;
};

Socket connect_local(int port, int timeout_seconds) {
    Socket socket(sceNetSocket("KFC broker helper", 2, 1, 6));
    if (socket.fd < 0) return Socket();
    const timeval timeout{timeout_seconds, 0};
    (void)sceNetSetsockopt(socket.fd, SOL_SOCKET, SO_RCVTIMEO,
                           &timeout, sizeof(timeout));
    (void)sceNetSetsockopt(socket.fd, SOL_SOCKET, SO_SNDTIMEO,
                           &timeout, sizeof(timeout));
    SceAddress address;
    address.port = static_cast<std::uint16_t>(sceNetHtons(port));
    if (sceNetInetPton(2, "127.0.0.1", &address.address) < 0 ||
        sceNetConnect(socket.fd, &address, sizeof(address)) < 0)
        return Socket();
    const int fd = socket.fd;
    socket.fd = -1;
    return Socket(fd);
}

bool send_all(int fd, const void *bytes, std::size_t length) {
    const auto *cursor = static_cast<const unsigned char *>(bytes);
    while (length) {
        const int sent = sceNetSend(fd, cursor, length, 0);
        if (sent <= 0) return false;
        cursor += sent;
        length -= static_cast<std::size_t>(sent);
    }
    return true;
}

struct Exchange {
    HelperDelivery delivery = HelperDelivery::not_sent;
    std::string line;
};

Exchange exchange(std::string_view request, int timeout_seconds) {
    if (request.size() > 4095) return {};
    Socket socket = connect_local(helper_port, timeout_seconds);
    if (socket.fd < 0) return {};
    // Once any send has been attempted, a failed exchange is conservatively
    // ambiguous: the helper may already have parsed the newline request.
    Exchange out;
    out.delivery = HelperDelivery::response_lost;
    if (!send_all(socket.fd, request.data(), request.size()) ||
        !send_all(socket.fd, "\n", 1)) return out;
    char chunk[512];
    while (out.line.size() < max_reply) {
        const int got = sceNetRecv(socket.fd, chunk, sizeof(chunk), 0);
        if (got <= 0) return out;
        const char *end = static_cast<const char *>(std::memchr(chunk, '\n', got));
        const std::size_t used = end ? static_cast<std::size_t>(end - chunk) :
                                       static_cast<std::size_t>(got);
        if (used > max_reply - out.line.size()) return out;
        out.line.append(chunk, used);
        if (end) {
            out.delivery = HelperDelivery::replied;
            return out;
        }
    }
    return out;
}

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
};

bool text_field(json_t *object, const char *key, std::size_t max,
                std::string &out) {
    json_t *item = json_object_get(object, key);
    if (!json_is_string(item) || json_string_length(item) > max) return false;
    out.assign(json_string_value(item), json_string_length(item));
    return out.find('\0') == std::string::npos;
}

bool int_field(json_t *object, const char *key, int &out) {
    json_t *item = json_object_get(object, key);
    if (!json_is_integer(item)) return false;
    const auto value = json_integer_value(item);
    if (value < std::numeric_limits<int>::min() ||
        value > std::numeric_limits<int>::max()) return false;
    out = static_cast<int>(value);
    return true;
}

bool u64_field(json_t *object, const char *key, std::uint64_t &out) {
    json_t *item = json_object_get(object, key);
    if (!json_is_integer(item) || json_integer_value(item) < 0) return false;
    out = static_cast<std::uint64_t>(json_integer_value(item));
    return true;
}

bool ping() {
    const Exchange response = exchange("{\"op\":\"ping\"}", 2);
    if (response.delivery != HelperDelivery::replied) return false;
    JsonRoot root(response.line);
    int version = 0;
    int status_layout_version = 0;
    int result = -1;
    // Older v2 helpers omit copy progress and cannot safely complete a job.
    return root.value && json_is_true(json_object_get(root.value, "ok")) &&
           int_field(root.value, "version", version) && version == 2 &&
           int_field(root.value, "statusLayoutVersion",
                     status_layout_version) && status_layout_version == 3 &&
           int_field(root.value, "result", result) && result == 0;
}

bool launch_helper() {
    const std::size_t size = static_cast<std::size_t>(
        kfc_broker_helper_elf_end - kfc_broker_helper_elf);
    if (size < 4096 || size > 2 * 1024 * 1024) return false;
    Socket socket = connect_local(elfldr_port, 5);
    return socket.fd >= 0 && send_all(socket.fd, kfc_broker_helper_elf, size) &&
           sceNetShutdown(socket.fd, 1) >= 0;
}

} // namespace

bool Ps5HelperClient::ensure_ready() {
    if (ping()) return true;
    // A failed ping could mean an unresponsive resident helper. The ELF
    // loader's repeated launch should be avoided when 19178 is already bound.
    Socket probe = connect_local(helper_port, 2);
    if (probe.fd >= 0 || !launch_helper()) return false;
    for (int attempt = 0; attempt < 40; ++attempt) {
        if (ping()) return true;
        (void)sceKernelUsleep(250000);
    }
    return false;
}

HelperReply Ps5HelperClient::submit(std::string_view ticket_url,
                                     std::string_view content_name,
                                     std::string_view content_id) {
    HelperReply out;
    if (ticket_url.empty() || ticket_url.size() > 2048 ||
        content_name.empty() || content_name.size() > 160 ||
        content_id.size() >= 48) return out;
    json_t *request = json_object();
    if (!request) return out;
    json_object_set_new(request, "op", json_string("install"));
    json_object_set_new(request, "url", json_stringn(ticket_url.data(), ticket_url.size()));
    json_object_set_new(request, "contentName",
                        json_stringn(content_name.data(), content_name.size()));
    json_object_set_new(request, "contentId",
                        json_stringn(content_id.data(), content_id.size()));
    char *encoded = json_dumps(request, JSON_COMPACT | JSON_ENSURE_ASCII);
    json_decref(request);
    if (!encoded) return out;
    // A long native call may outlive this bounded reply wait. The caller
    // reconciles a lost reply from exact, read-only native status instead of
    // resubmitting the package.
    const Exchange response = exchange(encoded, 120);
    secure_zero(encoded, std::strlen(encoded));
    std::free(encoded);
    out.delivery = response.delivery;
    if (response.delivery != HelperDelivery::replied) return out;
    JsonRoot root(response.line);
    if (!root.value || !int_field(root.value, "result", out.native_result)) {
        out.delivery = HelperDelivery::response_lost;
        return out;
    }
    json_t *ok = json_object_get(root.value, "ok");
    if (!json_is_boolean(ok)) {
        out.delivery = HelperDelivery::response_lost;
        return out;
    }
    out.ok = json_is_true(ok);
    json_t *id = json_object_get(root.value, "contentId");
    if (id && !text_field(root.value, "contentId", 47, out.content_id))
        out.delivery = HelperDelivery::response_lost;
    if (out.ok && !id) out.delivery = HelperDelivery::response_lost;
    return out;
}

HelperStatus Ps5HelperClient::status() {
    HelperStatus out;
    const Exchange response = exchange("{\"op\":\"status\"}", 2);
    if (response.delivery != HelperDelivery::replied) return out;
    JsonRoot root(response.line);
    if (!root.value || !json_is_true(json_object_get(root.value, "ok")))
        return out;
    json_t *active = json_object_get(root.value, "active");
    json_t *copy_only = json_object_get(root.value, "copyOnly");
    if (!json_is_boolean(active) ||
        !json_is_boolean(copy_only) ||
        !text_field(root.value, "contentId", 47, out.content_id) ||
        !text_field(root.value, "status", 32, out.phase) ||
        !u64_field(root.value, "downloadedBytes", out.downloaded_bytes) ||
        !u64_field(root.value, "totalBytes", out.total_bytes) ||
        !int_field(root.value, "promoteProgress", out.promote_progress) ||
        !int_field(root.value, "errorCode", out.error_code) ||
        !int_field(root.value, "localCopyPercent", out.local_copy_percent) ||
        (json_is_true(copy_only) &&
         (out.local_copy_percent < 0 || out.local_copy_percent > 100)))
        return {};
    out.active = json_is_true(active);
    out.copy_only = json_is_true(copy_only);
    out.available = true;
    return out;
}

TitlePresence Ps5HelperClient::probe_title(std::string_view title_id,
                                           std::string_view platform) {
    const std::string_view prefix = platform == "PS5" ? "PPSA" :
        platform == "PS4" ? "CUSA" : "";
    if (prefix.empty() || title_id.size() != 9 ||
        !title_id.starts_with(prefix) ||
        !std::all_of(title_id.begin() + 4, title_id.end(), [](char ch) {
            return ch >= '0' && ch <= '9';
        })) return TitlePresence::unknown;
    // Validated title/platform contain no JSON metacharacters. This query is
    // read-only and never launches another helper or submits a package.
    const std::string request = "{\"op\":\"probe_title\",\"titleId\":\"" +
        std::string(title_id) + "\",\"platform\":\"" +
        std::string(platform) + "\"}";
    const Exchange response = exchange(std::string_view(request), 2);
    if (response.delivery != HelperDelivery::replied)
        return TitlePresence::unknown;
    JsonRoot root(response.line);
    std::string presence, version;
    if (!root.value || json_object_size(root.value) != 3 ||
        !json_is_true(json_object_get(root.value, "ok")) ||
        !text_field(root.value, "presence", 13, presence) ||
        !text_field(root.value, "version", 31, version))
        return TitlePresence::unknown;
    if (presence == "not_installed" && version.empty())
        return TitlePresence::not_installed;
    if (presence == "installed" && !version.empty())
        return TitlePresence::installed;
    return TitlePresence::unknown;
}

} // namespace kfc::store_broker
