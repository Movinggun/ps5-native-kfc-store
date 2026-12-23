# Native PlayStation Store backend

This preview is a standalone, source-only LAN backend for the native
Store overlay. It serves a self-hosted game catalog, published tab and shelf
layouts, console access, artwork, and signed package download URLs. It has no
dependency on the KFC Shop app, its release updater, ELF repository, themes,
SMB service, or private NAS database.

**SOURCE CODE ONLY. NO GAMES, PKGs, OR HOSTABLE GAME MEDIA ARE INCLUDED OR
DISTRIBUTED. Self-hosters must provide content they are authorized to use.**
The two UI screenshots below are documentation captures; they are not media
files for the server catalog.

The server scans your configured folders for PKGs and reads their embedded
metadata and artwork to build its catalog. You do not need to enter every game
by hand. The public server and corrected ELF completed a two-game queued
install check on one PS5 running firmware 13.20. The original Store
overlay and its ELF are prepared in
the companion client project, not shipped in this server directory.

## Quick start

The server runs on a PC or NAS on the same network as a jailbroken PS5. You
also need a compatible native Store ELF on the console; this backend alone
does not modify the PS5. For the easiest console setup, use the compiled
`NativeStore.elf` offered as a separate asset in a matching release. Building
that ELF from source is optional. The companion ELF has been observed on
firmware 13.20. Other firmware versions are unverified. No game PKGs come
with either download.

