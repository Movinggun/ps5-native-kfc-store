#include "broker.hpp"
#include "secret.hpp"

#include "../../kfc-shop/native/src/server_origin.hpp"
extern "C" {
#include "../../kfc-shop/native/http-installer-helper/url_policy.h"
}

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

namespace kfc::store_broker {
namespace {

bool lowercase_hex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

bool package_id_valid(std::string_view id) {
    return id.size() == 24 &&
        std::all_of(id.begin(), id.end(), lowercase_hex);
}

bool store_product_id_valid(std::string_view id) {
    constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
    if (id.size() != prefix.size() + 16 || !id.starts_with(prefix))
        return false;
    return std::all_of(id.begin() + prefix.size(), id.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
    });
}

bool uuid_valid(std::string_view id) {
    if (id.size() != 36) return false;
    for (std::size_t i = 0; i < id.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (id[i] != '-') return false;
        } else if (!lowercase_hex(id[i])) {
            return false;
        }
    }
    return true;
}

bool bearer_valid(std::string_view bearer) {
    if (bearer.size() < 20 || bearer.size() > 256) return false;
    return std::all_of(bearer.begin(), bearer.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
               (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

bool package_valid(const PackageInfo &pkg, std::string_view requested) {
    if (pkg.id != requested || pkg.name.empty() || pkg.name.size() > 160 ||
        pkg.content_id.size() >= 48) return false;
    for (unsigned char c : pkg.name)
        if (c < 0x20 || c == 0x7f) return false;
    for (unsigned char c : pkg.content_id)
        if (c < 0x21 || c >= 0x7f) return false;
    return true;
}

bool base_identity_valid(const PackageInfo &pkg) {
    if (pkg.kind != "base" || pkg.title_id.size() != 9 ||
        (pkg.platform != "PS5" && pkg.platform != "PS4")) return false;
    const std::string_view prefix = pkg.platform == "PS5" ? "PPSA" : "CUSA";
    if (!std::string_view(pkg.title_id).starts_with(prefix) ||
        !std::all_of(pkg.title_id.begin() + 4, pkg.title_id.end(),
                     [](char c) { return c >= '0' && c <= '9'; })) return false;
    // The catalog title and exact package content ID must agree before a
    // later absence probe can influence the same-product admission gate.
    return pkg.content_id.size() > 16 && pkg.content_id[6] == '-' &&
           pkg.content_id[16] == '_' &&
           std::string_view(pkg.content_id).substr(7, 9) == pkg.title_id;
}

bool expires_at_valid(std::string_view date) {
    // The current backend uses Date.toISOString() (UTC milliseconds). Do not
    // compare with the console clock; the backend verifies expiry at download.
    if (date.size() != 24 || date[4] != '-' || date[7] != '-' ||
        date[10] != 'T' || date[13] != ':' || date[16] != ':' ||
        date[19] != '.' || date[23] != 'Z') return false;
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16 ||
            i == 19 || i == 23) continue;
        if (date[i] < '0' || date[i] > '9') return false;
    }
    return true;
}

bool filename_valid(std::string_view name) {
    if (name.empty() || name.size() > 255 || name == "." || name == ".." ||
        name.size() < 5 || name[name.size() - 4] != '.' ||
        (name[name.size() - 3] != 'p' && name[name.size() - 3] != 'P') ||
        (name[name.size() - 2] != 'k' && name[name.size() - 2] != 'K') ||
        (name[name.size() - 1] != 'g' && name[name.size() - 1] != 'G'))
        return false;
    for (unsigned char c : name)
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\') return false;
    return true;
}

bool ticket_valid(const TicketReply &reply, std::string_view origin,
                  std::string_view requested) {
    if (reply.http_status != 200 || reply.mode != "http_ticket" ||
        reply.package_id != requested || !uuid_valid(reply.job_id) ||
        !expires_at_valid(reply.expires_at) ||
        !filename_valid(reply.filename) ||
        reply.url.empty() || reply.url.size() > 2048 ||
        reply.url.find('\0') != std::string::npos ||
        kfc::resolve_origin_url(origin, reply.url) != reply.url ||
        !kfc_allowed_ticket_url(reply.url.c_str())) return false;
    const std::string prefix = std::string(origin) + "/api/packages/" +
                               std::string(requested) + "/tickets/";
    return reply.url.starts_with(prefix);
}

bool fully_playable(const HelperStatus &helper) {
    // PlayGo may report "playable" before transfer or local copy finishes.
    return helper.phase == "playable" && helper.total_bytes > 0 &&
           helper.downloaded_bytes >= helper.total_bytes &&
           helper.promote_progress >= 100 && helper.error_code == 0 &&
           (!helper.copy_only || helper.local_copy_percent >= 100);
}

} // namespace

