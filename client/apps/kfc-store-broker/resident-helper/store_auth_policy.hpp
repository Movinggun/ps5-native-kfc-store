#pragma once

namespace kfc::store_broker::resident {

enum class AuthCheck { authenticated, transient_failure, denied };
enum class PermissionCheck { allowed, denied, malformed };

// Only a conclusive denial revokes a saved pairing. Transport errors and
// server failures keep it on disk for a later fresh authentication attempt.
inline AuthCheck classify_auth_reply(bool reached, int status,
                                     PermissionCheck permissions) noexcept {
    if (!reached) return AuthCheck::transient_failure;
    if (status == 401 || status == 403) return AuthCheck::denied;
    if (status != 200) return AuthCheck::transient_failure;
    if (permissions == PermissionCheck::malformed)
        return AuthCheck::transient_failure;
    return permissions == PermissionCheck::allowed ?
        AuthCheck::authenticated : AuthCheck::denied;
}

enum class PairingRestore { restored, retry, unavailable };

inline PairingRestore pairing_restore_result(AuthCheck auth,
                                            bool broker_bound) noexcept {
    if (auth == AuthCheck::transient_failure) return PairingRestore::retry;
    return auth == AuthCheck::authenticated && broker_bound ?
        PairingRestore::restored : PairingRestore::unavailable;
}

inline const char *pairing_retry_reason(
    bool console_identity_present) noexcept {
    return console_identity_present ? "console_unavailable" :
                                      "pairing_unavailable";
}

} // namespace kfc::store_broker::resident
