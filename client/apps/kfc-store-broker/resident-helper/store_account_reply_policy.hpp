#pragma once

namespace kfc::store_broker::resident {

struct AccountReplyDecision {
    const char *state;
    bool transient_auth_failure;
};

// An account query must reflect the authentication check made for that query.
// A transport failure does not revoke the saved session, but it must not be
// reported to the Store as an authenticated account.
inline AccountReplyDecision account_reply_decision(
    bool bound, bool authenticated, bool console_identity_present,
    bool device_request_present, bool device_error_present) noexcept {
    if (bound)
        return authenticated ? AccountReplyDecision{"signed_in", false} :
                               AccountReplyDecision{"error", true};
    if (device_error_present) return {"error", false};
    if (console_identity_present || device_request_present)
        return {"pending", false};
    return {"signed_out", false};
}

} // namespace kfc::store_broker::resident
