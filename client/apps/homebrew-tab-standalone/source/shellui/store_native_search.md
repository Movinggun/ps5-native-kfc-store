# Native Store Search integration

`full-overlay.js` already implements `matchProducts()` and a full-screen
result category in `submitSearchQuery()`. `utility-adapter.js` exposes
`__kfcStoreUtilityAdapterV1.submitSearchQuery(query)` and opens its result
view. The native bridge only has to obtain text and invoke that method in
the original Store executor; the KFC native app is not involved.

The isolated `StoreNativeSearch` class accepts a genuine Search press for the
exact `elysion (NPXS40047) [instance UUID]` executor. A native worker opens
`NativeStoreLoginPrompt` with `Ps5StoreImePlatform` in ordinary text mode,
polls it, and takes the accepted text. The name reflects a shared masked
password prompt implementation, but Search always passes `password=false`.
It rejects control characters, invalid UTF-8, and overlong input. A Store
thread callback consumes the pending text and evaluates the returned ASCII
script through the already verified `EvalScript` method. The script contains
only percent-encoded UTF-8 and calls the utility adapter; it is never logged.
The coordinator rejects a different Store executor instance and clears the
query after it produces the script.

The Search icon now routes to the Store's local Search utility view. That
view shows the fixed `KFC_STORE_SEARCH_ENTRY` action only when native sets
`__kfcStoreNativeSearchArmedV1 === true`. The marker link is
`EMS_VIEW:4b464353-4541-8000-8004-4b4643534541`. A harmless local
fallback view exists if a native action wrapper misses it. The separate
`search-action-observer.js` captures #524 through the BGS adapter, swallows
only this marker, and emits
`kfcsearch1|<nonce32>|4b464355-544c-8000-8001-4b464355544c|<seq8>`.
`StoreNativeSearchPressChannel` validates the exact 89-character UTF-16
message, nonce, fixed source view, strictly increasing sequence, and ten
second freshness before the worker may open the PS5 IME. The marker carries
no query. The Search and sign-in action observers chain around #524 in a host
test; on-console action delivery remains unverified.

The `PUI.Application.Update` hook in `main.cpp` runs on a managed ShellUI UI
thread, but currently installs only when Home auto-reload is opted in before
Home's script evaluates. It is normally absent by the time Store runs, and
there is no proof that it is the Store JavaScript executor thread. It is
therefore not an established `EvalScript` continuation. Do not invoke the
typed-query script there just because it is a UI thread.

`store_search_eval_probe.hpp` supplies one fixed, harmless worker-side
`EvalScript` probe. It checks exact Store executor identity and requires an
explicit opt-in plus a pinned executor. It calls `mono_thread_attach`, then
evaluates a fixed script that only emits `kfcseval1|ok` through ConsoleLog
when the Store overlay globals are present. No query, credential, URL, or
catalog mutation enters the probe. The return enum records only invocation
status; the fixed ConsoleLog marker is needed to confirm JS execution.
Host tests do not prove cross-thread safety. To wire it for a one-shot console
diagnostic, pin the exact Store `executor` in `run_script_hook` with
`g_mono.gchandle_new(executor, 1)` under a separate opt-in, and hold the GC
handle until the worker calls `probe_store_search_worker_eval(g_mono,
g_mono.gchandle_get_target(handle), g_eval, exact_name, true, true)`. Release
the handle after the call. Never log the executor, exception, script, or
query; report only the enum and whether `kfcseval1|ok` was seen. Do not arm
the live Search entry or deliver a typed query until this path is verified on
console. If the probe fails, the Store continues to show the working browse
categories and a visible Search setup-unavailable message.

Host check: `bash apps/homebrew-tab-standalone/tests/run-store-native-search-host.sh`.
Also run `run-store-native-search-press-host.sh` and
`run-store-search-eval-probe-host.sh` from the same tests directory.