1. Install [Node.js](https://nodejs.org/) 22.13 or newer on the PC or NAS, then
   extract this source archive into a folder you control. Open a terminal in
   that folder and run `npm ci` once to install the server's image processing
   dependency. The release includes the built admin page, so ordinary users do
   not need to build the web UI.
2. In that folder, copy `config.example.json` to `config.json`. Keep the
   original as a reference. The server creates `catalog.json` when it scans.
3. Edit `config.json`. Set `listen.host` to `0.0.0.0` so the PS5 can connect,
   keep or change port `4178`, and set `publicOrigin` to this computer's LAN
   address, such as `http://172.16.1.10:4178`. Point `packageDirectories` at
   the folders containing your PKGs. Allow that port through the host firewall
   if needed. You may leave `artworkDirectories` empty: the scanner extracts
   embedded artwork into the server's `data/artwork` folder.
4. Put your own authorized `.pkg` files in those folders. The server scans at
   startup and every 30 seconds. A new or changed file is listed only after it
   has been unchanged for 60 seconds, so allow time for a copy to finish and
   for the next scan. The scanner reads the real title ID, content ID, version,
   package type, and embedded artwork. You do not need to fill out a catalog.
5. In a terminal in the server folder, set an admin token and keep it private.
   These commands show it once so you can copy it into a password manager and
   the `/admin` page; do not share it.
   For PowerShell, run:

   ```powershell
   $env:NATIVE_STORE_ADMIN_TOKEN = node -e "process.stdout.write(require('node:crypto').randomBytes(32).toString('hex'))"
   Write-Output $env:NATIVE_STORE_ADMIN_TOKEN
   ```

   On Linux or macOS, use:

   ```sh
   export NATIVE_STORE_ADMIN_TOKEN="$(node -e "process.stdout.write(require('node:crypto').randomBytes(32).toString('hex'))")"
   printf '%s\n' "$NATIVE_STORE_ADMIN_TOKEN"
   ```

6. Run `node src/server.js`. Open `http://<your-LAN-IP>:4178/api/health` in a
   browser to confirm it reports `ok: true` and shows your game and package
   counts. If you just copied PKGs, wait for the settle period and next scan.
   Open `/admin` at the same address and enter the token from step 5 to edit
   tabs and shelves, review discovered packages, and manage console access.
   You can rescan or correct a package's title, type, or game grouping there.
7. On your PC, make a plain text file named `server-origin.txt` containing
   only that `publicOrigin` on one line. Connect to the PS5 with your usual
   FTP client, create `/data/kfcstore`, and upload the file there. In the FTP
   client's file properties, set the folder to owner-only permissions `0700`
   and the file to owner read/write `0600`. If this PS5 was paired with a
   different server before, follow [Switching servers](#switching-servers)
   first.
   Then load `NativeStore.elf` from the
   matching release using your usual jailbreak payload loader. If you prefer,
   build the companion client source yourself instead. The console client will
   create its console ID and request access automatically. Wait about 20–30
   seconds after loading the ELF before opening the original PlayStation
   Store, so the helper can fetch its first catalog. If the Store opened too
   early and has empty cards, return Home and reopen it on the same boot.

## What it provides

- Native Store guest preview and authenticated projection. The main layout
  editor opens the original Store's five tab slots and 35 section views. It
  lets you change compatible tab and shelf names, order, visibility, featured
  games, pools, and pinned products. A separate draft editor supports more
  flexible designs and checks whether they fit the native Store before
  publishing.
- Stable console IDs with passwordless enrollment. New consoles can be approved
  automatically, with a default **10 Mb/s** download limit. An administrator can
  change approval, speed, permissions, and groups for each console.
- Automatic recursive PKG discovery from named folders in `config.json`. The
  scanner reads embedded metadata, groups base games, updates, and add-ons,
  and extracts embedded art. It checks again every 30 seconds by default and
  waits for changed files to settle before indexing them. No media location is
  compiled into the server. Package IDs stay stable across scans because they
  derive from the configured directory ID and relative file path.
- Up to 1,000 packages in the generated catalog, subject to the native Store's
  128 KiB visual projection limit. The practical number depends on names,
  artwork URLs, descriptions, and layout size, and may be far below 1,000.
  The server reports an oversized projection rather than silently omitting
  games.
- Signed, expiring installer URLs with HTTP Range and HEAD support. Install
  jobs report queued, downloading, and submitted transfer states. The console
  performs and confirms the actual installation; the server's `submitted`
  state means package transfer finished.
- An administrator REST API for catalog data, Store layouts, console access,
  and permission groups. The `/admin` page uses the same Native Store layout
  editor as the full KFC backend, with automatic previews and revision history.
  It also shows scan progress, discovered packages, and console access.

### Screenshots from the working native Store overlay

These captures are from the original PlayStation Store running the local
overlay, not a mockup. They document the client UI; the standalone backend
above was also tested with a two-game queued install on firmware 13.20.

![Latest tab in the original PlayStation Store](docs/screenshots/latest.png)

![PS5 games in the original PlayStation Store](docs/screenshots/ps5-games.png)

The browser editor previews a full Store tab using the selected games and
artwork. You can drag tabs and shelves, then click a banner or shelf in the
preview to edit it. The PS5 draws final spacing and animation itself.
The stock scene geometry used by this preview was observed on firmware 13.20;
other firmware versions have not been checked.

![Visual editor for Store tabs and shelves](docs/screenshots/admin-layout.png)

![Visual editor preview of the PS5 games shelf](docs/screenshots/admin-ps5-games.png)

## Requirements and setup

- Node.js 22.13 or newer. The server uses `sharp` to prepare and verify
  artwork. The built admin page is included; rebuilding it from source uses
  React, Lucide, TypeScript, and Vite.
- A server reachable by the PS5 on your LAN. Keep the administrator token
  private; use HTTPS or a trusted LAN for administration.
- Your own authorized `.pkg` files. Embedded package art is extracted
  automatically. You can add optional local artwork and game notes without
  editing the generated catalog.

Copy `config.example.json` to `config.json`. The server creates `catalog.json`
as its scan inventory; do not add it to Git. Edit `listen.host`,
`listen.port`, and `publicOrigin` to match the address the PS5 can reach. A
loopback `publicOrigin` works only for local tests. Set
`packageDirectories` to one or more readable folders. Paths may be absolute or
relative to `config.json`. Each entry needs a unique `id`; it is used to keep
package IDs stable when the server rescans. The scanner also searches nested
folders, up to `scan.maxDepth` levels. You can leave `artworkDirectories` empty.
`metadataDirectory` is an optional folder for your own game titles,
descriptions, genres, and artwork.

For example, the server's config might include:

```json
{
  "packageDirectories": [{ "id": "main", "path": "/srv/store-packages" }],
  "artworkDirectories": [],
  "metadataDirectory": "/srv/store-metadata",
  "scan": { "enabled": true, "intervalSeconds": 30,
    "settleSeconds": 60, "maxDepth": 10 }
}
```

For each PKG, the scanner reads the package's own title ID, content ID,
platform, version, and type. It groups a base game with its updates and add-ons
by title ID. Where present, it uses the embedded icon and background art.
Metadata missing from a PKG is left blank; the server does not invent it.
`settleSeconds` is the minimum age of a new or changed file before it is read;
`intervalSeconds` is the time between routine scans. A file copied into a
package folder can therefore take a little over one settle period plus one
scan interval to appear.

For optional local artwork, put files named after the game's title ID in
`metadataDirectory`, such as `PPSA12345.cover.png` and
`PPSA12345.hero.jpg`. PNG, JPG, JPEG, and WebP are supported. A matching
`PPSA12345.json` can set `title`, `description`, and `genres`, for example
`{"title":"My display title","genres":["Adventure"]}`. These files
override embedded display metadata on the next scan; package identity and
download paths still come from the PKG. Artwork files work without a JSON
file. The admin's game overrides take priority over these local files. The
scanner also records when each package first appeared and marks filename
backports or matching lower-firmware variants in its catalog metadata.
The server can also look up a scanned base package's exact PlayStation product
page for higher resolution cover and hero images. It verifies the content ID,
title, edition, and platform before caching a hash-named local variant. Scans
and Store requests do not wait for this lookup; embedded PKG art remains visible
until verified art arrives. Set `artworkEnrichment` to `false` in `config.json`
to use only embedded and local art. Your own cover and hero files always take
priority. The server also makes size-matched Store banners for up to six games
from the artwork already present on your server. Set `campaignArtwork` to
`false` to disable these banners. No game images are bundled with the backend.

Set a random administrator secret of at least 32 characters outside the repo.
For example, in PowerShell:

```powershell
$env:NATIVE_STORE_ADMIN_TOKEN = node -e "process.stdout.write(require('node:crypto').randomBytes(32).toString('hex'))"
node src/server.js
```

For a service, store that environment value in the service manager's protected
configuration. `NATIVE_STORE_CONFIG` can point to a `config.json` elsewhere.
Startup fails if the admin token or config is absent or invalid. Check
`GET /api/health` after startup to see the indexed game and package counts.
The first scan completes before the server begins listening. With no eligible
PKGs yet, the server starts with an empty catalog and scans again at the
configured interval.

To maintain a catalog by hand instead, set `scan.enabled` to `false`, copy
`catalog.example.json` to `catalog.json`, and edit that file. It needs the
package's real `titleId` and `contentId`; do not guess them. With automatic
scanning enabled, `catalog.json` is generated inventory. Game presentation
edits made through the administrator API survive rescans. The `/admin` page
can correct package titles, types, and game grouping; edit game titles,
descriptions, genres, visibility, and local artwork; and manage tab and shelf
layouts. The example manual catalog references an `artwork` directory
ID: add that directory to `artworkDirectories` or remove its `cover` field.

### Switching servers

The public-build console client reads its origin from
`/data/kfcstore/server-origin.txt` on the PS5 (visible inside ShellUI as
`/user/data/kfcstore/server-origin.txt`). The file contains one HTTP(S) origin
with no path or trailing slash, for example:

```text
http://172.16.1.10:4178
```

The address is illustrative; replace it with your own reachable private LAN
address. Set that origin to the same address as this server's `publicOrigin`. The
client rejects missing or invalid configuration instead of falling back to a
private address. For HTTP, use a private or loopback IPv4 address; use HTTPS
for a public hostname. The launcher copies the operator selection to a
private runtime file for the resident helper. To switch servers, reboot the
console and leave the Store client unloaded. In FTP, rename
`/data/KfcStoreRuntime` to a dated backup and rename `/data/kfcstore` to a
different dated backup. Create a new `/data/kfcstore/server-origin.txt` with
the new origin and the permissions above, then load the matching ELF. Keep the
old directories until the new server is working. To roll back, reboot, move
the new runtime and selection aside, and restore both original directory
names from those backups. A conflicting existing selection fails closed. The client
calls `/api/store/console/start` once to create its private console identity,
then polls `/api/store/console/poll` for a scoped token. Only the public console
ID should be shown in the Store UI; the secret and bearer stay native-side.

## Administrator workflow

Open `/admin` in a browser and enter the admin token. The page keeps the token
in this tab's session storage so a refresh does not sign you out; **Sign out**
removes it. The sidebar has **Overview**, **Catalog**, **Native Store**, and
**Consoles**:

1. **Overview** shows scan progress and counts. Choose **Rescan folders**
   after adding packages, or wait for the automatic scan.
2. **Catalog** lists the detected games. Search for a title, choose **Edit
   game** to change its display title, description, genres, visibility, or
   local art, and choose **Correct package** to fix a package type, title, or
   grouping. The scanner continues to supply package identity and file paths.
3. **Native Store** starts with the published layout used by the original
   Store. Drag tabs and shelves into place, click the full Store preview to
   edit a banner or shelf, and choose featured and pinned games. Choose
   **Publish layout** after the preview validates your changes. Choose
   **Open draft editor** for flexible layouts, then **Save draft** and
   **Publish to current Store**. The draft editor also lets you restore a
   previous published revision.
4. **Consoles** lets you approve devices, set download speeds, assign browsing
   and download permissions, and manage permission groups.

The native Store still renders through its existing section views; the editor
checks whether a draft fits those views before allowing publication. Reload
the original PlayStation Store after publishing to see the new catalog layout.

All `/api/admin/*` requests require `Authorization: Bearer <admin token>`.
Read the current revision before updating; a stale revision returns HTTP 409.

1. `GET /api/admin/scan` shows the scanner's status. `POST /api/admin/scan`
   requests a metadata rescan. Routine scans run every 30 seconds by default;
   a forced scan still waits for recently changed files to settle.
2. `GET /api/admin/catalog` returns the current catalog and its revision. With
   `scan.enabled: false`, you can edit it and `PUT /api/admin/catalog` with
   `{ "revision": 0, "catalog": { ... } }`. With scanning enabled, this PUT
   accepts game presentation edits and preserves them across rescans; package
   identity and file fields remain controlled by PKG discovery. Use
   `PATCH /api/admin/packages/<package-id>` with `type`, `title`, or `gameId`
   to correct classification, naming, or grouping.
3. `GET /api/admin/native-store/layout-v2/draft` returns the saved draft,
   products, and revision. Edit `layout.tabs` and its sections, then preview
   with `POST /api/admin/native-store/layout-v2/draft/preview` and save with
   `PUT /api/admin/native-store/layout-v2/draft`. Publish the saved draft with
   `POST /api/admin/native-store/layout-v2/active/publish`. The active layout
   has a separate revision and `GET .../active/history` and
   `POST .../active/rollback` restore earlier published layouts. The editor
   handles these calls for you.
4. `GET /api/admin/consoles` lists console IDs and access. Send
   `PATCH /api/admin/consoles/<console-id>` with fields such as
   `{ "approved": true, "speedLimitMbps": 20 }`.
5. `GET /api/admin/groups` and `PUT /api/admin/groups` manage named groups.
   Each group grants `catalog.read` and/or `package.download`; assign group
   IDs through the console patch route. Direct per-console permissions are
   also supported.

The native Store requests the current projection on catalog load or refresh.
For live editing checks, leave a valid published layout in place and reload the
Store after an update. `X-KFC-Native-Layout: 2` selects the published v2 editor
revision, compiled into `storeSafe.nativeStoreLayout` using stock Store views.
`X-KFC-Native-Layout: 1` selects the active v1 compatibility layout. Both
responses use the same native v1 layout field; the request header selects the
source revision.

## Native client API

| Method and route | Purpose |
| --- | --- |
| `POST /api/store/console/start` | Create an ID and private console secret |
| `POST /api/store/console/poll` | Return `pending`, `denied`, or a scoped bearer |
| `GET /api/store/preview` | Public catalog preview for the Store visual layer |
| `GET /api/store/projection` | Authenticated catalog and private product-to-package selections |
| `GET /api/catalog?page=1&limit=50` | Native broker package lookup |
| `POST /api/packages/:id/install-v2` | Signed installer ticket and job ID |
| `GET/HEAD /api/packages/:id/tickets/:ticket/file.pkg` | Authenticated by the signed URL; supports Range |
| `GET /api/installs` and `GET /api/installs/:id` | Transfer status for the Store queue |
| `POST /api/installs/:id/cancel` | Cancel a queued or transferring ticket |
| `GET /api/store/saved` | Saved product snapshot (empty in this console-ID-only backend) |

`GET /api/store/preview` has exactly the guest envelope
`{version, installEnabled, storeSafe}`. `GET /api/store/projection` has exactly
`{version, storeSafe, packageSelections}`. A layout-aware response contains
`storeSafe.nativeStoreLayout` (version 1, five tabs, 35 section slots). The
server compiles a published v2 editor revision into that field for a layout-2
request; it does not send synthetic v2 geometry to the console. Category pages contain 20 products each,
including the final short page. These details match the native broker parser.

The saved-products page currently remains empty. The full KFC backend ties
saved items to a human account; this backend uses console IDs. The console's
scoped bearer does not allow saved-item writes until a verified native press
flow exists.

## Release preparation

Run `npm run release:check` before preparing a public repository. Local
maintainer checks exercise enrollment, projection, tickets, byte ranges,
layouts, and media path restrictions. Those test files are excluded from the
public source archive and ignored by Git in this project directory.
Keep media directories owned by the server operator and unwritable by other
local users. The server checks resolved paths before opening them, but local
writers could swap files between validation and the later read.

The Git ignore rules exclude `config.json`, `catalog.json`, `data/`, `media/`,
`metadata/`, PKGs, logs, and local tests. The default release check permits these ignored files in a
working installation while scanning the source files. To inspect an exported
release directory strictly, run
`node scripts/check-release.js --release-dir /path/to/export`.
Run `npm run release:source` to build a deterministic, source-only
`native-store-public-v0.1.4.tar.gz` and adjacent SHA-256 file in the workspace
`releases/` directory. The archive is assembled from an explicit allowlist and
is not uploaded to GitHub or npm by this command.
Before any release, review the staged file list and search it for addresses,
tokens, real console IDs, media paths, PKG files, and artwork. Publish only
source, examples, documentation, and the license. Do not commit a
runtime `state.json` or `ticket-key.bin`. The server and client should be
versioned together after a live compatibility test. Publishing code to Git
does not require publishing this npm package; `private: true` prevents an
accidental `npm publish`.

The source archive includes the built `/admin` page in `web/` and its React
source in `admin-app/`. To rebuild the page after changing its source, run
`npm ci` and `npm run build` inside `admin-app/`. That writes the production
assets to `web/`. Ordinary server setup uses only the top-level `npm ci`.

## License and credits

This standalone backend is GPL-3.0. The Store projection and layout modules
were extracted from the KFC Shop server in this workspace, with their
validation and response rules preserved. The original native Store client and
HomebrewTab source are also GPL-3.0; see the companion client repository for
its own build dependencies and credits. This backend uses Node.js and `sharp`
at runtime. The admin page uses React, React DOM, and Lucide; its build uses
Vite and TypeScript. See
[NOTICE.md](NOTICE.md) for precise companion client build and runtime credits.
