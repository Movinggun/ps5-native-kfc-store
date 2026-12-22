# Store Search loopback mailbox

Worker-side Mono `EvalScript` caused SceShellUI to restart during the first
console probe. It must stay disabled. Typed Search is delivered to the original
Store JS executor through a bounded native loopback mailbox instead.

The fixed Search button action emits `kfcsearch1` with a per-Store base nonce
and increasing press sequence. The native press channel exposes that sequence
through `take_recent(&press_sequence)`. Native and Store JS independently call
the same derivation: preserve the first 24 hex digits of the base nonce and
XOR its final eight hex digits with the press sequence. C++ uses
`store_search_request_nonce(base_nonce, press_sequence)`; the JS mailbox
client calls `start(press_sequence)`. Each press has a different request URL,
so a prior response cannot satisfy a later press.

Native opens the PS5 text IME only after the fixed Search action is accepted.
After the user accepts text, `StoreNativeSearch::take_mailbox_query()` moves
the validated query into `StoreSearchMailbox::publish()`, which clears the
caller's string. Only then does `StoreSearchLoopbackListener::start()` bind
`127.0.0.1:19180`. The native worker calls `poll_once()` until the one JSON
response is served, the request limit is reached, or two minutes elapse. The
listener closes and scrubs its pending query in all terminal paths. It never
listens on a network interface, and no query is logged or saved to disk.

The response is a one-shot JSON envelope:
`{"v":1,"nonce":"<32 lowercase hex>","seq":1,"query":"..."}`. The
listener accepts only an exact path and loopback Host, serves CORS and
`Cache-Control: no-store`, and limits the request to 2048 bytes and eight
connections. The Store JS client polls only after the Search button action,
with credentials omitted. It validates nonce, sequence, and bounded query,
clears the parsed query field, then calls
`__kfcStoreUtilityAdapterV1.submitSearchQuery()` on the Store JS thread.

The client emits fixed-width numeric `kfcsm1` status only. It contains no
query, URL, credential, or nonce and cannot authorize an action. The optional
`StoreSearchMailboxStatusChannel` parses that telemetry from the pinned Store
executor.

Host checks: `run-store-search-mailbox-host.sh`,
`run-store-search-loopback-host.sh`,
`run-store-search-mailbox-status-host.sh`,
`run-store-native-search-press-host.sh`, and
`node --test tests/search-mailbox-client.test.js tests/search-action-observer.test.js`.

The loopback fetch path still requires on-console validation. If the Store
WebView blocks loopback HTTP or CORS, Search must show a visible failure and
remain gated; no worker `EvalScript` fallback is allowed.
