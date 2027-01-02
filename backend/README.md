# Native PlayStation Store backend

This preview is a standalone, source-only LAN backend for the native
Store overlay. It serves a self-hosted game catalog, published tab and shelf
layouts, console access, artwork, and signed package download URLs. It has no
dependency on the KFC Shop app, its release updater, ELF repository, themes,
SMB service, or private NAS database.

**SOURCE CODE ONLY. NO GAMES, PKGs, OR HOSTABLE GAME MEDIA ARE INCLUDED OR
DISTRIBUTED. Self-hosters must provide content they are authorized to use.**
The UI screenshots below are documentation captures; they are not media files
for the server catalog.

The server scans your configured folders for PKGs and reads their embedded
metadata and artwork to build its catalog. You do not need to enter every game
by hand. The v0.2.0 server and matching ELF completed a first-run setup and
single-game install check on one PS5 running firmware 13.20; an earlier public
build completed a two-game queued install check. The v0.3.0 client had a
first-run address fix confirmed on 14.42. The original Store overlay
and its ELF are built from the [client source](../client/README.md), not
shipped in this server directory.

The v0.3.1 ELF (SHA-256
`7C1A74AE567E87BE6CDD2973FBD782385F5795DFF8F1C92B7C822FBE2B55FC1D`)
showed working Store navigation on 14.42; a GT7 Install request was accepted
and its download began. The user reported that the exact ELF worked on 13.20.
It has not been tested on 14.23 or retested on 10.20. A previous development
ELF containing the Search fix worked on 14.23, but that result does not verify
the v0.3.1 ELF there.

An earlier shared runtime-family ELF was checked on firmware 10.20, 13.20, and
14.42 with the development backend: the Store layout, Search, Cart and Back,
and game details worked on each console. A download was observed on 14.42.
Those historical checks did not retest installation on 10.20 or 13.20 with
that ELF. They do not establish a v0.3.1 Install or queue result with this
standalone backend. Use a matching client and backend release; see the
[client compatibility notes](../client/FIRMWARE_COMPATIBILITY.md) for the
current test scope.

## Quick start

The server runs on a PC or NAS that your jailbroken PS5 can reach. No games
or PKGs are included. Bring your own authorized packages and the matching
`NativeStore.elf` release asset.

