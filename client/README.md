# Native PlayStation Store client source

This project builds the ELF that overlays the original PS5 PlayStation Store with a self-hosted catalog. It needs the **separately distributed native Store backend**. No games, PKGs, or hostable game media are included or distributed. This archive contains source code only; a matching compiled ELF may be offered as a separate release asset.

## Quick start

1. Run the separate backend on a PC or NAS reachable by your jailbroken PS5. Set its `publicOrigin` to that host's console-reachable address and add your own authorized catalog.
2. Through FTP, put that exact origin on one line in `/data/kfcstore/server-origin.txt` on the console. Use an admin-owned directory and file with modes `0700` and `0600`.
3. Download `NativeStore.elf` from the matching compiled client release asset and load it with your ELF loader on a fresh console boot.
4. Open the original PlayStation Store. Check the catalog, console ID, tabs, and shelves before trying installs.

## Build from source (optional)

If you prefer to compile the ELF, install the external SDK, pinned OnionHEN source, and build tools listed in the [client build guide](apps/native-store-client/STORE_PUBLIC_BUILD.md). Its public build command produces `apps/native-store-client/build-store-public/NativeStore.elf`, the same launcher shipped as `NativeStore.elf` in the binary release.

The corrected public client and standalone backend have been tested together on one PS5 running firmware 13.20, including two queued base game installs and navigation after completion. Other firmware versions remain unverified. See [NOTICE.md](NOTICE.md) for dependency credits.
