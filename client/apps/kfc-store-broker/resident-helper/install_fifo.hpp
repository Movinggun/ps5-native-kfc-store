#pragma once

#include "install_action_gate.hpp"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kfc::store_broker::resident {

// Session-local policy only. The resident helper owns this object on one
// serialized worker; neither tickets nor account credentials enter the queue.
// Callers must authenticate the action and verify the current account before
// enqueue(), and must repeat authorization and product mapping before dispatch.
class InstallFifo {
public:
    static constexpr std::size_t max_pending = 8;
    static constexpr std::size_t max_recent = 16;

    enum class Phase {
        queued, submitting, installing, uncertain,
        completed, failed, canceled
    };
    enum class Enqueue {
        accepted, duplicate, already_completed, full,
        reconciling_previous_session, unbound, invalid
    };
    enum class Submission { accepted, rejected, not_sent, response_lost };
    enum class Terminal { completed, failed, canceled };

    struct Item {
        std::string product_id;
        Phase phase = Phase::queued;
    };
    struct Dispatch {
        std::string product_id;
        std::uint64_t epoch = 0;
    };

    // An epoch must change for every new authenticated pairing/session, even
    // if the same console account signs in again. Zero revokes all new work.
    void bind(std::uint64_t epoch) {
        if (epoch == epoch_) return;
        revoke();
        epoch_ = epoch;
    }

    void revoke() {
        epoch_ = 0;
        pending_.clear();
        recent_.clear();
        suspended_ = false;
        // AppInstUtil may already own the request. Keep watching it privately;
        // never expose its status to a later account or start another install.
        if (active_) active_visible_ = false;
    }

    Enqueue enqueue(std::string_view product_id) {
        if (!valid_synthetic_product_id(product_id)) return Enqueue::invalid;
        if (!epoch_) return Enqueue::unbound;
        if (active_ && !active_visible_)
            return Enqueue::reconciling_previous_session;
        if (active_ && active_visible_ && active_->product_id == product_id)
            return Enqueue::duplicate;
        for (const Item &item : pending_)
            if (item.product_id == product_id) return Enqueue::duplicate;
        for (const Item &item : recent_)
            if (item.product_id == product_id && item.phase == Phase::completed)
                return Enqueue::already_completed;
        if (pending_.size() == max_pending) return Enqueue::full;
        recent_.erase(std::remove_if(recent_.begin(), recent_.end(),
            [product_id](const Item &item) { return item.product_id == product_id; }),
            recent_.end());
        pending_.push_back({std::string(product_id), Phase::queued});
        return Enqueue::accepted;
    }

    // Dispatch is deliberately separate from acceptance. A single worker
    // calls this only after replying to the Store's enqueue request.
    std::optional<Dispatch> begin_next() {
        if (!epoch_ || suspended_ || active_ || pending_.empty()) return {};
        active_ = std::move(pending_.front());
        pending_.pop_front();
        active_->phase = Phase::submitting;
        active_visible_ = true;
        active_epoch_ = epoch_;
        expected_content_id_.clear();
        uncertain_lost_reply_ = false;
        return Dispatch{active_->product_id, active_epoch_};
    }

    // Check immediately before native submission, after the authenticated
    // ticket fetch. A late reply for an old scope may only update private
    // observation; it must never authorize a fresh native submission.
    bool can_submit(const Dispatch &dispatch) const {
        return epoch_ != 0 && dispatch.epoch == epoch_ &&
            dispatch.epoch == active_epoch_ && active_visible_ &&
            is_active(dispatch.product_id, Phase::submitting);
    }

    // Use only on the worker's pre-AppInstUtil path, after it proves no
    // helper submission was attempted. This releases an old-scope dispatch
    // canceled during catalog/ticket lookup. Never use after a lost reply.
    bool abandon_before_submit(const Dispatch &dispatch) {
        if (dispatch.epoch != active_epoch_ || active_visible_ ||
            !is_active(dispatch.product_id, Phase::submitting)) return false;
        finish(Phase::failed);
        return true;
    }

