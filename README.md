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

This is a **v0.1.5 preview**. The public backend and client were tested
together on one PS5 running firmware **13.20**. Two queued base game installs
completed on the previous build, and Store navigation remained responsive. On
v0.1.5, the hook, catalog, and layout notifications appeared and the Store
artwork and tabs loaded. Other firmware versions remain unverified.

In one timed firmware 13.20 run with ShellUI already settled, the fast-start
client reached **Hook armed** about 2.3 seconds after ELF execution began and
**Catalog ready** about 6.7 seconds after it began. A newly started ShellUI
keeps a longer safety wait before injection. **Store layout script applied**
appears after the original Store runs a fresh script, so its timing also
depends on when you open the Store. These measurements are from one console,
not a startup-time guarantee.

Youtube Demo: https://www.youtube.com/watch?v=fvehGI8kflM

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

1. On a PC or NAS reachable by your jailbroken PS5, install Node.js 22.13 or
   newer. Follow the [backend quick start](backend/README.md#quick-start) to
   set your LAN address, package folders, and admin token. The catalog is
   created automatically from PKG metadata.
2. Start the backend and open its `/admin` page to edit the Store layout.
3. Put the backend's `publicOrigin` on one line in
   `/data/kfcstore/server-origin.txt` on the PS5. Load `NativeStore.elf` from
   a matching release; alternatively build the
   [client source](client/README.md) and load that ELF. The compiled ELF is a
   separate release asset, never part of the backend source archive. Wait for
   the **catalog ready** notification before opening the original PlayStation
   Store. The **hook armed** notification means the payload is waiting; it
   does not mean the Store has loaded your catalog. **Store layout script applied**
   confirms that the Store script received the layout. If the Store stays
   blank, close and reopen it once. If it remains blank, reboot, load the
   payload once before opening Store, and wait for those notifications. Sending
   the ELF again on the same boot does not reinstall the hook.

The [backend guide](backend/README.md) explains folder scanning,
configuration, console access, and administrator controls. The
[client guide](client/README.md) explains the ELF build and PS5 setup.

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
