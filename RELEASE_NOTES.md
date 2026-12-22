# v0.1.0 preview

This preview contains the standalone backend source in `backend/`, the native
PlayStation Store ELF source in `client/`, and a separately downloadable
`NativeStore.elf` asset. The ELF was built from the published client source.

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
`a2880e554344e3f31360804131a3d30469e62972a078d4bb057af3b4fa553315`