Broker::~Broker() { clear_session(); }

bool Broker::bind_session(std::string_view selected_origin,
                          std::string_view saved_session_origin,
                          std::string_view bearer) {
    if (in_flight_) return false;
    clear_session();
    const std::string normalized = kfc::normalize_store_origin(selected_origin);
    if (normalized.empty() ||
        !kfc::session_belongs_to_origin(2, saved_session_origin, normalized) ||
        !bearer_valid(bearer)) return false;
    origin_ = normalized;
    bearer_ = bearer;
    return true;
}

void Broker::clear_session() {
    secure_clear(bearer_);
    origin_.clear();
    selections_.clear();
    completed_base_.clear();
    probe_cursor_ = 0;
    next_probe_at_ = {};
    active_store_product_id_.clear();
    active_title_id_.clear();
    active_platform_.clear();
    active_kind_.clear();
    if (!in_flight_) {
        job_id_.clear();
        package_id_.clear();
        content_id_.clear();
        state_ = State::idle;
        awaiting_lost_reply_reconciliation_ = false;
    }
}

bool Broker::refresh_store_projection(std::string &store_safe_json) {
    store_safe_json.clear();
    selections_.clear();
    if (origin_.empty() || bearer_.empty()) return false;
    ProjectionReply reply = backend_.store_projection(origin_, bearer_);
    if (reply.http_status == 401 || reply.http_status == 403) {
        clear_session();
        return false;
    }
    if (reply.http_status != 200 || !reply.projection.valid ||
        reply.projection.store_safe_json.empty() ||
        reply.projection.selections.empty()) return false;
    for (const ProductSelection &selection : reply.projection.selections)
        if (!store_product_id_valid(selection.store_product_id) ||
            !package_id_valid(selection.package_id)) return false;
    selections_ = std::move(reply.projection.selections);
    store_safe_json = std::move(reply.projection.store_safe_json);
    return true;
}

InstallResult Broker::install_product(std::string_view store_product_id) {
    if (!store_product_id_valid(store_product_id))
        return {State::invalid_id, {}};
    if (origin_.empty() || bearer_.empty())
        return {State::not_signed_in, {}};
    const auto found = std::find_if(selections_.begin(), selections_.end(),
        [store_product_id](const ProductSelection &selection) {
            return selection.store_product_id == store_product_id;
        });
    if (found == selections_.end())
        return {State::package_unavailable, {}};
    // A completed base title can be submitted again on this boot only after
    // the console confirms its base files are gone. Recheck here as well as
    // at the UI admission path so a stale status snapshot cannot bypass the
    // native gate.
    const auto completed = std::find_if(completed_base_.begin(),
        completed_base_.end(), [store_product_id](const CompletedBase &item) {
            return item.product_id == store_product_id;
        });
    if (completed != completed_base_.end() &&
        !reinstallable_product_fresh(store_product_id))
        return {State::package_unavailable, {}};
    const std::string package_id = found->package_id;
    const InstallResult result = install(package_id);
    if (result.state == State::accepted || result.state == State::uncertain) {
        active_store_product_id_ = store_product_id;
        completed_base_.erase(std::remove_if(completed_base_.begin(),
            completed_base_.end(), [store_product_id](const CompletedBase &item) {
                return item.product_id == store_product_id;
            }), completed_base_.end());
        if (probe_cursor_ >= completed_base_.size()) probe_cursor_ = 0;
    }
    return result;
}

