![KFC Shop night banner](assets/kfc-shop-night.png)

# KFC Shop

KFC Shop brings a library hosted on your PC or NAS into the original PlayStation Store on a jailbroken PS5. The [backend](backend/README.md) scans your packages and serves the catalog; the [client ELF](client/README.md) displays it on the console.

[Watch the demo](https://www.youtube.com/watch?v=fvehGI8kflM) · [Downloads](https://github.com/Movinggun/ps5-native-kfc-store/releases)

No games or PKG files are included. Use content you are allowed to host.

## Firmware support

These reports distinguish the v0.3.1 release ELF (SHA-256 `7C1A74AE567E87BE6CDD2973FBD782385F5795DFF8F1C92B7C822FBE2B55FC1D`) from earlier development builds. Each report is from one console.

| PS5 firmware | Status | What we checked |
| --- | --- | --- |
| 14.42 | Exact v0.3.1 ELF tested | Store and navigation worked; a GT7 Install request was accepted and its download began. Completion and queue were not confirmed. |
| 13.20 | Exact v0.3.1 ELF reported working | The user confirmed it worked; individual Search, Cart, Install, and queue results were not documented for this build. |
| 14.23 | Earlier builds tested | Search worked with a previous ELF containing the Search fix. An older v0.3.0 ELF opened the Store and installed a game, but its Search could fail with CE-118307-0 until reboot. The exact v0.3.1 ELF has not been tested. |
| 10.20 | Earlier builds tested | Layout, Search, Cart, and details worked with an earlier shared ELF; still earlier builds exercised Install and a two-item queue. The exact v0.3.1 ELF has not been retested. |
| 13.60 and others | Untested with v0.3.1 | Compatibility has not been confirmed with this ELF. |

The v0.3.1 preview includes shorter Store shelves and full **View all** catalog pages. See the [firmware notes](client/FIRMWARE_COMPATIBILITY.md) for exact build results and the limits of the 14.23 Search check.

## Features

- Browse your catalog in the original Store, with tabs, banners and shelves you can arrange in the browser editor.
- Scan PS4 and PS5 PKG folders automatically, including base games, updates, add-ons and package artwork.
- Search, install and queue games from the console, with download progress and speed shown in the Store.
- Approve consoles and manage access, download limits and transfers from the admin page.
- Pick up new packages as they appear in your folders, without rebuilding the catalog by hand.

## Screenshots

| Latest | Browse |
| --- | --- |
| ![Latest tab on PS5](backend/docs/screenshots/latest.png) | ![PS5 games in Browse](backend/docs/screenshots/ps5-games.png) |

![Store layout editor](backend/docs/screenshots/admin-layout.png)

## Get started

1. Get a matching backend archive and client ELF from [Releases](https://github.com/Movinggun/ps5-native-kfc-store/releases). Extract the backend on a PC or NAS that your PS5 can reach.
2. On Windows, run **start-store.cmd**. On Linux or macOS, install Node.js 22.13 or newer and run **node start.js** in the extracted folder.
3. Open the setup page shown by the backend. Choose an admin password, add your PKG folders and note the server address it gives you.
4. On a fresh PS5 boot, start your jailbreak and ELF loader. Leave the original Store closed, then load the matching client ELF. On first use, enter the server address in the PS5 keyboard, including its port.
5. Approve the console in the admin page if needed. Once **Catalog ready** appears, open the original PlayStation Store.

The [backend guide](backend/README.md) covers folders and admin settings. The [client guide](client/README.md) covers console setup, messages and building from source.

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
