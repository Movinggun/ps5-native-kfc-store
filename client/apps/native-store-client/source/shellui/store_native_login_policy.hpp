#pragma once

#include "store_native_login.hpp"
#include "store_native_login_press.hpp"
#include "store_resident_client.hpp"

namespace homebrew_tab {

inline bool store_account_action_is_form_continuation(
    StoreAccountAction action) {
  return action == StoreAccountAction::sign_in_password ||
         action == StoreAccountAction::sign_in_submit ||
         action == StoreAccountAction::register_password ||
         action == StoreAccountAction::register_confirm ||
         action == StoreAccountAction::register_submit;
}

// Sign out revokes a saved pairing and requires a fresh helper reply. Opening
// an IME or submitting credentials is nonce-bound to the Store form; the
// account server and pairing adopter validate the result later. Avoid a
// blocking helper round trip on every field press.
inline bool store_account_action_requires_live_account(
    StoreAccountAction action) {
  return action == StoreAccountAction::sign_out;
}

// A verified Store Sign in or Create account press may recover from a missing
// helper account reply. This does not claim the console is signed out and does
// not authorize installs. Sign out must still have a confirmed signed-in reply.
inline bool store_account_action_allowed(StoreAccountAction action,
                                         const StoreResidentAccount &account,
                                         StoreLoginState local_state) {
  if (account.result == StoreResidentResult::ready) {
    // A console identity is provisioned in the Admin UI. It must never fall
    // through to the old username/password keyboard flow, even if a stale
    // Store view still contains those links.
    // Console-ID access is administered remotely. A stale native Sign out
    // route must not revoke the helper's identity on this console.
    if (!account.console_id.empty())
      return false;
    if (action == StoreAccountAction::sign_out)
      return account.state == StoreAccountState::signed_in;
    return account.state != StoreAccountState::signed_in;
  }
  // An unavailable helper reply cannot confirm whether an older local sign-in
  // remains valid. A nonce-verified recovery press may open the keyboard, but
  // Sign out and installation remain unavailable until account status returns.
  (void)local_state;
  return action != StoreAccountAction::sign_out;
}

} // namespace homebrew_tab
