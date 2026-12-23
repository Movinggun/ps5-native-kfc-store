# v0.1.5 preview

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

The client now shows console notifications while it checks ShellUI, loads the
hook, waits for the catalog, and applies the layout. **Hook armed** means it is
waiting for a fresh Store script; it does not mean the Store has changed.
**Catalog ready** means the console helper validated the server response.
**Store layout script applied** confirms that the Store script accepted the layout.
In one timed firmware 13.20 run with an already settled ShellUI, the fast-start
client reached **Hook armed** about 2.3 seconds after ELF execution began and
**Catalog ready** about 6.7 seconds after it began. A newly started ShellUI
keeps a longer safety wait. Layout application depends on when the Store runs
a fresh script; these timings are observations from one console.

The public source tree drops unused client files and obsolete backend layout
code. Client setup and build instructions now live together in `client/README.md`;
the client source exporter omits old notes from the C and C++ source folders.

Status notifications distinguish a catalog that is still loading from a layout
that was not applied. If the Store remains blank, close and reopen it once; a
cached Store script may still require a reboot and one fresh ELF load before
opening Store. **Already loaded on this boot** means a second send was a no-op,
not a retry of the Store hook.

The previous public backend and client were exercised together on one PS5
running firmware 13.20: catalog browsing, native search, artwork, two queued
base game installs, and navigation after both installs. On v0.1.5, the PS5
showed the hook, catalog, and layout success notifications, and the Store
artwork and tabs appeared. Failure notifications have not been exercised on a
console. Other firmware versions remain unverified.

Start with the [setup guide](https://github.com/Movinggun/ps5-native-kfc-store#get-started).
The source archive contains the backend and built admin page. The client
source remains in the repository; `NativeStore.elf` and its SHA-256 file are
separate release assets.

Verify `NativeStore.elf` against the `NativeStore.elf.sha256` release asset
before loading it.
