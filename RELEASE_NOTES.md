# v0.2.0 preview

This release adds first-time setup for the self-hosted backend and a PS5
keyboard prompt for the backend address. The release includes a Windows ZIP,
a Linux-friendly tar.gz archive, the separate `NativeStore.elf`, and matching
SHA-256 files. The repository contains the backend and ELF source.

**No games, PKGs, game media for hosting, or console firmware are included or
distributed.** Supply only content you are authorized to use.

## Start in a few steps

1. Extract the backend ZIP on Windows and double-click `start-store.cmd`.
   The launcher downloads a verified portable Node.js runtime if needed and
   installs missing server packages. On Linux, install Node.js 22.13 or newer,
   extract the tar.gz archive, and run `node start.js` in its folder.
2. Open the setup page that Windows launches, or the one-time link shown in
   the Linux terminal. Choose an admin password, package folders, and the LAN
   address for your PS5. Package metadata and artwork are scanned
   automatically; there is no need to enter every game by hand.
3. On a fresh PS5 boot, start your jailbreak and ELF loader, keep the original
   Store closed, and load the matching `NativeStore.elf`. Enter the server IP
   and port in the PS5 keyboard. Wait for **Catalog ready**, then open Store.

The browser admin page shows the server address, folder access, and scan
status. Its Store layout editor lets you preview, arrange, and publish tabs,
shelves, banners, and game selections. The native Store draws the final scene;
the editor preview is an approximation of its spacing and animation.

To point the PS5 at another server, close Store and send the ELF a second time
on the same boot. The keyboard stages the new address; reboot, load the ELF
again, and open Store after **Catalog ready**. Existing manual origin files and
legacy administrator tokens still work.

The v0.2.0 backend setup and matching ELF were tested on one PS5 running
firmware 13.20. A fresh setup scanned 46 packages in 30 games; the PS5 saved
the server address from its keyboard without a separate OnionHEN load. The
Store, Search, artwork, and navigation worked, and a 1.03 GB PS5 base game
reached Installed. An earlier public build completed a two-game queue test.
The change-server flow and other firmware versions remain unverified. Read the [setup guide](https://github.com/Movinggun/ps5-native-kfc-store#get-started)
and [client guide](https://github.com/Movinggun/ps5-native-kfc-store/blob/main/client/README.md#quick-start)
for the current checks and troubleshooting.
