# v0.3.1 preview

This preview pairs the self-hosted backend with `NativeStore.elf` (SHA-256 `7C1A74AE567E87BE6CDD2973FBD782385F5795DFF8F1C92B7C822FBE2B55FC1D`). Download both from this release. The backend scans folders for package metadata and artwork, serves the catalog and download queue, and provides an admin page for console access and Store layout editing. No games, PKGs, or console firmware are included.

## Changes since v0.3.0

- Shorter landing shelves with **View all** pages for large catalogs; late category pages and game details remain available after Store navigation.
- Shared fallback cover artwork can load when a game has no cover. The backend and client use the same Store layout planner.
- Longer reply wait for a native Install submission, so a delayed console rejection can reach the queue instead of appearing uncertain.
- After an administrator selects a new private backend origin, the helper archives a valid old-origin console identity and pairing in a private console directory before new enrollment.
- Bounded numeric diagnostics for category pages, image roles, cached module scans, and Store setup timing.

## Firmware checks

| PS5 firmware | What has been checked |
| --- | --- |
| 14.42 | This exact ELF opened the Store and its navigation worked on one console. A GT7 Install request was accepted and its download began. Completion and queue behavior were not confirmed in that run. |
| 13.20 | The user reported that this exact ELF worked on one console. The report did not separately document Search, Cart, Install, or queue results. |
| 14.23 | This exact ELF has not been tested. A tester confirmed Search worked with an earlier development ELF containing the Search fix. An older v0.3.0 ELF opened the Store and installed a game, but Search could return CE-118307-0 and require a console restart. Those results do not validate this release ELF on 14.23. |
| 10.20 | This exact ELF has not been retested. Layout, Search, Cart, and game details worked with an earlier shared development ELF; still earlier builds exercised Install and a two-item queue. |
| 13.60 and others | Not validated with this release ELF. |

These are reports from individual consoles, not a guarantee for every Store bundle or jailbreak. See the [firmware notes](client/FIRMWARE_COMPATIBILITY.md) for build-specific results. The 14.23 Search fix has not been confirmed with this exact ELF.

## Setup

1. Extract `native-store-public-v0.3.1.zip` on Windows or `native-store-public-v0.3.1.tar.gz` on Linux or macOS. Run `start-store.cmd` on Windows, or install Node.js 22.13 or newer and run `node start.js` in the extracted backend folder.
2. Open the setup page shown by the backend, choose an admin password, select folders containing your authorized packages, and note the LAN server address.
3. On a fresh PS5 boot, start your jailbreak and ELF loader, keep the original Store closed, and load this release's `NativeStore.elf`. On first use, enter the server address, including its port, in the PS5 keyboard. Approve the console in the admin page if needed. Open the original Store after **Catalog ready** appears.

Use the matching backend and ELF assets from this release. The `.sha256` files let you verify the downloads. The [setup guide](README.md#get-started) and [client guide](client/README.md) cover configuration and diagnostics. If you change the saved server address, restart the PS5 before loading the ELF again.

Source is available in this repository under [GPL-3.0](LICENSE); the release includes the client license and dependency notices. Supply only content you are authorized to host.
