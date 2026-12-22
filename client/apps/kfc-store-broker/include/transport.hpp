#pragma once

#include "broker.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace kfc::store_broker {

struct HttpReply {
    bool reached = false;
    int status = 0;
    std::string body;
};

class HttpClient {
public:
    virtual ~HttpClient() = default;
    // The native implementation disables redirects and caps response bytes.
    virtual HttpReply request(std::string_view method, std::string_view url,
                              std::string_view bearer, std::string_view body,
                              std::size_t max_body) = 0;
    // Only Store projection requests may advertise a layout version. Existing
    // clients retain their version-1 request behavior.
    virtual HttpReply store_projection_request(std::string_view url,
                                               std::string_view bearer,
                                               unsigned layout_version,
                                               std::size_t max_body) {
        (void)layout_version;
        return request("GET", url, bearer, {}, max_body);
    }
};

struct CatalogPage {
    bool valid = false;
    bool found = false;
    PackageInfo package;
    unsigned page = 0;
    unsigned page_size = 0;
    unsigned total = 0;
};

struct NativeSessionInput;

class JsonCodec {
public:
    virtual ~JsonCodec() = default;
    virtual StoreProjection store_projection(std::string_view json) = 0;
    virtual CatalogPage catalog_page(std::string_view json,
                                     std::string_view package_id) = 0;
    virtual TicketReply ticket(std::string_view json) = 0;
    virtual JobStatus job(std::string_view json,
                          std::string_view expected_job_id) = 0;
    virtual bool session(std::string_view config_json,
                         std::string_view session_json,
                         NativeSessionInput &out) = 0;
    virtual bool auth_me(std::string_view json) = 0;
};

// Same KFC backend endpoints as the native title, with native-only bearer.
class HttpBackend final : public Backend {
public:
    HttpBackend(HttpClient &http, JsonCodec &json,
                unsigned native_layout_version = 1)
        : http_(http), json_(json),
          native_layout_version_(native_layout_version == 2 ? 2 : 1) {}
    ProjectionReply store_projection(std::string_view origin,
                                     std::string_view bearer) override;
    PackageLookup find_package(std::string_view origin, std::string_view bearer,
                               std::string_view package_id) override;
    TicketReply install_v2(std::string_view origin, std::string_view bearer,
                           std::string_view package_id) override;
    void cancel_job(std::string_view origin, std::string_view bearer,
                    std::string_view job_id) override;
    JobStatus job_status(std::string_view origin, std::string_view bearer,
                         std::string_view job_id) override;

private:
    HttpClient &http_;
    JsonCodec &json_;
    unsigned native_layout_version_;
};

class HelperClient {
public:
    virtual ~HelperClient() = default;
    virtual bool ensure_ready() = 0;
    virtual HelperReply submit(std::string_view ticket_url,
                               std::string_view content_name,
                               std::string_view content_id) = 0;
    virtual HelperStatus status() = 0;
    virtual TitlePresence probe_title(std::string_view,
                                      std::string_view) {
        return TitlePresence::unknown;
    }
};

class LoopbackInstaller final : public Installer {
public:
    explicit LoopbackInstaller(HelperClient &helper) : helper_(helper) {}
    HelperReply submit(std::string_view ticket_url,
                       std::string_view content_name,
                       std::string_view content_id) override;
    HelperStatus status() override { return helper_.status(); }
    TitlePresence probe_title(std::string_view title_id,
                              std::string_view platform) override {
        return helper_.probe_title(title_id, platform);
    }

private:
    HelperClient &helper_;
};

// Native KFC app or a privileged shell integration must supply these fields
// through a trusted native channel. No JavaScript registration API is offered.
struct NativeSessionInput {
    std::string selected_origin;
    std::string saved_origin;
    std::string bearer;
};

bool bind_native_session(Broker &broker, NativeSessionInput &input);

class SessionFiles {
public:
    virtual ~SessionFiles() = default;
    virtual bool list_sandbox(std::vector<std::string> &entries) = 0;
    virtual bool read_file(std::string_view path, std::size_t max_size,
                           std::string &body) = 0;
};

// Requires the KFC app sandbox to be mounted while the app is open. Exactly
// one PPSA99550 numeric slot is accepted. No token or path is exposed to JS.
bool discover_and_bind_session(Broker &broker, SessionFiles &files,
                               HttpClient &http, JsonCodec &json);

} // namespace kfc::store_broker
