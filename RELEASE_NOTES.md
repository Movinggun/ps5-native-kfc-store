# v0.1.4 preview

This release contains the self-hosted native Store backend source, the PS5
client source in the repository, and a separate `NativeStore.elf` release
asset. **No games, PKGs, game media for hosting, or console firmware are
included or distributed.** Provide only content you are authorized to use.

The backend scans folders you configure for PS4 and PS5 PKGs. It reads their
embedded title and content IDs, versions, package types, and artwork, and
groups base games with updates and add-ons. Titles appear after each copied
file settles. The admin page lets you review and correct the catalog without
entering every game by hand.

The native Store editor starts from the five-tab, 35-section layout captured
from the working Store, including on a fresh server without a cached layout.
Its browser preview uses the active console projection and the actual catalog
artwork. Tabs and shelves can be reordered, renamed, hidden, and populated
with featured or pinned games before publication. The admin page also manages
console approvals, download speeds, and Browse and Download permissions.
The preview uses the stock Store scene captured on firmware 13.20; other
firmware versions may use different scene geometry and are unverified.

Embedded package artwork works without any external lookup. Optional verified
product artwork and locally generated, size-matched Store banners improve
covers and hero sections. Operator supplied PNG, JPEG, and WebP art takes
priority. Set `artworkEnrichment` or `campaignArtwork` to `false` to disable
those optional features.

The client reads its server origin from `/data/kfcstore/server-origin.txt`.
This build restores the Store search box and includes guarded injection
timeouts. Install queue recovery uses a later read-only native status check
only when the exact submitted package is observed; it never resends an
uncertain install request.

The public backend and corrected client have been exercised together on one
PS5 running firmware 13.20: catalog browsing, native search, artwork, two
queued base game installs, and navigation after both installs. Other firmware
versions remain unverified.

Start with the [setup guide](https://github.com/Movinggun/ps5-native-kfc-store#get-started).
The source archive contains the backend and built admin page. The client
source remains in the repository; `NativeStore.elf` and its SHA-256 file are
separate release assets.

`NativeStore.elf` SHA-256:
`b14d48a29811d6c07f1c59ac0d1c48f3f857b576f2d9894c94373a0cf340bdc1`
