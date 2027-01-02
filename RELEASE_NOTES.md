# v0.3.0 preview

This preview pairs the updated self-hosted backend with a newer `NativeStore.elf`. Download both from this release. The backend scans folders for package metadata and artwork, serves the catalog and download queue, and provides an admin page for console access and Store layout editing. No games, PKGs, or console firmware are included.

## Changes since v0.2.0

- Updated admin pages for source folders, catalog editing, Store layout previews, consoles, and downloads.
- Faster Store navigation and install feedback, plus download speed on the PS5 progress page and admin queue.
- Automatic discovery of new package folders, artwork recovery, and catalog updates while unrelated downloads run.
- First-run server address entry and save fixes for newer firmware.

## Firmware checks and known issue

| PS5 firmware | What has been checked |
| --- | --- |
| 14.42 | This ELF opened the first-run server address keyboard, saved the address, and displayed the Store. Latest, Browse, Search, Cart/Back, and a game detail worked on one console. Install was not pressed in that run. |
| 14.23 | A tester reported that this ELF opened the Store and installed a game. **Search can return CE-118307-0, “Content unavailable,” and leave the Store unusable until a console restart.** Search, Cart, and queue are not validated on this firmware. |
| 10.20 and 13.20 | Layout, Search, Cart, and game details worked with earlier development ELFs. This exact release ELF has not been checked on those firmwares. |
| 13.60 and others | Not validated with this release ELF. |

These are reports from individual consoles, not a guarantee for every Store bundle or jailbreak. See the [firmware notes](client/FIRMWARE_COMPATIBILITY.md) for the build-specific results. If you are on 14.23, avoid Search in this preview until its route failure is fixed.

## Setup

1. Extract `native-store-public-v0.3.0.zip` on Windows or `native-store-public-v0.3.0.tar.gz` on Linux or macOS. Run `start-store.cmd` on Windows, or install Node.js 22.13 or newer and run `node start.js` in the extracted backend folder.
2. Open the setup page shown by the backend, choose an admin password, select folders containing your authorized packages, and note the LAN server address.
3. On a fresh PS5 boot, start your jailbreak and ELF loader, keep the original Store closed, and load this release's `NativeStore.elf`. On first use, enter the server address, including its port, in the PS5 keyboard. Approve the console in the admin page if needed. Open the original Store after **Catalog ready** appears.

Use the matching backend and ELF assets from this release. The `.sha256` files let you verify the downloads. The [setup guide](README.md#get-started) and [client guide](client/README.md) cover configuration and diagnostics. If you change the saved server address, restart the PS5 before loading the ELF again.

Source is available in this repository under [GPL-3.0](LICENSE); the release includes the client license and dependency notices. Supply only content you are authorized to host.
