# Firmware compatibility and support reports

Native Store has several independent compatibility gates. An ELF can start
successfully while the original PlayStation Store still shows stock tabs,
empty shelves, or **Can't load**.

1. **Payload startup:** the jailbreak, loader, and SDK CRT must start the ELF
   on that firmware. Builds intended for 13.60 need PS5 Payload SDK v0.43 or
   newer. A loader accepting an ELF is not proof that its code ran.
2. **ShellUI hook and scene:** the ShellUI methods and native Store scene must
   match the guarded hook. **Hook armed** confirms startup, not Store rendering.
3. **Store bundle:** the Store's active JavaScript bundle must expose a
   compatible loader and data path. Installed system and OTA bundles can
   differ, and an installed bundle hash does not prove which one ran.
4. **Store data gate:** sign-in, profile, and experience requests can fail
   before a shelf is built. A ready backend catalog does not bypass every
   Store startup gate.
5. **Backend and catalog:** the console must reach a configured backend and
   receive a valid catalog. **Catalog ready** checks this stage, not visible
   artwork.

## Shared runtime family validation

The same runtime family ELF (SHA-256
`207A934862A722044E4DF068BD8215C6FA25BBDBC0AF4E3CE5B232AD0BC47C15`)
was loaded after a full restart on each of these consoles. On every run, the
live catalog was confirmed ready before the original Store opened. The user
confirmed the configured layout, Search results, Cart and Back, and a correct
game detail on all three. These are observations on one console per firmware,
not a promise for every console or Store bundle.

| Firmware | Store layout, Search, Cart, detail | Install and queue evidence |
| --- | --- | --- |
| 10.20 | Observed with the shared ELF. The native Store cache and action bridge reported ready. | An earlier shared build completed a 29.6 GB download. Install and queue were not newly pressed with this exact ELF. |
| 13.20 | Observed with the shared ELF. The Store projection reported all 152 stages applied. | Install and queue were not pressed with this exact ELF. An earlier release installed a 1.03 GB base game and completed a two-game queue test. |
| 14.42 | Observed with the shared ELF. The Store projection reported all 152 stages applied. | An active download was observed after this run. Queue completion was not retested with this exact ELF. |
| 13.60 | Not tested with this shared ELF. The earlier diagnostic on a fresh profile reached the stock empty Store. | Unknown. |

Other firmware versions, including 12.70, have not been validated with this
shared ELF. The client discovers the active runtime family and bundle roles at
run time, but an unknown Store implementation may still need a code update.

### First-run address candidate

A newer development ELF (SHA-256
`7006EA47B34F74AED8FA271323BBCE6FB5B5021CF2E7A6E600F5213D0E5FC16C`)
was checked on 14.42 after a full restart. With no saved public server
address, it opened the PS5 keyboard, saved the entered address with mode 0600,
and loaded the Store. Latest, Browse, Search, Cart/Back and a game detail
worked. The same ELF also reached hook ready with an existing address. No
Install press was made in that run.

The same candidate has not been tested on 10.20, 13.20 or 13.60. A 14.23
tester reported that the shop opened and a game installed with it. That
tester had reached the keyboard with an older ELF but hit
`store_origin_save_failed`. Search later showed CE-118307-0 and left the
Store unusable until reboot; Cart and queue have not been confirmed on
14.23. This candidate is the v0.3.0 preview ELF.

### KFCHen navigation candidate

A later Store ELF (SHA-256
`4BCF91871F92861E9986FC4DBC232F4E584C3F607F37E5E07B3A2C55DDDAA876`)
loaded through KFCHen autoload on firmware 13.20. Its Store layout, typed
Search, Cart/Back, and game detail reached Install. The tester reported
smoother tab and Search/Back navigation.
This candidate pins a validated navigation export for routine read-only status
polls; Install authorization still uses the full runtime resolver. The new ELF
has not yet had a live regression check on 10.20 or 14.42. The table above
describes the earlier exact shared ELF, not this candidate.

## What to collect when the Store is blank

The shared runtime family development build writes bounded numeric observations
to `/user/data/KfcStoreProbe/runtime-family-visual.txt`. It includes the
ShellUI PID and generation. Compare those values with
`/data/HomebrewTabRuntime/loaded.pid` and check that the report is newer than
the marker before attributing it to the current run. The report contains no
Store bundle bytes, backend URL, or account details. The
`scripts/read-store-runtime-family.py` reader in the development workspace
performs these checks when FTP is available. This build does not automatically
write the older `session.txt`/`support.txt` compatibility pair.

The published v0.2.0 client has a separate report path. Leave its original
Store open for at least 30 seconds. It writes a bounded `support.txt` with
firmware, installed encrypted bundle hashes, and numeric runtime observations,
plus `visual.txt` stage counters. A new payload run writes `session.txt` and
removes an earlier `support.txt`; the report includes the same non-secret
session marker. Retrieve those files from `/user/data/KfcStoreProbe/` through
FTP. They contain no backend URL, account details, or Store source code.

In **Administration → Consoles**, **Collect compatibility report** can fetch
the older three files from FTP port `2121` and download a redacted ZIP. A
`sessionConsistency=matched` value applies only to a matching
`session.txt`/`support.txt` pair. An absent or stale pair must remain
unverified even if a newer runtime family report exists. The `visual.txt`
counters have no session marker. If an ELF fails before its ShellUI worker
starts, FTP alone cannot establish that old reports describe the current
attempt. Manual FTP remains available if the collector cannot connect.

For the older `support.txt`, `status=render_unverified` is a neutral snapshot. It can also appear when the
Store looks correct, because the client cannot independently verify the
displayed pixels. `status=unsupported` is reserved for a strict observed
loader mismatch. The active Hermes digest is recorded only when the Store
passes a bounded, readable byte array to the RunScript hook. It remains
`unknown` otherwise. If the ELF never starts or ShellUI rejects the native
detours before the Store scene sampler runs, this Store-side report cannot be
created; console startup notifications and loader diagnostics are needed for
that earlier gate.

The older report does not have safe runtime counters for `profile_status`
or `experience_calls`, `experience_resolved`, and `experience_rejected` on an
unknown Store bundle. Those report fields remain `unknown`; a ready backend
catalog or an installed bundle hash must not be used as a substitute.

If those small reports cannot identify the difference, the
[optional Store bundle probe](apps/store-rnps-probe/README.md) can capture the
system and OTA Store bundles separately. It requires a separate deliberate
ELF run. Its decrypted files contain Sony code and should be shared only
through an authorized private channel. Its `result.txt` records the firmware,
file sizes, and SHA-256 hashes without including the bundle bytes.