1. Extract the backend archive. On Windows, double-click
   **`start-store.cmd`**. If Node.js is missing or older than 22.13, the
   launcher downloads and verifies official Node.js 24.24.0 into an ignored
   `.runtime` folder beside the launcher. This first launch needs internet
   access, but no administrator rights. On Linux or macOS, install
   [Node.js](https://nodejs.org/) **22.13 or newer** with npm, open a terminal in the
   extracted folder, and run `node start.js` (or `npm start`). The launcher
   installs missing server dependencies automatically.
2. On a new server, Windows opens the setup page in your browser. Linux,
   macOS and headless NAS servers print a **one-time setup link** in the
   terminal. Open that link on your private network. It expires when setup
   finishes. This page uses a temporary port. The PS5 should use the address
   shown after setup, usually on port 4178.
3. Choose an admin password, browse to one or more package folders on the
   server, and use **Check** to confirm each folder is readable. Choose the
   LAN address your PS5 can reach. The wizard shows detected addresses and
   starts the server automatically when you select **Create my Store**.
4. Sign in to the admin page with that password. **Overview → Server and folders**
   shows whether your folders are readable, whether the server answers at
   the PS5 address, and how many packages the scanner has found. Put your own
   PKGs in a selected folder and choose **Rescan folders** or wait for the
   automatic scan. A new file appears after copying stops and it settles.
   New wizard setups check every 10 seconds and wait 15 seconds of unchanged
   file size; existing hand-written configs keep their own scan timing.
5. Load the matching `NativeStore.elf` on the PS5 and enter the displayed
   PS5 server address when prompted. Open the original PlayStation Store after
   the **Catalog ready** notification. If your ELF predates on-console setup,
   use the [manual origin file](#switching-servers) instead.

The first-run page looks like this before you enter your own password, folder
paths, and LAN address:

![First-run backend setup page with empty example fields](docs/screenshots/first-run-setup.png)

Keep the terminal window running while the Store is in use. If Windows asks
about firewall access, allow the server on your private network. Closing the
terminal stops the server. The admin page is at
`http://<your-LAN-IP>:4178/admin` unless you chose another port.

The setup wizard is for first use. Existing deployments with `config.json`
and `NATIVE_STORE_ADMIN_TOKEN` keep working. See
[Advanced manual setup](#advanced-manual-setup) for service configuration,
custom folders, and optional artwork.

## What it provides

- Native Store guest preview and authenticated projection. The main layout
  editor opens the original Store's five tab slots and 35 section views. It
  lets you change compatible tab and shelf names, order, visibility, featured
  games, pools, and pinned products. A separate draft editor supports more
  flexible designs and checks whether they fit the native Store before
  publishing. Landing shelves show a short selection; **View all** opens
  paged results for the matching full category. A 250-product host test
  checked the last page and game detail, not console rendering at that size.
- Stable console IDs with optional automatic approval. New setups default to
  a **10,000 Mb/s** limit. Existing config values and registered consoles keep
  their own limits. A limit is a ceiling, and actual speeds depend on the
  network and storage. Download rates in **MB/s** use eight bits per byte.
- Automatic recursive PKG discovery from named folders in `config.json`. The
  scanner reads embedded metadata, groups base games, updates, and add-ons,
  and extracts embedded art. Filesystem events trigger scans, with periodic
  checks as a fallback. The scanner waits for changed files to settle before
  indexing them. No media location is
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
  It also shows scan progress, discovered packages, console access, and a
  Downloads page with live transfer rates in MB/s.

### Testing alongside an existing server

Extract the test build to its own directory and choose an unused port. Give
it its own configuration, catalog, data and artwork cache directories. Both
instances can read the same package folders. Never run two servers against
the same writable state. Leave the existing server running while testing.

On a NAS, use the package paths visible to the server process. A container
needs the corresponding folders mounted inside it. A Windows service needs
access under its own account, including access to any network shares. For a
share missing from the folder picker, paste the full path and choose **Check**.

### Screenshots from the working native Store overlay

These captures are from the original PlayStation Store running the local
overlay, not a mockup. They document the client UI; the standalone backend
above was also tested with a two-game queued install on firmware 13.20.

![Latest tab in the original PlayStation Store](docs/screenshots/latest.png)

![PS5 games in the original PlayStation Store](docs/screenshots/ps5-games.png)

The browser editor previews a full Store tab using the selected games and
artwork. You can drag tabs and shelves, then click a banner or shelf in the
preview to edit it. The preview currently uses a saved native scene template;
Browse card count and order can differ on the PS5. The PS5 draws final spacing
and animation itself. The saved geometry was observed on firmware 13.20;
the newer runtime-family client also rendered the full layout on 10.20 and
14.42. The browser preview can still differ from the console's final layout.

![Visual editor for Store tabs and shelves](docs/screenshots/admin-layout.png)

![Visual editor preview of the PS5 games shelf](docs/screenshots/admin-ps5-games.png)

## Advanced manual setup

- Node.js 22.13 or newer. The server uses `sharp` to prepare and verify
  artwork. The built admin page is included; rebuilding it from source uses
  React, Lucide, TypeScript, and Vite.
- A server reachable by the PS5 on your LAN. Keep the administrator password
  private; use HTTPS or a trusted LAN for remote administration.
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
by title ID. The scanner checks embedded icons and background art. For PS4
packages it also checks localized and unnamed artwork entries when the
preferred image is missing or invalid. The editor can preview a catalog
before artwork arrives. A successful scan only confirms catalog recognition.
`settleSeconds` is the minimum age of a new or changed file before it is read;
`intervalSeconds` is the time between routine scans. Filesystem changes prompt
an earlier scan, and a file still being copied is checked again when its settle
period ends. The routine scan remains a fallback for mounts that do not deliver
filesystem notifications. A file cannot be published while it is still settling.
Dot-prefixed staging folders are ignored until the downloader renames them
into a visible package folder.
New games can be published while an install is active or waiting to resume;
changes to packages already in the catalog wait until transfers finish. The
server account needs read access to PKG files and traverse access to their
folders. Unreadable folders are reported in the scan status.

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

Existing operators can keep using a random administrator token of at least
32 characters instead of the wizard password. For example, in PowerShell:

```powershell
$env:NATIVE_STORE_ADMIN_TOKEN = node -e "process.stdout.write(require('node:crypto').randomBytes(32).toString('hex'))"
node start.js
```

For a service, store that environment value in the service manager's protected
configuration. `NATIVE_STORE_CONFIG` can point to a `config.json` elsewhere.
Without a config or administrator credential, `node start.js` opens first-time
setup. Check `GET /api/health` after startup to see the indexed game and
package counts. The server listens while the first scan runs in the
background. With no eligible PKGs yet, it starts with an empty catalog and
scans again at the configured interval.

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

Close the original Store and finish active installs before changing servers.
The client does not switch servers or accept a second ELF load in the same
ShellUI session. Back up the origin and runtime selection as described below,
set the new address, then fully restart the PS5, start the jailbreak and ELF
loader, and load the matching ELF once. Open Store after **Catalog ready**.

For manual recovery or an older client without the keyboard, the console reads
its origin from
`/data/kfcstore/server-origin.txt` on the PS5 (visible inside ShellUI as
`/user/data/kfcstore/server-origin.txt`). The file contains one HTTP(S) origin
with no path or trailing slash, for example:

```text
http://<your-LAN-IP>:4178
```

The address is illustrative; replace it with your own reachable private LAN
address. Set that origin to the same address as this server's `publicOrigin`. The
client rejects invalid configuration instead of falling back to a private
address. For HTTP, use a private or loopback IPv4 address; use HTTPS for a
public hostname. The launcher copies the operator selection to a private
runtime file for the resident helper. For manual recovery, reboot the console
and leave the Store client unloaded. In FTP, rename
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

Open `/admin` in a browser and enter the password chosen during setup. The
server gives the browser a temporary admin session token and keeps it in this
tab's session storage so a refresh does not sign you out. **Sign out**
removes it. Each sidebar page has a direct URL, such as `/admin/downloads`.

1. **Overview** shows setup checks, folder readability, server reachability,
   scan progress, and counts. Choose **Rescan folders** after adding packages,
   or wait for the automatic scan.
2. **Sources** lists folders with separate PS4 and PS5 counts. Use **Add
   folder**, browse or paste a server path, then **Save & rescan**. The
   server checks the folders and starts watching the new locations while
   it runs. Removing a source leaves its files on disk. With automatic
   scanning disabled, **Save folders** validates existing manual references.
3. **Catalog** shows ten games per page. Search by name or ID and filter by
   platform or source. **Edit game** opens separate **Game details** and
   **Packages** forms. Save each form that you changed. With scanning enabled
   you can correct a package's title, type or grouping here.
4. **Native Store** starts with the published layout used by the original
   Store. Drag tabs and shelves into place, click the full Store preview to
   edit a banner or shelf, and choose featured and pinned games. **Show live
   preview** keeps a preview above the editor. Choose
   **Publish layout** after the preview validates your changes. Choose
   **Open flexible draft** for flexible layouts, then **Save draft** and
   **Publish to current Store**. The draft editor also lets you restore a
   previous published revision.
5. **Downloads** shows pending jobs and the 100 most recent finished jobs.
   An interrupted request can resume with a valid ticket. **Cancel** stops the
   selected transfer permanently after confirmation. It leaves the package
   file on disk and other downloads running.
6. **Consoles** lets you name devices, approve them, choose a speed preset
   or enter a custom limit, and assign permissions. A console receives its
   direct permissions plus those of every group it belongs to. If a console shows
   the ordinary blank Store, choose **Collect compatibility report**, enter
   its private LAN IP address, and download the redacted status ZIP. FTP must
   be running on the console at port `2121`. The ZIP contains status counters,
   not Store bundle files. New clients provide a session marker in `session.txt`
   and `support.txt`. If those markers differ, the ZIP labels the older fields
   stale or unverified instead of presenting them as the current report.

Use distinct, non-overlapping source folders. Keep the same source name and
relative path to retain package IDs. If a folder has package corrections,
use a different name for a different library. Finish or explicitly cancel
any pending download that uses a folder before removing it. Other folders
can be added during a transfer. If another admin saved first, copy your
pending changes before choosing **Discard and reload**.

The native Store still renders through its existing section views; the editor
checks whether a draft fits those views before allowing publication. Reload
the original PlayStation Store after publishing to see the new catalog layout.

All `/api/admin/*` data requests require `Authorization: Bearer <admin session or legacy token>`.
Read the current revision before updating; a stale revision returns HTTP 409.

1. `GET /api/admin/scan` shows the scanner's status. `POST /api/admin/scan`
   requests a metadata rescan. Filesystem changes also prompt scans; routine
   scans run every 30 seconds by default. A forced scan still waits for recently
   changed files to settle. The status includes watcher coverage and event counts.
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

### When the catalog opens but Install is still pending

Check the saved badge in **Consoles**. **Browse only** means the console
can read the catalog but lacks download permission. **Downloads allowed**
means the server grants both permissions, including grants from groups.
The console still has to confirm readiness. Under **Catalog**, the package
list shows the minimum firmware when the package declares one.

The Store detail and progress pages share one status display. After two
seconds a pending label identifies the missing information. A page that
has already been serialized picks up the label on its next refresh.

| Label | What the Store is waiting for |
| --- | --- |
| No install status | The first status update |
| Console pending | Confirmation of console readiness |
| Queue pending | Whether the queue can accept requests |
| Controls pending | Confirmation that the Store controls are ready |

The display deadline never starts or retries a download. Check **Downloads**
before resubmitting an unconfirmed request. In the compatibility ZIP,
`report.json` includes `installAvailability`. Its counters can include
earlier activity. A check without confirmation describes the snapshot only.
Missing or mismatched observations are marked unknown.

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
`native-store-public-v0.3.1.tar.gz` and adjacent SHA-256 file in the workspace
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
HomebrewTab source are also GPL-3.0; see the [client guide](../client/README.md) for
its build dependencies and credits. This backend uses Node.js and `sharp`
at runtime. The admin page uses React, React DOM, and Lucide; its build uses
Vite and TypeScript. See
[NOTICE.md](NOTICE.md) for precise companion client build and runtime credits.