void Broker::cancel_job_if_valid(std::string_view job_id) {
    if (uuid_valid(job_id) && !origin_.empty() && !bearer_.empty())
        backend_.cancel_job(origin_, bearer_, job_id);
}

InstallResult Broker::install(std::string_view requested) {
    if (!package_id_valid(requested)) return {State::invalid_id, {}};
    if (origin_.empty() || bearer_.empty()) return {State::not_signed_in, {}};
    if (in_flight_) return {State::busy, job_id_};
    awaiting_lost_reply_reconciliation_ = false;
    active_store_product_id_.clear();
    active_title_id_.clear();
    active_platform_.clear();
    active_kind_.clear();

    const PackageLookup found = backend_.find_package(origin_, bearer_, requested);
    if (found.http_status == 401 || found.http_status == 403) {
        clear_session();
        return {State::not_signed_in, {}};
    }
    if (found.http_status != 200 || !package_valid(found.package, requested))
        return {State::package_unavailable, {}};

    TicketReply ticket = backend_.install_v2(origin_, bearer_, requested);
    if (ticket.http_status == 401 || ticket.http_status == 403) {
        secure_clear(ticket.url);
        clear_session();
        return {State::not_signed_in, {}};
    }
    if (!ticket_valid(ticket, origin_, requested)) {
        secure_clear(ticket.url);
        cancel_job_if_valid(ticket.job_id);
        return {State::invalid_ticket, {}};
    }

    const HelperReply helper = installer_.submit(
        ticket.url, found.package.name, found.package.content_id);
    secure_clear(ticket.url);
    if (helper.delivery == HelperDelivery::not_sent) {
        cancel_job_if_valid(ticket.job_id);
        return {State::installer_unavailable, {}};
    }
    if (helper.delivery == HelperDelivery::replied &&
        (!helper.ok || helper.native_result != 0)) {
        cancel_job_if_valid(ticket.job_id);
        return {State::installer_rejected, {}, helper.native_result};
    }

    job_id_ = ticket.job_id;
    package_id_ = requested;
    // The helper reports the ID returned by AppInstUtil, which can differ
    // from the expected catalog ID. Never switch the completion target to an
    // unrelated ID. A submitted request cannot safely be retried or canceled
    // here. Only a lost reply may later be reconciled from native status.
    content_id_ = found.package.content_id;
    if (base_identity_valid(found.package)) {
        active_title_id_ = found.package.title_id;
        active_platform_ = found.package.platform;
        active_kind_ = found.package.kind;
    }
    state_ = helper.delivery == HelperDelivery::replied &&
                     !content_id_.empty() && helper.content_id == content_id_
                 ? State::accepted : State::uncertain;
    awaiting_lost_reply_reconciliation_ =
        helper.delivery == HelperDelivery::response_lost;
    in_flight_ = true;
    return {state_, job_id_};
}

