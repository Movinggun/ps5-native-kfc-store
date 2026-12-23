# Native PlayStation Store client source

This project builds the ELF that overlays the original PS5 PlayStation Store with a self-hosted catalog. It needs the **separately distributed native Store backend**. No games, PKGs, or hostable game media are included or distributed. This archive contains source code only; a matching compiled ELF may be offered as a separate release asset.

For normal setup, use the release `NativeStore.elf`; building from source is
optional. Some internal build targets and console state paths still use the
older `HomebrewTab` name. They belong to this same Native Store client. Load
`NativeStore.elf`, not the intermediate `HomebrewTabShell.elf`.

## Quick start

1. Run the separate backend on a PC or NAS reachable by your jailbroken PS5. Set its `publicOrigin` to that host's console-reachable address and add your own authorized catalog.
2. Through FTP, put that exact origin on one line in `/data/kfcstore/server-origin.txt` on the console. Use an admin-owned directory and file with modes `0700` and `0600`.
3. Download `NativeStore.elf` from the matching compiled client release asset and load it with your ELF loader on a fresh console boot, with the original Store closed.
4. Wait for the **catalog ready** notification, then open the original PlayStation Store. Look for **Store layout script applied** and check the catalog, console ID, tabs, and shelves before trying installs.

## PS5 notifications

The payload reports major startup steps on the console. These messages describe different stages:

| Notification | Meaning |
| --- | --- |
| Checking ShellUI and firmware; loading hook into ShellUI | Startup is in progress. |
| Hook armed. Waiting for catalog and Store. | The hook is ready to intercept a fresh Store script. It does **not** mean the Store layout was applied. |
| Catalog ready (number of packages). Open or reopen Store. | The console helper received and validated the catalog from your backend. |
| Store layout script applied | The Store script accepted the layout. The catalog should now appear in the original Store. |
| Still waiting for catalog. Check backend if it persists. | If this remains, check that the backend is running, the PS5 can reach it, and `/data/kfcstore/server-origin.txt` contains the correct origin. |
| Layout not applied. Reopen Store after catalog is ready. | Close the original Store completely and reopen it once. If it is still blank, reboot and load the ELF before opening Store. A Store script already cached on this boot may not run again just by returning Home. |
| Already loaded on this boot | Sending the ELF again did not reinstall or reset the hook. For a new attempt, reboot and load it once with the Store closed. |

Catalog and layout status messages appear once per ShellUI load. These are startup notifications, not download progress messages. A second ELF send on the same boot cannot repair a missed Store startup.

In one timed firmware 13.20 run with ShellUI already settled, **Hook armed**
appeared about 2.3 seconds after ELF execution began and **Catalog ready**
about 6.7 seconds after it began. A newly started ShellUI uses a longer safety
wait before injection. The layout message appears only after the original
Store runs a fresh script. Network and backend response time can vary.

## Build from source (optional)

For normal setup, use the release `NativeStore.elf`. Building from source is optional. On Windows, install MSYS2 CLANG64, LLVM 18, the PS5 Payload SDK, Ninja, CMake, Python 3, and Node.js. The build also uses the pinned OnionHEN v1.0.0 beta 2 **source** as a library dependency; it does not install OnionHEN, kstuff, or an exploit.

The PowerShell build helper expects these directories relative to `client`:

```text
toolchains/msys64/                 MSYS2 with CLANG64
toolchains/llvm18/                 LLVM 18
toolchains/ps5-payload-sdk/        PS5 Payload SDK
references/onionhen-v1-homebrew/   official OnionHEN checkout
```

These dependencies are not included in this repository. The OnionHEN checkout must be at commit `286de65a797f6420dbb84da1d201704d9c70bf6a`; CMake checks the pin. The helper sets `PS5_PAYLOAD_SDK` to the path above, so setting that variable alone does not change the helper's SDK location. You can select an external OnionHEN checkout with `ONIONHEN_SOURCE_DIR` set to its absolute MSYS path ending in `/source`.

From the `client` directory in PowerShell, run:

```powershell
./scripts/invoke-msys2.ps1 -UseLlvm18 -Command 'bash apps/native-store-client/tools/build-store-public.sh'
```

The build produces `apps/native-store-client/build-store-public/NativeStore.elf`, `HomebrewTabShell.elf`, and `store-public-build.json` in the same output directory. `NativeStore.elf` is the file to load on the PS5. The ShellUI ELF is embedded in it and is not sent separately. `store-public-build.json` lists SHA-256 hashes of the linked components. The build checks for embedded private LAN addresses and the required server-origin config marker.

The server's `publicOrigin` must match the console-reachable origin in `/data/kfcstore/server-origin.txt`. Use a single origin with no path, trailing slash, credentials, or query parameters. HTTPS is required for public hosts; an explicit private IPv4 HTTP origin is accepted on a trusted local network, such as `http://<your-LAN-IP>:4178`. The reader rejects symlinks, hard links, writable-by-others files, and invalid origins. A missing or invalid file yields `store_origin_unconfigured` before Store hooks are installed.

The helper also keeps a private copy at `/user/data/KfcStoreRuntime/server-origin.txt` and will not overwrite a different value. To switch servers, reboot with this client unloaded, then use FTP to rename both `/data/KfcStoreRuntime` and `/data/kfcstore` to dated backups. Create the new origin file, load the ELF, and keep the backups until the new server works. To switch back, reboot, move the new directories aside, and restore the backup names.

This public build keeps the PS5 keyboard adapter for Store Search but does not send typed usernames or passwords. The self-hosted server manages console-ID authorization and package permissions. Review and test the ELF against the intended firmware before distributing it.

The corrected public client and standalone backend have been tested together on one PS5 running firmware 13.20, including two queued base game installs and navigation after completion. Other firmware versions remain unverified. See [NOTICE.md](NOTICE.md) for dependency credits.
