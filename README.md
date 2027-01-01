# PS5 Native KFC Store

An open source preview that fills the original PlayStation Store interface
with a catalog served from your own PC or NAS. The repository has two parts:
the [standalone backend](backend/README.md) and the
[PS5 client source](client/README.md). The backend also has a browser editor
for Store tabs and shelves. Published editor changes use the original Store's
five tab slots and 35 section views, retaining its native layout.

**Source and documentation only. No games, PKGs, standalone game artwork, or
console firmware are included or distributed. Supply only content you are
authorized to use.** The screenshots below are captures of the interface and
contain illustrative cover art; they are not media supplied for hosting.

This is a **v0.2.0 preview**. On one PS5 running firmware **13.20**, a fresh
backend setup scanned 46 packages in 30 games without a manual catalog. The
matching release ELF accepted the backend address through the PS5 keyboard
without a separate OnionHEN load. Store artwork, configured tabs, Search, and
navigation worked, and a 1.03 GB PS5 base game reached Installed. Two queued
base game installs had completed on an earlier public build. The compatibility
work and newer development runtime have separate validation described below.

On a PS5 Pro running **13.60**, the compatibility fixes restored populated
tabs and artwork after scrolling/navigation. A native low-space rejection
displayed Retry; changing the installation destination and retrying in the same
session was accepted into Downloads and began transferring. Completion was not
checked for that run, and **14.00 remains unverified**. See the
[13.60 validation notes](client/FIRMWARE-13.60.md), including the distinction
between the console-tested diagnostic build and the cleaned release code.

The newer **shared runtime family development ELF** was tested on PS5
firmwares **10.20, 13.20, and 14.42**. The same ELF showed the configured
layout, Search, Cart and Back, and game details on one console running each
firmware. A download was observed on 14.42; the exact ELF did not receive a
new Install and queue test on all three. See the
[firmware validation matrix](client/FIRMWARE_COMPATIBILITY.md) for the precise
evidence and limits. The latest published release remains the v0.2.0 preview
until a matching new ELF and backend package are published.

In one timed firmware 13.20 run with ShellUI already settled, the fast-start
client reached **Hook armed** about 2.3 seconds after ELF execution began and
**Catalog ready** about 6.7 seconds after it began. A newly started ShellUI
keeps a longer safety wait before injection. **Store script received catalog**
appears after the original Store runs a fresh script, so its timing depends on
when you open the Store. It confirms script setup, not visible rendering.
These measurements are from one console, not a startup-time guarantee.

[YouTube demo](https://www.youtube.com/watch?v=fvehGI8kflM)

![Latest tab in the original PlayStation Store](backend/docs/screenshots/latest.png)

![PS5 games in the original PlayStation Store](backend/docs/screenshots/ps5-games.png)

![Visual editor for the self-hosted Store layout](backend/docs/screenshots/admin-layout.png)

![Visual editor preview of the PS5 games shelf](backend/docs/screenshots/admin-ps5-games.png)

## What it does

- Shows a self-hosted game catalog in the original PlayStation Store interface.
- Lets an administrator rename, reorder, show, or hide compatible tabs and
  shelves, and choose which games appear in the original Store views.
- Creates a console ID automatically, with optional group permissions and a
  default 10 Mb/s download speed limit that an administrator can change.
- Serves signed package downloads and reports install and queue status to the
  native client.
- Finds PS4 and PS5 PKGs in folders you configure, reads their embedded
  metadata and artwork, and groups base games, updates, and add-ons.
- Lets an administrator rescan folders and correct a package's name, type, or
  game grouping when its metadata needs adjustment.
- Supports optional, operator-supplied game notes and cover or hero art in a
  configurable metadata folder, plus game title and visibility edits.
- Saves layout drafts separately from the published Store and keeps revision
  history for restoring earlier layouts.
- Provides browser controls for console approval, download speeds, permissions,
  and groups.

## Get started

1. Download the matching backend archive and `NativeStore.elf` from the
   [latest release](https://github.com/Movinggun/ps5-native-kfc-store/releases),
   then extract the backend archive on a PC or server your PS5 can reach.
   Choose the ZIP on Windows or the tar.gz on Linux. Linux needs
   [Node.js 22.13 or newer](https://nodejs.org/) installed first.
2. On Windows, double-click **`start-store.cmd`**. On Linux, open a terminal in
   the extracted folder and run **`node start.js`**. On Windows, the launcher
   downloads a verified local Node.js runtime if needed; no administrator
   rights are needed. The launcher also installs missing server dependencies.
   Keep its window open while using the Store.
3. On Windows, complete the setup page that opens in your browser. On Linux,
   open the one-time setup link printed in the terminal. Create an admin
   password, select your PKG folders, and choose the LAN address for the PS5.
   The backend detects your packages and builds the catalog automatically.
   The setup page uses a temporary port; use the PS5 server address shown
   after setup, usually port 4178, when the console asks for it.
4. Start your jailbreak and ELF loader on a fresh PS5 boot, with the original
   PlayStation Store closed. Load the matching **`NativeStore.elf`**. The PS5
   keyboard asks for the backend IP and port shown by setup. Enter it once;
   the ELF saves it for later boots. Wait for **Catalog ready** before opening
   the original PlayStation Store. **Store script received catalog** confirms
   script setup; check the Store itself for the tabs, shelves, and artwork.
   A separate OnionHEN load was not needed in the tested firmware 13.20 setup.

![First-run backend setup page with empty example fields](backend/docs/screenshots/first-run-setup.png)

To change servers later, close the Store and send `NativeStore.elf` again on
the same boot. The PS5 keyboard opens to set a new address; reboot and load the
ELF once to use it. The [client guide](client/README.md#quick-start) explains
the console messages and what to do if the Store stays blank.

The [backend guide](backend/README.md) explains folder scanning,
configuration, console access, and administrator controls. The
[client guide](client/README.md) explains the ELF build and PS5 setup.

## Check the full setup

1. In **Administration → Overview**, check that the package folder is readable,
   the PS5 server address responds, and the package count is greater than zero.
2. On the PS5, wait for **Hook armed** and **Catalog ready**, then open the
   original PlayStation Store. **Store script received catalog** should appear.
3. Check that covers and shelves load, Browse lists your games, Search opens
   the keyboard, and the controller moves between cards normally.
4. To verify downloads and installation, choose one small, compatible game
   you are authorized to use, press **Install** once, and check that its page
   eventually shows **Installed**. The Store should remain responsive.

If the package count is zero, check the selected folders and the scan status
in Overview. If the console stays on the ordinary blank Store, close Store
completely and reopen it after **Catalog ready**. The [client guide](client/README.md#ps5-notifications)
explains each notification.

For an unsupported Store bundle, the separate
[optional diagnostic](client/apps/store-rnps-probe/README.md) can capture a
private bundle sample without changing the Store.

## Source, license, and credits

The project source is released under [GPL-3.0](LICENSE). The backend uses
Node.js and [sharp](https://sharp.pixelplumbing.com/); its administrator page
uses [React](https://react.dev/), [Lucide](https://lucide.dev/),
[TypeScript](https://www.typescriptlang.org/), and [Vite](https://vite.dev/).
The companion client is built with the
[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk),
[OnionHEN](https://github.com/aydencharles/onionHEN),
[Jansson](https://github.com/akheron/jansson),
[libsodium](https://github.com/jedisct1/libsodium), and
[cJSON](https://github.com/DaveGamble/cJSON). These dependencies and their
licenses are described in the [backend notices](backend/NOTICE.md) and
[client documentation](client/README.md). No games, PKGs, or firmware are
part of this source repository.
