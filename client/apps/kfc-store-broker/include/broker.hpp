#pragma once

#include <cstdint>
#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace kfc::store_broker {

// Transport adapters run in native code. The Store script supplies only a
// package ID; it never receives the session bearer or installer ticket URL.
struct PackageInfo {
    std::string id;
    std::string name;
    std::string content_id;
    // Authenticated catalog metadata; never supplied by Store JavaScript.
    std::string title_id{};
    std::string platform{};
    std::string kind{};
};

struct PackageLookup {
    int http_status = 0;
    PackageInfo package;
};

struct ProductSelection {
    std::string store_product_id;
    std::string package_id;
};

struct StoreProjection {
    bool valid = false;
    std::string store_safe_json;
    // Native-only mapping; never serialize this field into Store JavaScript.
    std::vector<ProductSelection> selections;
    // 0 means no curated layout, 1 is the stock-slot layout, 2 is the
    // flexible layout. The current Store renderer must continue to use 1.
    unsigned native_layout_version = 0;
};

struct ProjectionReply {
    int http_status = 0;
    StoreProjection projection;
};

struct TicketReply {
    int http_status = 0;
    std::string mode;
    std::string url;
    std::string package_id;
    std::string job_id;
    std::string expires_at;
    std::string filename;
};

struct JobStatus {
    bool available = false;
    std::string phase;
    std::uint64_t bytes = 0;
    std::uint64_t total = 0;
};

class Backend {
public:
    virtual ~Backend() = default;
    virtual ProjectionReply store_projection(std::string_view origin,
                                             std::string_view bearer) = 0;
    // Resolve the ID from the authenticated KFC catalog. Never trust a name or
    // content ID supplied by the Store script.
    virtual PackageLookup find_package(std::string_view origin,
                                       std::string_view bearer,
                                       std::string_view package_id) = 0;
    // POST /api/packages/:id/install-v2 with Authorization: Bearer.
    virtual TicketReply install_v2(std::string_view origin,
                                   std::string_view bearer,
                                   std::string_view package_id) = 0;
    // POST /api/installs/:jobId/cancel after an explicit no-start outcome.
    virtual void cancel_job(std::string_view origin, std::string_view bearer,
                            std::string_view job_id) = 0;
    virtual JobStatus job_status(std::string_view origin,
                                 std::string_view bearer,
                                 std::string_view job_id) = 0;
};

enum class HelperDelivery { not_sent, replied, response_lost };

struct HelperReply {
    HelperDelivery delivery = HelperDelivery::not_sent;
    bool ok = false;
    int native_result = -1;
    std::string content_id;
};

struct HelperStatus {
    bool available = false;
    bool active = false;
    std::string content_id;
    std::string phase;
    std::uint64_t downloaded_bytes = 0;
    std::uint64_t total_bytes = 0;
    int promote_progress = 0;
    int error_code = 0;
    bool copy_only = false;
    int local_copy_percent = 0;
};

enum class TitlePresence { unknown, installed, not_installed };

class Installer {
public:
    virtual ~Installer() = default;
    // Adapter checks/starts the existing helper, then sends one newline JSON
    // request to 127.0.0.1:19178. It must distinguish not-sent from a lost
    // response, since the latter may already be installing. On a successful
    // reply, content_id is the actual ID returned by AppInstUtil.
    virtual HelperReply submit(std::string_view ticket_url,
                               std::string_view content_name,
                               std::string_view content_id) = 0;
    virtual HelperStatus status() = 0;
    // Read-only, exact-title query. Unknown includes any transport or probe
    // failure and can never authorize a same-title reinstall.
    virtual TitlePresence probe_title(std::string_view,
                                      std::string_view) {
        return TitlePresence::unknown;
    }
};

enum class State {
    idle,
    invalid_id,
    not_signed_in,
    busy,
    package_unavailable,
    invalid_ticket,
    installer_unavailable,
    installer_rejected,
    accepted,
    uncertain,
    completed,
    failed,
    canceled,
};

struct InstallResult {
    State state = State::idle;
    std::string job_id;
    // Only set for an explicit native helper rejection. Never contains a
    // package URL, ticket, account token, or content ID.
    int native_result = 0;
};

struct Status {
    State state = State::idle;
    std::string job_id;
    std::string package_id;
    // Store-safe synthetic ID for the job represented by this status.
    std::string store_product_id;
    JobStatus backend;
    HelperStatus helper;
    bool helper_matches = false;
};

// One broker per console session; call on a serialized native worker thread.
class Broker {
public:
    Broker(Backend &backend, Installer &installer)
        : backend_(backend), installer_(installer) {}
    ~Broker();
    Broker(const Broker &) = delete;
    Broker &operator=(const Broker &) = delete;

    // Called only from the KFC native sign-in/session integration. Version-2
    // session origin must match the selected KFC server origin exactly.
    bool bind_session(std::string_view selected_origin,
                      std::string_view saved_session_origin,
                      std::string_view bearer);
    void clear_session();
    bool session_bound() const { return !origin_.empty() && !bearer_.empty(); }
    // Returns only Store-safe JSON. The product/package map remains native.
    bool refresh_store_projection(std::string &store_safe_json);
    InstallResult install_product(std::string_view store_product_id);
    InstallResult install(std::string_view package_id);
    Status status();
    // Store-safe product IDs only. Probe at most one completed base title per
    // idle status request; a targeted pre-dispatch query always probes fresh.
    std::vector<std::string> reinstallable_product_ids();
    bool reinstallable_product_fresh(std::string_view store_product_id);

private:
    Backend &backend_;
    Installer &installer_;
    std::string origin_;
    std::string bearer_;
    std::string job_id_;
    std::string package_id_;
    std::string content_id_;
    std::vector<ProductSelection> selections_;
    State state_ = State::idle;
    bool in_flight_ = false;
    // Only a lost helper reply may be reconciled from later exact native
    // status. A received reply with a different content ID must stay gated.
    bool awaiting_lost_reply_reconciliation_ = false;
    struct CompletedBase {
        std::string product_id;
        std::string title_id;
        std::string platform;
        bool absent = false;
        std::chrono::steady_clock::time_point checked_at{};
    };
    std::vector<CompletedBase> completed_base_;
    std::size_t probe_cursor_ = 0;
    std::chrono::steady_clock::time_point next_probe_at_{};
    std::string active_store_product_id_;
    std::string active_title_id_;
    std::string active_platform_;
    std::string active_kind_;

    void cancel_job_if_valid(std::string_view job_id);
    void observe_helper_status(const HelperStatus &helper);
};

} // namespace kfc::store_broker