void Broker::observe_helper_status(const HelperStatus &helper) {
    if (!in_flight_ ||
        (state_ != State::accepted && state_ != State::uncertain) ||
        !helper.available ||
        helper.content_id != content_id_ || content_id_.empty())
        return;
    if (state_ == State::uncertain) {
        if (!awaiting_lost_reply_reconciliation_) return;
        // A completed status can be left over from a prior install of the
        // same title. Require a fresh active observation after this KFCQI
        // before any terminal state can resolve its lost reply.
        if (helper.active && helper.error_code == 0 &&
            helper.phase != "error") {
            state_ = State::accepted;
            awaiting_lost_reply_reconciliation_ = false;
        }
        return;
    }
    // Native errors can arrive with an active/nonterminal phase. The exact
    // content-ID match above still gates every terminal decision.
    if (helper.error_code != 0 || helper.phase == "error")
        state_ = State::failed;
    else if (helper.active) return;
    else if ((helper.phase == "completed" &&
              (!helper.copy_only || helper.local_copy_percent >= 100)) ||
             fully_playable(helper))
        state_ = State::completed;
    else if (helper.phase == "canceled" || helper.phase == "cancelled")
        state_ = State::canceled;
    else return;
    in_flight_ = false;
    if (state_ == State::completed &&
        store_product_id_valid(active_store_product_id_) &&
        active_kind_ == "base" && !active_title_id_.empty() &&
        !active_platform_.empty()) {
        if (completed_base_.size() == 32) completed_base_.erase(completed_base_.begin());
        completed_base_.push_back({active_store_product_id_, active_title_id_,
                                   active_platform_});
        // The title that just finished is the most likely next uninstall.
        // Check it on the next idle KFCQS rather than waiting behind older
        // history. Subsequent replies resume the bounded round-robin scan.
        probe_cursor_ = completed_base_.size() - 1;
        next_probe_at_ = {};
    }
}

std::vector<std::string> Broker::reinstallable_product_ids() {
    std::vector<std::string> result;
    if (!session_bound()) return result;
    const auto now = std::chrono::steady_clock::now();
    // KFCQS is polled continuously. Never add title-probe I/O to an active
    // transfer, and inspect at most one prior title per idle status reply.
    if (!in_flight_ && !completed_base_.empty() && now >= next_probe_at_) {
        if (probe_cursor_ >= completed_base_.size()) probe_cursor_ = 0;
        auto &item = completed_base_[probe_cursor_++];
        item.absent = installer_.probe_title(item.title_id, item.platform) ==
                      TitlePresence::not_installed;
        item.checked_at = std::chrono::steady_clock::now();
        next_probe_at_ = item.checked_at + std::chrono::seconds(1);
    }
    // At one probe per idle KFCQS, the 32-entry round trip can take over a
    // minute. Fresh KFCQL and install_product recheck before submission, so
    // this UI cache may safely last longer.
    for (const auto &item : completed_base_)
        if (item.absent && item.checked_at !=
                std::chrono::steady_clock::time_point{} &&
            now - item.checked_at <= std::chrono::seconds(90))
            result.push_back(item.product_id);
    return result;
}

bool Broker::reinstallable_product_fresh(std::string_view store_product_id) {
    if (!session_bound() || in_flight_ ||
        !store_product_id_valid(store_product_id)) return false;
    const auto found = std::find_if(completed_base_.begin(),
        completed_base_.end(), [store_product_id](const CompletedBase &item) {
            return item.product_id == store_product_id;
        });
    if (found == completed_base_.end()) return false;
    found->absent = installer_.probe_title(found->title_id,
                                           found->platform) ==
                    TitlePresence::not_installed;
    found->checked_at = std::chrono::steady_clock::now();
    next_probe_at_ = found->checked_at + std::chrono::seconds(1);
    return found->absent;
}

Status Broker::status() {
    // Logout must not expose the previous account's job to Store JS. Keep
    // watching an acknowledged native install so a later sign-in can proceed.
    if (origin_.empty() || bearer_.empty()) {
        if (in_flight_ && state_ == State::accepted)
            observe_helper_status(installer_.status());
        Status hidden;
        hidden.state = State::not_signed_in;
        return hidden;
    }
    Status out;
    out.state = state_;
    out.job_id = job_id_;
    out.package_id = package_id_;
    out.store_product_id = active_store_product_id_;
    if (job_id_.empty()) return out;
    if (!origin_.empty() && !bearer_.empty())
        out.backend = backend_.job_status(origin_, bearer_, job_id_);
    out.helper = installer_.status();
    out.helper_matches = out.helper.available && !content_id_.empty() &&
                         out.helper.content_id == content_id_;
    observe_helper_status(out.helper);
    out.state = state_;
    return out;
}

} // namespace kfc::store_broker
