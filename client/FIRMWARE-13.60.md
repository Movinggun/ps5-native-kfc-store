# Store compatibility on firmware 13.60

Tested on one PS5 Pro running 13.60 with the existing jailbreak and a local
backend. Firmware 14.00 is not validated. The original 13.20 behavior has not
been retested on hardware by this contributor.

## Fixes and evidence

- **Blank tabs after Catalog ready:** the Store loader rejected a missing
  `storeExperience` cache entry, leaving an `{id, views: []}` placeholder.
  Recover only that exact missing-cache error using the validated local
  experience. Existing populated caches and unrelated errors retain their
  original behavior. A failed replacement restores the original cache.
- **Blank artwork after scrolling or returning to a tab:** recycled native
  tiles could retain loading flags and receive no media. Resolve their exact
  synthetic product ID from their props, supply missing `media.uri` and
  `pixelDensity: 2`, and clear the loading flags. Preserve existing media and
  handlers. Artwork remained populated after scrolling past the first 30
  items, back again, and switching tabs during console testing.
- **Identical default shelves:** define selections for all 35 automatic
  sections, including platform, base game, update and add-on filters. Backend
  preview and native selections share tested behavior; custom overrides remain.
- **Lost install rejection:** the Store connection waited 10 seconds while
  the downstream installer allowed 120 seconds. Give only the install request
  socket a 240-second wait and keep normal status waits short. A definitive
  rejection now reaches the existing Retry path instead of becoming uncertain.
- **Install feedback:** stay on the game page and show Added to Downloads
  after native acceptance. Show native error codes, with a storage explanation
  for `0x80B21104`. The upstream merge retains its rate-aware progress text and
  confirmation views, without restoring automatic navigation after acceptance.
- **Foreground startup:** the original PR added bounded retries for transient
  scene-sampler initialization failures. Upstream has since replaced that
  sampler with its shared runtime and broker-aware lifecycle; the merge keeps
  the current upstream lifecycle rather than reintroducing the old sampler.

The final diagnostic payload reported a confirmed space rejection, Retry
enabled, no pending submission, and no queue freeze. After changing the PS5
installation destination and pressing Retry, the same payload session reported
native acceptance and active transfer (956301312 bytes at capture). The user
confirmed the expected game-page and Downloads behavior. Final installation
completion was not checked for this run.

The PR removes exploratory function capture, hydration scans, callback tracing,
and progress-text probes. Tile repair is enabled in normal builds rather than
depending on the diagnostic logger. The cleaned implementation is covered by
release-mode regression tests but has not yet been loaded on the console.

## Upstream conflict resolution

Merged upstream `c7e6df8` into this branch. The upstream shared firmware runtime,
KFCHen broker integration, queue behavior and download-rate support are retained.
The resident status reader accepts both the earlier optional `productId` field
and upstream's `activeStoreProductId`, while preserving the native failure code.
The Windows builder now reads the feature switches from the canonical public
build script so the two profiles cannot silently drift.

The obsolete startup-trace and skip-pad build switches are no longer exposed.
Opt-in bounded Store diagnostics remain available through
`HOMEBREW_TAB_STORE_DIAGNOSTICS` (or `--diagnostics` in the Windows builder).

Merge validation:

- JavaScript/backend regression suites: 126 passed, one skipped.
- Resident status compatibility, install-reply and diagnostic-log host tests passed.
- Normal and diagnostic Windows ELF builds and public artifact checks passed.
- Three legacy upstream assertions in `test_bgs_generic_shape.js` and
  `test_store_status_original_log.js` fail identically on unmodified upstream
  `c7e6df8`; they are not new merge regressions.
- The merged runtime has not been retested on a physical console. The hardware
  results above describe the earlier 13.60 payload, not this merged revision.

## Reproduce

1. Build the matching backend/client; use the existing documented setup and
   console startup procedure. No firmware or authentication changes are needed.
2. Open Store after Catalog ready. Check category selections, scroll beyond
   30 items, scroll back, switch tabs, and reopen Store. Check artwork throughout.
3. Submit once to a destination with insufficient space. Expect the storage
   message and Retry install after the native rejection.
4. Free space or change the destination, then press Retry once without
   rebooting. Expect Added to Downloads on the same game page and the native
   Downloads entry. Confirm eventual completion separately.

An uncertain response still does not authorize another submission: a missing
reply is not proof that the native installer rejected the request. Existing
installed-title restrictions, signed-in/foreground checks and request
authorization are unchanged.