    // A transient authorization/catalog read failure leaves the item queued.
    // The caller must recheck access before resuming; 401/403 must revoke().
    bool defer(const Dispatch &dispatch) {
        if (!can_submit(dispatch))
            return false;
        active_->phase = Phase::queued;
        pending_.push_front(std::move(*active_));
        active_.reset();
        active_epoch_ = 0;
        expected_content_id_.clear();
        suspended_ = true;
        return true;
    }

    void resume_after_authorization(std::uint64_t epoch) {
        if (epoch && epoch == epoch_ && !active_) suspended_ = false;
    }

    // The broker provides the catalog content ID and the helper's actual ID.
    // A lost reply or mismatched ID is uncertain, never silently retried.
    bool submission(const Dispatch &dispatch, Submission result,
                    std::string_view expected_id = {},
                    std::string_view actual_id = {}) {
        if (dispatch.epoch != active_epoch_ ||
            !is_active(dispatch.product_id, Phase::submitting)) return false;
        if (result == Submission::not_sent || result == Submission::rejected) {
            finish(Phase::failed);
            return true;
        }
        expected_content_id_ = expected_id;
        uncertain_lost_reply_ = result == Submission::response_lost;
        if (result == Submission::response_lost || expected_id.empty() ||
            actual_id != expected_id) {
            active_->phase = Phase::uncertain;
            return true;
        }
        active_->phase = Phase::installing;
        return true;
    }

    // Only a trusted native status for the exact expected content ID may
    // complete an acknowledged submission. HTTP bytes alone are insufficient.
    bool observe_terminal(std::string_view content_id, Terminal terminal) {
        if (!active_ || active_->phase != Phase::installing ||
            expected_content_id_.empty() || content_id != expected_content_id_)
            return false;
        finish(terminal == Terminal::completed ? Phase::completed :
               terminal == Terminal::failed ? Phase::failed : Phase::canceled);
        return true;
    }

    // An acknowledged ID mismatch can be reconciled read-only after native
    // status AND installed-title probe both confirm the catalog content ID.
    // A response-lost request remains uncertain and needs separate diagnosis.
    bool reconcile_mismatch_completed(std::string_view content_id,
                                      bool native_terminal,
                                      bool title_installed) {
        if (!active_ || active_->phase != Phase::uncertain ||
            uncertain_lost_reply_ || expected_content_id_.empty() ||
            content_id != expected_content_id_ || !native_terminal ||
            !title_installed) return false;
        finish(Phase::completed);
        return true;
    }

    std::optional<Phase> phase(std::string_view product_id) const {
        if (active_ && active_visible_ && active_->product_id == product_id)
            return active_->phase;
        for (const Item &item : pending_)
            if (item.product_id == product_id) return item.phase;
        for (auto it = recent_.rbegin(); it != recent_.rend(); ++it)
            if (it->product_id == product_id) return it->phase;
        return {};
    }

    std::vector<Item> snapshot() const {
        std::vector<Item> result(recent_.begin(), recent_.end());
        if (active_ && active_visible_) result.push_back(*active_);
        result.insert(result.end(), pending_.begin(), pending_.end());
        return result;
    }

    std::size_t pending() const { return pending_.size(); }
    bool has_active() const { return active_.has_value(); }
    bool suspended() const { return suspended_; }

private:
    std::uint64_t epoch_ = 0;
    std::deque<Item> pending_;
    std::deque<Item> recent_;
    std::optional<Item> active_;
    std::uint64_t active_epoch_ = 0;
    std::string expected_content_id_;
    bool active_visible_ = false;
    bool uncertain_lost_reply_ = false;
    bool suspended_ = false;

    bool is_active(std::string_view product_id, Phase phase) const {
        return active_ && active_->product_id == product_id && active_->phase == phase;
    }

    void finish(Phase phase) {
        if (active_visible_) {
            active_->phase = phase;
            if (recent_.size() == max_recent) recent_.pop_front();
            recent_.push_back(std::move(*active_));
        }
        active_.reset();
        active_epoch_ = 0;
        expected_content_id_.clear();
        uncertain_lost_reply_ = false;
    }
};

} // namespace kfc::store_broker::resident
