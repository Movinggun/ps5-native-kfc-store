#pragma once

#include "transport.hpp"

namespace kfc::store_broker {

// Compile these against the PS5 Payload SDK. The caller owns each object and
// runs Broker/transport operations on a serialized native worker thread.
class Ps5HttpClient final : public HttpClient {
public:
    HttpReply request(std::string_view method, std::string_view url,
                      std::string_view bearer, std::string_view body,
                      std::size_t max_body) override;
    HttpReply store_projection_request(std::string_view url,
                                       std::string_view bearer,
                                       unsigned layout_version,
                                       std::size_t max_body) override;
    HttpReply store_preview_request(std::string_view url,
                                    unsigned layout_version,
                                    std::size_t max_body);
private:
    HttpReply request_with_native_layout(std::string_view method,
                                         std::string_view url,
                                         std::string_view bearer,
                                         std::string_view body,
                                         std::size_t max_body,
                                         unsigned layout_version);
};

class Ps5JsonCodec final : public JsonCodec {
public:
    StoreProjection store_projection(std::string_view json) override;
    CatalogPage catalog_page(std::string_view json,
                             std::string_view package_id) override;
    TicketReply ticket(std::string_view json) override;
    JobStatus job(std::string_view json,
                  std::string_view expected_job_id) override;
    bool session(std::string_view config_json,
                 std::string_view session_json,
                 NativeSessionInput &out) override;
    bool auth_me(std::string_view json) override;
};

class Ps5HelperClient final : public HelperClient {
public:
    bool ensure_ready() override;
    HelperReply submit(std::string_view ticket_url,
                       std::string_view content_name,
                       std::string_view content_id) override;
    HelperStatus status() override;
    TitlePresence probe_title(std::string_view title_id,
                              std::string_view platform) override;
};

class Ps5SessionFiles final : public SessionFiles {
public:
    bool list_sandbox(std::vector<std::string> &entries) override;
    bool read_file(std::string_view path, std::size_t max_size,
                   std::string &body) override;
};

} // namespace kfc::store_broker
