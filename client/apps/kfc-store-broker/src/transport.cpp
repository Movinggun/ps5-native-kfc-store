#include "transport.hpp"
#include "secret.hpp"

#include "../../kfc-shop/native/src/server_origin.hpp"

#include <algorithm>
#include <chrono>
#include <string>
#include <string_view>

namespace kfc::store_broker {
namespace {

bool safe_origin(std::string_view origin) {
    return kfc::normalize_store_origin(origin) == origin;
}

bool package_id_valid(std::string_view id) {
    return id.size() == 24 && std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

bool uuid_valid(std::string_view id) {
    if (id.size() != 36) return false;
    for (std::size_t i = 0; i < id.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (id[i] != '-') return false;
        } else if (!((id[i] >= '0' && id[i] <= '9') ||
                     (id[i] >= 'a' && id[i] <= 'f'))) return false;
    }
    return true;
}

bool kfc_sandbox_slot(std::string_view name) {
    constexpr std::string_view prefix = "PPSA99550_";
    if (!name.starts_with(prefix) || name.size() <= prefix.size() ||
        name.size() > prefix.size() + 6) return false;
    return std::all_of(name.begin() + prefix.size(), name.end(), [](char c) {
        return c >= '0' && c <= '9';
    });
}

} // namespace

ProjectionReply HttpBackend::store_projection(std::string_view origin,
                                               std::string_view bearer) {
    ProjectionReply out;
    if (!safe_origin(origin) || bearer.empty()) {
        out.http_status = 400;
        return out;
    }
    const std::string url = std::string(origin) + "/api/store/projection";
    const auto fetch = [&](unsigned layout_version) {
        return http_.store_projection_request(url, bearer, layout_version,
                                              2 * 1024 * 1024);
    };
    unsigned requested_version = native_layout_version_;
    HttpReply response = fetch(requested_version);
    if (native_layout_version_ == 2 && response.reached &&
        (response.status == 400 || response.status == 404 ||
         response.status == 413 || response.status == 422 ||
         response.status == 501)) {
        requested_version = 1;
        response = fetch(1);
    }
    if (!response.reached) {
        out.http_status = 503;
        return out;
    }
    out.http_status = response.status;
    if (response.status == 200) {
        out.projection = json_.store_projection(response.body);
        // A server that ignores the opt-in header, or emits a malformed v2
        // layout, must never leave the Store without its known-good v1 layout.
        if (requested_version == 2 &&
            (!out.projection.valid ||
             out.projection.native_layout_version != 2)) {
            response = fetch(1);
            if (!response.reached) return {503, {}};
            out.http_status = response.status;
            out.projection = response.status == 200
                ? json_.store_projection(response.body) : StoreProjection{};
        }
    }
    if (requested_version == 1 &&
        out.projection.native_layout_version == 2)
        out.projection = {};
    return out;
}

PackageLookup HttpBackend::find_package(std::string_view origin,
                                        std::string_view bearer,
                                        std::string_view package_id) {
    if (!safe_origin(origin) || !package_id_valid(package_id)) return {400, {}};
    constexpr unsigned page_size = 50;
    constexpr unsigned max_pages = 2000;
    const auto started = std::chrono::steady_clock::now();
    for (unsigned page = 1; page <= max_pages; ++page) {
        if (std::chrono::steady_clock::now() - started >
            std::chrono::seconds(30)) return {503, {}};
        const std::string url = std::string(origin) + "/api/catalog?page=" +
                                std::to_string(page) + "&limit=" +
                                std::to_string(page_size);
        const HttpReply response = http_.request("GET", url, bearer, {}, 2 * 1024 * 1024);
        if (!response.reached) return {503, {}};
        if (response.status != 200) return {response.status, {}};
        const CatalogPage parsed = json_.catalog_page(response.body, package_id);
        if (!parsed.valid || parsed.page != page || parsed.page_size != page_size ||
            parsed.total > max_pages * page_size) return {502, {}};
        if (parsed.found) return {200, parsed.package};
        if (page * page_size >= parsed.total) return {404, {}};
    }
    return {404, {}};
}

TicketReply HttpBackend::install_v2(std::string_view origin,
                                    std::string_view bearer,
                                    std::string_view package_id) {
    TicketReply out;
    if (!safe_origin(origin) || !package_id_valid(package_id)) {
        out.http_status = 400;
        return out;
    }
    const std::string url = std::string(origin) + "/api/packages/" +
                            std::string(package_id) + "/install-v2";
    const HttpReply response = http_.request("POST", url, bearer, "{}", 4096);
    if (!response.reached) {
        out.http_status = 503;
        return out;
    }
    if (response.status != 200) {
        out.http_status = response.status;
        return out;
    }
    out = json_.ticket(response.body);
    out.http_status = response.status;
    return out;
}

void HttpBackend::cancel_job(std::string_view origin, std::string_view bearer,
                             std::string_view job_id) {
    if (!safe_origin(origin) || !uuid_valid(job_id)) return;
    const std::string url = std::string(origin) + "/api/installs/" +
                            std::string(job_id) + "/cancel";
    (void)http_.request("POST", url, bearer, "{}", 4096);
}

JobStatus HttpBackend::job_status(std::string_view origin,
                                  std::string_view bearer,
                                  std::string_view job_id) {
    if (!safe_origin(origin) || !uuid_valid(job_id)) return {};
    const std::string url = std::string(origin) + "/api/installs/" +
                            std::string(job_id);
    const HttpReply response = http_.request("GET", url, bearer, {}, 8192);
    if (!response.reached || response.status != 200) return {};
    return json_.job(response.body, job_id);
}

HelperReply LoopbackInstaller::submit(std::string_view ticket_url,
                                      std::string_view content_name,
                                      std::string_view content_id) {
    if (!helper_.ensure_ready()) return {};
    return helper_.submit(ticket_url, content_name, content_id);
}

bool bind_native_session(Broker &broker, NativeSessionInput &input) {
    const bool bound = broker.bind_session(input.selected_origin,
                                            input.saved_origin, input.bearer);
    secure_clear(input.bearer);
    return bound;
}

bool discover_and_bind_session(Broker &broker, SessionFiles &files,
                               HttpClient &http, JsonCodec &json) {
    std::vector<std::string> entries;
    if (!files.list_sandbox(entries) || entries.size() > 256) return false;
    std::string slot;
    for (const std::string &name : entries) {
        if (!kfc_sandbox_slot(name)) continue;
        if (!slot.empty()) return false; // Ambiguous active KFC sandboxes.
        slot = name;
    }
    if (slot.empty()) return false;
    const std::string base = "/mnt/sandbox/" + slot + "/download0/";
    std::string config_json;
    std::string session_json;
    if (!files.read_file(base + "kfc-shop-server.json", 1024, config_json) ||
        !files.read_file(base + "kfc-shop-session.json", 8192, session_json)) {
        secure_clear(session_json);
        return false;
    }
    NativeSessionInput input;
    const bool parsed = json.session(config_json, session_json, input);
    secure_clear(session_json);
    if (!parsed || !safe_origin(input.selected_origin) ||
        input.saved_origin != input.selected_origin) {
        secure_clear(input.bearer);
        return false;
    }
    const HttpReply verified = http.request(
        "GET", input.selected_origin + "/api/auth/me", input.bearer, {}, 4096);
    if (!verified.reached || verified.status != 200 ||
        !json.auth_me(verified.body)) {
        secure_clear(input.bearer);
        return false;
    }
    return bind_native_session(broker, input);
}

} // namespace kfc::store_broker
