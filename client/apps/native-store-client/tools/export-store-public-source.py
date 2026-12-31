"""Export the self-hosted server and native client as a source-only tree.

Usage: python apps/native-store-client/tools/export-store-public-source.py OUT
OUT must not already exist. No games, packages, binaries, credentials, or build
artifacts are copied. External SDK and OnionHEN sources remain dependencies.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
PUBLIC_CLIENT_DIR = "apps/native-store-client"
INTERNAL_CLIENT_DIR = "apps/native-store-client"
TEXT_SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".S", ".inc", ".in",
                 ".cmake", ".js", ".json", ".md", ".py", ".ps1", ".sh",
                 ".txt"}
PRIVATE_IP = re.compile(
    r"\b(?:10\.\d{1,3}\.\d{1,3}\.\d{1,3}|"
    r"192\.168\.\d{1,3}\.\d{1,3}|"
    r"172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3})\b")
SECRET_MARKERS = (
    re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----"),
    re.compile(r"\b(?:ghp_|github_pat_)[A-Za-z0-9_]{20,}\b"),
    re.compile(r"https?://[^\s/:]+:[^\s/@]+@"),
    re.compile(r"\broot:[0-9]{6,}\b"),
)


def sources(client_only: bool = False) -> list[Path]:
    selected: set[Path] = set()

    def add(path: str) -> None:
        source = ROOT / path
        if not source.is_file() or source.is_symlink():
            raise ValueError(f"missing or linked source: {path}")
        selected.add(Path(path))

    def add_tree(path: str, suffixes: set[str]) -> None:
        for source in (ROOT / path).rglob("*"):
            if source.is_symlink():
                raise ValueError(f"linked source in {path}: {source}")
            relative = source.relative_to(ROOT / path)
            if source.is_file() and source.suffix in suffixes and not any(
                    part.startswith(("build", ".")) or part in
                    ("node_modules", "test", "tests", "research")
                    for part in relative.parts[:-1]) and not (
                    source.name.startswith("test_") or ".test." in source.name
                    or ".spec." in source.name or "_test." in source.name):
                add(source.relative_to(ROOT).as_posix())

    if not client_only:
        add_tree("apps/native-store-public/src", {".js"})
        add_tree("apps/native-store-public/web", {".js", ".html", ".css"})
        for path in ("README.md", "NOTICE.md", "LICENSE", ".gitignore", "package.json",
                     "config.example.json", "catalog.example.json"):
            add(f"apps/native-store-public/{path}")
        add_tree("apps/native-store-public/docs/screenshots", {".png"})

    add("apps/native-store-client/CMakeLists.txt")
    add("apps/native-store-client/STORE_PUBLIC_BUILD.md")
    add_tree("apps/native-store-client/cmake", {".cmake"})
    add_tree("apps/native-store-client/source/shellui", TEXT_SUFFIXES)
    for name in ("homebrew_catalog.cpp", "homebrew_catalog.hpp",
                 "homebrew_tab_js.inc", "shape_probe_js.inc",
                 "search_probe_identity.hpp", "store_search_eval_probe.hpp",
                 "store_session_path_probe.hpp",
                 "store_install_navigation_telemetry.cpp",
                 "store_install_navigation_telemetry.hpp",
                 "store_system_openurl_telemetry.cpp",
                 "store_system_openurl_telemetry.hpp",
                 "store_system_navigation_shape_telemetry.cpp",
                 "store_system_navigation_shape_telemetry.hpp"):
        selected.discard(Path("apps/native-store-client/source/shellui") / name)
    add_tree("apps/native-store-client/source/launcher", TEXT_SUFFIXES)
    for path in ("build-store-public.sh", "check_store_public_artifacts.py",
                 "libSceCommonDialog.c", "export-store-public-source.py"):
        add(f"apps/native-store-client/tools/{path}")
    add_tree("apps/kfc-store-broker/include", {".h", ".hpp"})
    add_tree("apps/kfc-store-broker/src", {".c", ".cpp", ".h", ".hpp", ".S"})
    add_tree("apps/kfc-store-broker/resident-helper", {".c", ".cpp", ".h",
                                                       ".hpp", ".py"})
    add_tree("apps/kfc-shop/native/http-installer-helper", {".c", ".h"})
    for path in ("src/server_origin.hpp", "self-updater/self_update_sha256.c",
                 "self-updater/self_update_sha256.h", "tooling/prospero-clang18"):
        add(f"apps/kfc-shop/native/{path}")
    for path in ("build-runtime.js", "full-overlay.js", "package.json",
                 "package-lock.json"):
        add(f"apps/kfc-store-ems/{path}")
    # The runtime-family build resolves its Store helpers by CMake option.
    # Export every source module so the published client can be built with
    # the same options as the console-validated ELF. The tree helper excludes
    # tests, research, generated output, and hidden/local directories.
    add_tree("apps/store-rnps-js-hook", {".js"})
    # These diagnostics are compiled only for private builds. The public
    # CMake profile does not embed either script.
    for name in ("install-navigation-probe.js",
                 "install-navigation-telemetry.js"):
        selected.discard(Path("apps/store-rnps-js-hook") / name)
    add("scripts/prospero-lld-spawn.c")
    add("scripts/invoke-msys2.ps1")
    add("scripts/read-store-runtime-family.py")
    return sorted(selected)


def export(destination: Path, client_only: bool = False) -> dict[str, str]:
    if destination.exists():
        raise ValueError(f"destination already exists: {destination}")
    files = sources(client_only=client_only)
    destination.mkdir(parents=True)
    hashes: dict[str, str] = {}
    for path in files:
        source = ROOT / path
        if path == Path("apps/store-rnps-js-hook/image-adapter.js"):
            override = ROOT / INTERNAL_CLIENT_DIR / "tools/store-public-image-adapter.js"
            if override.is_file():
                source = override
            elif b"configuredOrigin = null" not in source.read_bytes():
                raise ValueError("public image adapter must use the selected origin")
        public_path = Path(path.as_posix().replace(
            INTERNAL_CLIENT_DIR, PUBLIC_CLIENT_DIR, 1))
        target = destination / public_path
        target.parent.mkdir(parents=True, exist_ok=True)
        data = source.read_bytes()
        if source.suffix != ".png":
            text = data.decode("utf-8")
            if path == Path("apps/native-store-client/CMakeLists.txt"):
                old = '"Build only the native Store launcher and ShellUI component" OFF)'
                new = '"Build only the native Store launcher and ShellUI component" ON)'
                if text.count(old) == 1:
                    text = text.replace(old, new)
                elif text.count(new) != 1:
                    raise ValueError("public CMake option could not be selected")
            elif client_only and path == Path(
                    "apps/native-store-client/source/shellui/main.cpp"):
                if "armVisualOnly({categoryId:'%s',origin:'%s'})" not in text:
                    eol = "\r\n" if "\r\n" in text else "\n"
                    old_tail = ("\"throw new Error('image-arm');\"," + eol +
                                "                store_category_id.c_str());")
                    new_tail = ("\"throw new Error('image-arm');\"," + eol +
                                "                store_category_id.c_str(), "
                                "g_store_origin.c_str());")
                    old_arm = "if(!i||!i.armVisualOnly({categoryId:'%s'}))"
                    if (text.count("char arm_image[256];") != 1 or
                            text.count(old_arm) != 1 or
                            text.count(old_tail) != 1):
                        raise ValueError("public image origin arm shape changed")
                    text = text.replace("char arm_image[256];",
                                        "char arm_image[768];")
                    text = text.replace(old_arm,
                        "if(!i||!i.armVisualOnly({categoryId:'%s',origin:'%s'}))")
                    text = text.replace(old_tail, new_tail)
            elif path == Path("apps/native-store-public/package.json"):
                package = json.loads(text)
                package["scripts"] = {"start": "node src/server.js"}
                text = json.dumps(package, indent=2) + "\n"
            elif path == Path("apps/native-store-public/README.md"):
                text = re.sub(
                    r"## (?:Tests and release preparation|Release preparation)\n"
                    r".*?(?=## License and credits)",
                    "## Source release\n\n"
                    "This release contains runtime source, build tools, "
                    "examples, and documentation. Tests, experiment notes, "
                    "binaries, and packages are excluded. The combined "
                    "source exporter creates the backend and native client "
                    "archive together.\n\n",
                    text, flags=re.S)
            elif path == Path("apps/native-store-client/STORE_PUBLIC_BUILD.md"):
                text = re.sub(
                    r"From the repository root in WSL/Linux, run the POSIX host tests:\n"
                    r".*?Then build from the repository root in PowerShell:\n",
                    "Build from the repository root in PowerShell:\n",
                    text, flags=re.S)
                text = re.sub(
                    r"The POSIX host tests need WSL/Linux because CLANG64 lacks the file APIs used\n"
                    r"by ShellUI\. The profile runs portable Python source and\n"
                    r"artifact-guard tests, builds its own HTTP\n",
                    "The profile builds its own HTTP\n", text)
                if client_only:
                    text = text.replace(
                        "The server is the\n  companion `apps/native-store-public` project.",
                        "The server is supplied as a separate backend project.")
                    text = re.sub(
                        r"To create a standalone source tree containing both the server and client,\n"
                        r".*\Z",
                        "This client-only tree can be re-exported with "
                        "`python apps/native-store-client/tools/"
                        "export-store-public-source.py --client-only "
                        "<new-output-directory>`. The backend is distributed "
                        "as a separate source project.\n",
                        text, flags=re.S)
            elif path == Path("apps/native-store-client/tools/build-store-public.sh"):
                text = re.sub(
                    r"# POSIX file-permission/symlink and credential transport tests run under WSL\n"
                    r".*?python3 -m unittest discover -s \"\$project/tests\" \\\n"
                    r"    -p 'test_store_public_\*\.py'\n\n",
                    "# Developer checks ran before this source-only export.\n\n",
                    text, flags=re.S)
                if client_only and 'cp "$out/HomebrewTab.elf" "$out/NativeStore.elf"' not in text:
                    text += ('\n# Keep the public launcher name independent of the legacy CMake target.\n'
                             'cp "$out/HomebrewTab.elf" "$out/NativeStore.elf"\n'
                             'printf "Native Store ELF: %s\\n" "$out/NativeStore.elf"\n')
            if client_only:
                text = text.replace(INTERNAL_CLIENT_DIR, PUBLIC_CLIENT_DIR)
                if path == Path("apps/native-store-client/STORE_PUBLIC_BUILD.md"):
                    text = text.replace(
                        "build-store-public/HomebrewTab.elf",
                        "build-store-public/NativeStore.elf")
            text = PRIVATE_IP.sub(
                "<your-LAN-IP>" if source.suffix == ".md" else "127.0.0.1",
                text)
            if (PRIVATE_IP.search(text) or
                    PRIVATE_IP.search(text.replace("\\.", ".")) or
                    any(p.search(text) for p in SECRET_MARKERS)):
                raise ValueError(f"private address or secret remains in {path}")
            # Git stores public client sources with LF across platforms. Hash
            # those canonical bytes so a fresh checkout matches the manifest.
            data = text.replace("\r\n", "\n").encode("utf-8")
        target.write_bytes(data)
        hashes[public_path.as_posix()] = hashlib.sha256(data).hexdigest()
    license_source = ROOT / "apps/native-store-public/LICENSE"
    if client_only and not license_source.is_file():
        license_source = ROOT / "LICENSE"
    (destination / "LICENSE").write_bytes(license_source.read_bytes())
    (destination / ".gitignore").write_text(
        "# External toolchains and source dependencies\n"
        "/toolchains/\n/references/\n**/node_modules/\n"
        "# Generated outputs and local runtime state\n"
        "**/build*/\n**/.local/\n**/__pycache__/\n**/test/\n**/tests/\n"
        "*.pyc\n/releases/\n"
        "/apps/native-store-public/config.json\n"
        "/apps/native-store-public/catalog.json\n"
        "/apps/native-store-public/data/\n"
        "/apps/native-store-public/media/\n"
        "/apps/native-store-public/packages/\n"
        "*.pkg\n*.elf\n*.o\n*.a\n*.so\n*.dll\n*.exe\n*.log\n",
        encoding="utf-8")
    (destination / "NOTICE.md").write_text(
        "# Source and dependency notices\n\n"
        "This export includes the native Store server and client source with "
        "the accompanying GPLv3 license. File-level SPDX and attribution "
        "notices govern where present; this notice does not relicense "
        "third-party components. It contains no games, PKGs, hostable game "
        "media, ELFs, SDK binaries, or console credentials.\n\n"
        "The client builds against OnionHEN v1.0.0-beta2 source at commit "
        "286de65a797f6420dbb84da1d201704d9c70bf6a and the "
        "[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), "
        "provided separately by the builder. OnionHEN source is available "
        "at https://github.com/aydencharles/onionHEN. The runtime build uses "
        "TypeScript (Apache-2.0) and Terser (BSD-2-Clause) under their own "
        "licenses from package-lock.json. The SDK supplies Jansson (MIT) "
        "and libsodium (ISC); the pinned OnionHEN source supplies cJSON "
        "(MIT). Keep their upstream notices when building or distributing "
        "ELFs. See [the backend dependency notices]"
        "(apps/native-store-public/NOTICE.md) for links and details.\n",
        encoding="utf-8")
    if client_only:
        (destination / "NOTICE.md").write_text(
            "# Native Store client notices\n\n"
            "This source-only client is accompanied by the GPLv3 license. "
            "File-level SPDX and attribution notices govern where present; "
            "this notice does not relicense third-party components. No "
            "games, PKGs, hostable game media, ELFs, SDK binaries, or "
            "console credentials are included.\n\n"
            "The ELF build uses the [PS5 Payload SDK]"
            "(https://github.com/ps5-payload-dev/sdk), pinned [OnionHEN]"
            "(https://github.com/aydencharles/onionHEN) source at commit "
            "286de65a797f6420dbb84da1d201704d9c70bf6a, Jansson (MIT), "
            "libsodium (ISC), cJSON (MIT), TypeScript (Apache-2.0), and "
            "Terser (BSD-2-Clause). These dependencies are supplied by "
            "the builder and retain their own license notices. The PS5 "
            "system runtime is supplied by console firmware, not copied "
            "into this project.\n",
            encoding="utf-8")
        (destination / "README.md").write_text(
            "# Native PlayStation Store client source\n\n"
            "This project builds the ELF that overlays the original PS5 "
            "PlayStation Store with a self-hosted catalog. It needs the "
            "**separately distributed native Store backend**. No games, "
            "PKGs, or hostable game media are included or distributed. "
            "This archive contains source code only; a matching compiled "
            "ELF may be offered as a separate release asset.\n\n"
            "## Quick start\n\n"
            "1. Run the separate backend on a PC or NAS reachable by your "
            "jailbroken PS5. Set its `publicOrigin` to that host's "
            "console-reachable address and add your own authorized catalog.\n"
            "2. Through FTP, put that exact origin on one line in "
            "`/data/kfcstore/server-origin.txt` on the console. Use "
            "an admin-owned directory and file with modes `0700` and "
            "`0600`.\n"
            "3. Download `NativeStore.elf` from the matching compiled client "
            "release asset and load it with your ELF loader on a fresh "
            "console boot.\n"
            "4. Open the original PlayStation Store. Check the catalog, "
            "console ID, tabs, and shelves before trying installs.\n\n"
            "## Build from source (optional)\n\n"
            "If you prefer to compile the ELF, install the external SDK, "
            "pinned OnionHEN source, and build tools listed in the "
            "[client build guide]"
            "(apps/native-store-client/STORE_PUBLIC_BUILD.md). Its "
            "public build command produces `apps/native-store-client/"
            "build-store-public/HomebrewTab.elf`, the same launcher shipped "
            "as `NativeStore.elf` in the binary release.\n\n"
            "The original Store overlay has been observed on firmware "
            "13.20. This public client and the standalone backend have "
            "passed separate host checks but have not yet been live-tested "
            "together on a console. See [NOTICE.md](NOTICE.md) for "
            "dependency credits.\n",
            encoding="utf-8")
        readme_path = destination / "README.md"
        readme_path.write_text(
            readme_path.read_text(encoding="utf-8")
            .replace(INTERNAL_CLIENT_DIR, PUBLIC_CLIENT_DIR)
            .replace("build-store-public/HomebrewTab.elf",
                     "build-store-public/NativeStore.elf"),
            encoding="utf-8")
        (destination / "source-manifest.json").write_bytes(
            (json.dumps({"source_only": True, "client_only": True,
                         "files_sha256": hashes}, indent=2,
                        sort_keys=True) + "\n").encode("utf-8"))
        return hashes
    server_readme = (destination / "apps/native-store-public/README.md").read_text(
        encoding="utf-8")
    server_readme = server_readme.replace(
        "docs/screenshots/", "apps/native-store-public/docs/screenshots/")
    server_readme = server_readme.replace(
        "[NOTICE.md](NOTICE.md)", "[NOTICE.md](apps/native-store-public/NOTICE.md)")
    server_readme = server_readme.replace(
        "companion client repository",
        "[client build guide](apps/native-store-client/STORE_PUBLIC_BUILD.md)")
    (destination / "README.md").write_text(
        "# Self-hosted native PlayStation Store source\n\n"
        "This source-only tree contains the backend and the original PS5 Store "
        "client. No games, PKGs, or hostable game media are included or "
        "distributed. Documentation screenshots show the UI.\n\n"
        "## Quick start\n\n"
        "1. **Prepare a server and console.** Use a PC or NAS that the PS5 "
        "can reach, Node.js 22.13 or newer, and a jailbroken PS5 with an ELF "
        "loader. Bring your own authorized packages and cover images. This "
        "archive contains source code only.\n"
        "2. **Set up the catalog.** In `apps/native-store-public`, copy "
        "`config.example.json` to `config.json` and "
        "`catalog.example.json` to `catalog.json`. Enter your server's LAN "
        "address in `publicOrigin`, set the package and artwork folders, "
        "and add each game's metadata to the catalog. The examples below "
        "show the record format.\n"
        "3. **Start the server.** Set a private "
        "`NATIVE_STORE_ADMIN_TOKEN` of at least 32 characters as described "
        "under Requirements and setup, then run `npm start` from "
        "`apps/native-store-public`. Open "
        "`http://<your-server-address>:4178/api/health` to confirm it is "
        "running (change the port if your config uses another one).\n"
        "4. **Edit the Store.** Open "
        "`http://<your-server-address>:4178/admin` in a browser, enter the "
        "admin token, arrange tabs and shelves, and publish the layout. "
        "New console IDs can be approved automatically; you can change "
        "their groups and speed limit there.\n"
        "5. **Point the console at your server.** Through FTP, create "
        "`/data/kfcstore/server-origin.txt` on the PS5 with the exact "
        "`publicOrigin` on one line, such as "
        "`http://<your-LAN-IP>:4178`. "
        "Use an admin-owned directory and file with modes `0700` and "
        "`0600`. The [client build guide]"
        "(apps/native-store-client/STORE_PUBLIC_BUILD.md) explains "
        "accepted URLs and how to change servers.\n"
        "6. **Load the client.** Download `NativeStore.elf` from the matching "
        "compiled client release and load it through your ELF loader on "
        "a fresh console boot. Building it from source is optional; the "
        "client guide lists the SDK and compiler setup.\n"
        "7. **Open the original PlayStation Store.** Check that the "
        "catalog appears, the console ID is shown, and your published tabs "
        "and shelves load. Confirm package compatibility and available "
        "storage before trying an install. The standalone server and "
        "public ELF have passed separate host checks but have not yet been "
        "live-tested together on a console.\n\n"
        "Server commands below run from `apps/native-store-public`. "
        "The [client build guide]"
        "(apps/native-store-client/STORE_PUBLIC_BUILD.md) explains the "
        "ELF build and console origin setup. The SDK, MSYS2, LLVM 18, and "
        "pinned OnionHEN source are external build dependencies. The public "
        "ELF and standalone backend have passed their own host checks, but "
        "have not been live-tested together on a console.\n\n"
        "## Build and package the combined source\n\n"
        "From the repository root, run the public ELF build as described in "
        "the [client build guide]"
        "(apps/native-store-client/STORE_PUBLIC_BUILD.md). The external "
        "SDK and pinned OnionHEN checkout must be installed at the paths "
        "given there. Configure the backend as described below, then run "
        "`cd apps/native-store-public && npm start`. Return to the repository "
        "root before exporting the combined tree:\n\n"
        "```sh\n"
        "python apps/native-store-client/tools/export-store-public-source.py "
        "releases/native-store-public-source-v0.1.0\n"
        "tar -czf releases/native-store-public-source-v0.1.0.tar.gz "
        "-C releases native-store-public-source-v0.1.0\n"
        "sha256sum releases/native-store-public-source-v0.1.0.tar.gz > "
        "releases/native-store-public-source-v0.1.0.tar.gz.sha256\n"
        "```\n\n"
        "The exporter requires a new destination and writes a "
        "`source-manifest.json` with SHA-256 hashes of the selected source "
        "files. The tarball and adjacent `.sha256` are the reviewable "
        "combined source release. Check that the archive contains the "
        "license, notices, examples, source, and screenshots, with no "
        "PKG, ELF, runtime state, or hostable game media. A backend-only "
        "archive is a separate release and does not include the native "
        "client. Developer unit tests are intentionally absent from this "
        "source distribution; they were run before export.\n\n"
        "## Backend guide\n\n"
        + server_readme,
        encoding="utf-8")
    readme_path = destination / "README.md"
    readme_path.write_text(
        readme_path.read_text(encoding="utf-8")
        .replace(INTERNAL_CLIENT_DIR, PUBLIC_CLIENT_DIR), encoding="utf-8")
    (destination / "source-manifest.json").write_bytes(
        (json.dumps({"source_only": True, "files_sha256": hashes}, indent=2,
                    sort_keys=True) + "\n").encode("utf-8"))
    return hashes


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client-only", action="store_true",
                        help="export a standalone native Store ELF source project")
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    files = export(args.destination.resolve(), client_only=args.client_only)
    print(f"Exported {len(files)} source files to {args.destination}")


if __name__ == "__main__":
    main()
