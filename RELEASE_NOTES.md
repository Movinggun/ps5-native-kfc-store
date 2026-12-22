# v0.1.1 preview

This preview contains the standalone backend source in `backend/`, the native
PlayStation Store ELF source in `client/`, and a separately downloadable
`NativeStore.elf` asset. The ELF was built from the published client source.
The public client project now uses `client/apps/native-store-client` throughout
its paths and setup guide.
Published editor layouts are compiled into the original PlayStation Store's
five tabs and 35 section views. The client keeps that native composition when
the server sends a layout-2 response; synthetic v2 panel geometry is disabled.
The self-hosted artwork adapter now uses the configured server origin. The
Store startup waits briefly for an in-flight catalog; allow about 20–30
seconds after loading the ELF before opening the Store for the first time.
This release also includes new Latest and PS5 games screenshots.

**No games, PKGs, game media, or console firmware are included or distributed.**
You must host content you are authorized to use.

The original Store overlay has been observed on PS5 firmware 13.20. This exact
public ELF and standalone backend pairing passed host checks, but has not yet
been live-tested together on a console. Other firmware versions are unverified.

Follow the [Quick Start](https://github.com/Movinggun/ps5-native-kfc-store#get-started) to configure the backend and
`/data/kfcstore/server-origin.txt` on the PS5. The admin editor supports tabs,
shelves, and console access. The `NativeStore.elf.sha256` asset verifies the ELF
download; license and third-party notices are included as separate assets.

`NativeStore.elf` SHA-256:
`4d1a60e9c890f9472a4d03b4bdd860fd0e27211b62ffb58633ecc31ae1d1fd67`

Verified Git blob for the release asset:
`ef1a2a0ee2433f1ee2c3bbb7076d926034b1820d`
