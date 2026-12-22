# v0.1.3 preview

This preview contains the standalone backend source in `backend/`, the native
PlayStation Store ELF source in `client/`, and a separately downloadable
`NativeStore.elf` asset. The ELF is unchanged from v0.1.1; this release expands
the self-hosted backend's native Store editing and catalog features.

Point the backend at one or more PKG folders. It now scans them automatically,
reads embedded PS4/PS5 metadata and artwork, and groups base games, updates,
and add-ons. New or changed files appear after they finish copying and settle.
The admin page shows scan status, allows rescanning, and permits package name,
type, and game grouping corrections that survive later scans. It also manages
console approvals, speed limits, permissions, and groups. The saved
catalog remains available if a package folder is temporarily unavailable.
Ready games can now appear while another PKG is still copying or one configured
folder is unavailable. Optional local metadata files add game descriptions,
genres, and operator-supplied cover or hero art. The admin page can edit game
details and visibility without changing the discovered package identity.
The native layout editor now saves a draft separately from the published Store,
previews and publishes it, and keeps revision history for rollback. The
package transfer worker also preserves the first job's completion when a
second install is queued during a download.
Published editor layouts are compiled into the original PlayStation Store's
five tabs and 35 section views. The client keeps that native composition when
the server sends a layout-2 response; synthetic v2 panel geometry is disabled.
The self-hosted artwork adapter now uses the configured server origin. The
Store startup waits briefly for an in-flight catalog; allow about 20–30
seconds after loading the ELF before opening the Store for the first time.
The README includes Latest and PS5 games screenshots.

The console-ID-only backend currently returns an empty saved-products list;
the native pairing token does not permit unverified saved-item writes. The
private KFC deployment's curated official-art and campaign image renderer is
not included; use your own sidecar cover and hero art instead. Published
layouts must fit the original Store's existing native views.

**No games, PKGs, game media, or console firmware are included or distributed.**
You must host content you are authorized to use.

The original Store overlay has been observed on PS5 firmware 13.20. This exact
public ELF and standalone backend pairing passed host checks, but has not yet
been live-tested together on a console. Other firmware versions are unverified.

Follow the [Quick Start](https://github.com/Movinggun/ps5-native-kfc-store#get-started) to configure the backend and
`/data/kfcstore/server-origin.txt` on the PS5. The admin editor supports tabs,
shelves, package discovery, and console access. The `NativeStore.elf.sha256` asset verifies the ELF
download; license and third-party notices are included as separate assets.

`NativeStore.elf` SHA-256:
`4d1a60e9c890f9472a4d03b4bdd860fd0e27211b62ffb58633ecc31ae1d1fd67`

Verified Git blob for the release asset:
`ef1a2a0ee2433f1ee2c3bbb7076d926034b1820d`
