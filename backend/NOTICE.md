# Credits and third-party notices

This standalone backend uses Node.js and [sharp](https://sharp.pixelplumbing.com/)
for verified image decoding and local cover/hero variants. Sharp is licensed
under Apache-2.0; its packaged native dependencies carry their own notices.
The administrator page uses [React](https://react.dev/) and React DOM (MIT)
and [Lucide React](https://lucide.dev/) (ISC). Its source is built with
[Vite](https://vite.dev/) (MIT), [TypeScript](https://www.typescriptlang.org/)
(Apache-2.0), and the Vite React plugin (MIT). The source archive includes
the admin source and compiled web assets, but no game images or PKGs.
The `store-ems-projection.js`, `store-projection.js`, `native-store-layout.js`, and
`native-store-layout-v2.js` modules were extracted from the KFC Shop server in
the same workspace. The project source is distributed under GPL-3.0 in
`LICENSE`.

The admin interface, source management, Windows download pacing and PS4
metadata improvements incorporate work and ideas from
[ElNino-Devs' fork](https://github.com/ElNino-Devs/ps5-native-kfc-store-14xx/tree/6921bd79548525f1cae3aa698f73853a5fae2383).
The integration retains this server's own authentication, authorization,
resumable transfer handling and catalog publication rules.

The PKG scanner and metadata reader are adapted from the KFC Shop backend in
this workspace. Their PS4 and PS5 package table parsing draws on the published
[PKG Viewer parser](https://github.com/Loopayeh/pkg-viewer) and
[PS5 PKG Manager parser](https://github.com/itsPLK/ps5-pkg-manager/blob/main/src/pkg_parser.c).
Those tools are credited as technical references; no game packages or media
from them are bundled with this backend.

The companion native ELF source is built separately. Its build profile uses
these upstream components; they are **build dependencies, not games or packages
distributed by this server**:

| Component | Use and license notice |
| --- | --- |
| [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) | Headers, runtime support, and system-library interfaces for the ELF. The SDK is GPL-3.0-or-later except files carrying their own notices, including FreeBSD-derived headers. The toolchain is not included in this server source archive. |
| [OnionHEN](https://github.com/aydencharles/onionHEN) | The pinned source supplies utility libraries to the companion build. Its bootstrapper, daemon, exploit, and complete application are not bundled. OnionHEN's source is GPL-3.0; retain its own license and notices when building or distributing derivative binaries. |
| [Jansson](https://github.com/akheron/jansson) | JSON parsing in the native broker and resident helper, statically linked from the SDK's homebrew port. MIT license. |
| [libsodium](https://github.com/jedisct1/libsodium) | Native randomness and cryptographic primitives, statically linked from the SDK's homebrew port. ISC license. |
| [cJSON](https://github.com/DaveGamble/cJSON) | JSON parsing in the ShellUI component, compiled from the pinned OnionHEN source. MIT license; copyright 2009–2017 Dave Gamble and cJSON contributors. |
| PS5 system runtime and Mono | The client resolves services and Mono methods supplied by the console firmware at runtime. No Sony system runtime, Mono binary, or firmware file is copied into this server project. |

The companion ELF build's exact inputs, source pins, build flags, and artifact
hashes belong in its own release manifest. Anyone distributing an ELF should
review the linked libraries and carry their full required notices with that
binary. This backend archive contains only its own GPL-3.0 license and source.
