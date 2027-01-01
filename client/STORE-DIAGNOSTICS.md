# Store layout diagnostics

This opt-in profile records loader state and JavaScript exceptions when the
catalog is ready and the layout script installs, but the Store remains blank.
The earlier diagnostic ELF was built on Windows and tested on firmware 13.60.
The version merged with the current upstream runtime still needs console testing.
See [13.60 validation](FIRMWARE-13.60.md) for the tested behavior and limits.
The layout and artwork fixes also run with diagnostics disabled.

## Build

### Native Windows

`apps/native-store-client/tools/build-store-windows.py` builds the same public
profile without MSYS2 or Docker. It requires Python 3.9+, LLVM 18, CMake 3.24+
(tested with 3.31.6), Ninja, Node 22.13+, the populated SDK, and the pinned
OnionHEN checkout. Install the JavaScript dependencies with `npm ci` in
`apps/kfc-store-ems` first.

From `client`, supplying paths for the tools installed on your machine:

```powershell
python apps/native-store-client/tools/build-store-windows.py --sdk toolchains/ps5-payload-sdk --llvm C:/tools/llvm18/bin --cmake C:/tools/cmake/bin/cmake.exe --ninja C:/tools/ninja.exe --node C:/tools/node/node.exe --onion references/onionhen-v1-homebrew/source --diagnostics
```

The output is `apps/native-store-client/build-store-windows/NativeStore.elf`.
The script verifies the OnionHEN revision, builds the helpers, checks their
imports, verifies public/diagnostic compile definitions, and runs the existing
public artifact checks. It never sends a payload to a console.

The tested SDK sysroot is from the official `ps5-payload-dev/pacbrew-repo`
v0.41.1 `ps5-payload-dev.tar.gz` release (SHA-256
`e811bc2e4676c5bb7f80a8fe928d2985dce599996a5ca6b54da3e72699287887`).
It includes the required Jansson and libsodium target libraries. Linux archive
symlinks must be preserved or materialized as their target files when extracting
on Windows; silently skipping them leaves necessary C headers missing.

### MSYS2 Windows

Use the Windows MSYS2 CLANG64 environment described in [README.md](README.md).
The SDK must include PS5-target `libjansson.a`, `libsodium.a`, and their headers
under `target/user/homebrew`. The pinned OnionHEN source is also required.
The existing build script is Windows-specific; an arbitrary Linux Docker image
is not a supported substitute for that environment.

From `client` in PowerShell:

```powershell
./scripts/invoke-msys2.ps1 -UseLlvm18 -Command 'NATIVE_STORE_DIAGNOSTICS=ON bash apps/native-store-client/tools/build-store-public.sh'
```

The resulting launcher is
`apps/native-store-client/build-store-public/NativeStore.elf`.
Check that the build completes, including its artifact checks, before loading it.
For a direct CMake build, set `HOMEBREW_TAB_STORE_DIAGNOSTICS=ON` alongside the
existing public Store profile. The option defaults to OFF.

## Capture

Reboot, start the existing jailbreak and loader, and load the diagnostic launcher
once with Store closed. After Catalog ready, open Store and wait at least
15 seconds. Read these files through PS5Upload:

* `/user/data/HomebrewTabRuntime/store-diagnostics.jsonl`
* `/user/data/KfcStoreProbe/visual.txt`
* `/user/data/KfcStoreProbe/native-search.txt`

The JSONL file contains up to 32 events and 32 KiB. It is replaced when this
payload session receives new events; an existing file without new events may
belong to a previous session. No new file is created if no diagnostic console
messages reach the hook. The native worker writes the file, not the log hook.

Events include immediate and 1/5/15-second samples, BGS decoration and load
stages, cache-shape mismatch, overlay activation, and caught exceptions.
The logger retains its original console function so Store startup replacing
`console.log` cannot silently disable later samples. BGS call events include
the first argument's type and, for a short identifier, its experience name;
all other argument contents are omitted. Observation does not widen the
adapter's accepted experience or change delegation.
Error names and messages are retained with URLs and known token formats
redacted and text length limited. Adapter snapshots include numeric and boolean
status fields plus the overlay's last error. Treat logs as diagnostic data and
review them before sharing publicly.

`Store layout script applied` confirms draft installation; it does not prove
that BGS called the decorated loader or activated the resulting overlay.
A missing `bgs-load-start` event is evidence to investigate loader selection,
not proof that the catalog or backend failed.

## Local validation

From the repository root:

```powershell
node --test client/apps/store-rnps-js-hook/diagnostics.test.js backend/test/store-artwork-fallback.test.js
```

These tests validate diagnostic behavior and artwork regression handling.
For the full JavaScript regression suite, run:

```powershell
node --test client/apps/store-rnps-js-hook/*.test.js client/apps/store-rnps-js-hook/tests/*.test.js backend/test/*.test.js backend/scripts/*.test.js
```

Install the dependencies in `client/apps/kfc-store-ems` first. Omit
`--diagnostics` from the native Windows build command for the normal public
build. Diagnostic mode is not required for cache or tile recovery.
