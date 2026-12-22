# Native sign-in in the original Store

`HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN=ON` is an opt-in ShellUI build. When
the full Store overlay and ConsoleLog bridge arm, a signed-out or pending
detail page shows a distinct **Sign in** button. It navigates to a
product-derived `EMS_CATEGORY` route that displays a native Store sign-in
form without opening the keyboard. The form has a focusable Username button
and a disabled, boxed Password row. Pressing X on Username navigates to a
second product-derived category. Only the second category's exact
`defaultView` request asks the nonce-armed observer to emit a bounded
`kfcsl1` marker. The native worker
checks that marker, the exact Store executor gate, current observer revision,
and helper account state before opening PS5 username and masked-password
dialogs. A separate `kfclc1` numeric report records category requests and
accepted markers without credentials. The worker then opens the PS5 username
keyboard followed by its masked password keyboard. The action route displays
the same form with a distinct view ID, avoiding a blank page if navigation
completes. The former #524 `EMS_VIEW` button was
inert in a console test, so it is not the active trigger. This category route
is a Store action check for a cancellable login prompt; it is not independent
physical-input proof and is never used to authorize installation. A console
trial must check that opening the form alone does not emit a marker and that
X on Username opens the keyboard. This also tests for category prefetch.

Credentials remain in native IME and HTTP code; no username, password, broad
session, scoped token, query, or generated script is written to Store JS or
diagnostic logs. The worker posts to `/api/auth/login`, exchanges the broad
session at `/api/store/pairings`, and revokes it at `/api/auth/logout`. Only
the `kfcs_` scoped token is written to private mode-0600 `pairing.json`.
The helper is stopped only if no install is active, then the pinned helper is
relaunched and must report `signed_in`. A failed adoption removes the
just-written pairing file if it has not been replaced by another process.

The opt-in build creates `/user/data/KfcStoreRuntime/server-origin.txt` with
the exact local NAS origin when missing, so the KFC native app is unnecessary.
It refuses to replace a different existing origin. For this user's local
setup, credentials are sent only to `http://<your-LAN-IP>:4178`; redirects and
other cleartext hosts are denied. HTTPS needs pinned server identity before
external use.

The current build can tighten a legacy mode-0777 runtime directory to 0700
only when it is a real directory owned by root or the current euid. It checks
the exact approved origin and validates an existing private scoped pairing
file before changing permissions. It preserves that file byte for byte; an
unsafe origin, symlink, mode, owner, or pairing leaves the directory unchanged.

The signed-in account state is refreshed from the helper after adoption.
The current Store detail view is generated once; reopen the Store to see its
new account state. The category trigger, PS5 IME focus/masking, network
exchange, and helper restart have not yet been validated on console.
The opt-in ELF is kept in a separate build directory and is pinned by hash
before a console trial. Installation is OFF.

A console trial of a Store `EvalScript` call from the native worker coincided
with ShellUI restarting. `HOMEBREW_TAB_ENABLE_STORE_WORKER_EVAL_UNSAFE` now
defaults to OFF. With it off, worker Mono `EvalScript` calls are absent from
the ELF. The separate `HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION` flag
allows the exact Username action category request to open native PS5 IME. The separate
`HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX` flag lets the real top Search
icon open the native keyboard, then delivers a typed query through a one-shot
listener bound to `127.0.0.1`; Store JavaScript submits it on its own thread
and navigates to results within the Store executor. Both remain opt-in, and
the Search fetch/CORS and results path still need an on-console test. The
worker `EvalScript` flag must stay off until a safe Store-thread handoff is
verified. An unusually early Sign in
press cannot start the helper before the 15-second post-loader delay; retry
the button after the helper starts.

`tests/run-store-native-login-host.sh` covers the native state machine,
credential clearing, exact endpoints, origin selection, scoped pairing file,
helper adoption, guarded legacy directory upgrade, and delayed Store
readiness state. The Login adapter/observer host tests cover exact category
routing, nonce rotation, and one marker per executor. Runtime diagnostics in
`/user/data/KfcStoreProbe/native-login.txt` contain only numeric statuses.
