"""Export a source-only Native Store ELF client tree.

Usage: python apps/native-store-client/tools/export-store-public-source.py OUT
OUT must not already exist. The backend is a separate project. No games,
packages, binaries, credentials, test files, or build artifacts are copied.
External SDK and OnionHEN sources remain build dependencies.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
SOURCE_SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".S", ".inc", ".in",
                   ".cmake", ".js", ".json", ".py", ".ps1", ".sh",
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


def sources() -> list[Path]:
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
            if (source.is_file() and source.suffix in suffixes and
                    not any(part.startswith(("build", ".")) or part in
                            ("node_modules", "test", "tests", "research")
                            for part in relative.parts[:-1]) and
                    not (source.name.startswith("test_") or
                         ".test." in source.name or ".spec." in source.name)):
                add(source.relative_to(ROOT).as_posix())

    for path in ("README.md", "NOTICE.md", "LICENSE", ".gitignore",
                 "apps/native-store-client/CMakeLists.txt"):
        add(path)
    add_tree("apps/native-store-client/cmake", {".cmake"})
    add_tree("apps/native-store-client/source/shellui", SOURCE_SUFFIXES)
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
    add_tree("apps/native-store-client/source/launcher", SOURCE_SUFFIXES)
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
    for name in ("adapter", "bgs-adapter", "catalog-adapter",
                 "navigation-adapter", "image-adapter", "utility-adapter",
                 "search-back-adapter", "install-press-observer",
                 "search-action-observer", "search-mailbox-client"):
        add(f"apps/store-rnps-js-hook/{name}.js")
    add("scripts/prospero-lld-spawn.c")
    add("scripts/invoke-msys2.ps1")
    return sorted(selected)


def export(destination: Path) -> dict[str, str]:
    if destination.exists():
        raise ValueError(f"destination already exists: {destination}")
    files = sources()
    destination.mkdir(parents=True)
    hashes: dict[str, str] = {}
    for path in files:
        source = ROOT / path
        target = destination / path
        target.parent.mkdir(parents=True, exist_ok=True)
        text = source.read_text(encoding="utf-8")
        if path == Path("apps/store-rnps-js-hook/image-adapter.js"):
            if "configuredOrigin = null" not in text:
                raise ValueError("public image adapter must use the selected origin")
        elif path == Path("apps/native-store-client/source/shellui/main.cpp"):
            if "armVisualOnly({categoryId:'%s',origin:'%s'})" not in text:
                raise ValueError("public image origin arm is missing")
        elif path == Path("apps/native-store-client/CMakeLists.txt"):
            if '"Build only the native Store launcher and ShellUI component" ON)' not in text:
                raise ValueError("public CMake option is not enabled")
        text = PRIVATE_IP.sub(
            "<your-LAN-IP>" if source.suffix == ".md" else "127.0.0.1", text)
        if (PRIVATE_IP.search(text) or
                PRIVATE_IP.search(text.replace("\\.", ".")) or
                any(pattern.search(text) for pattern in SECRET_MARKERS)):
            raise ValueError(f"private address or secret remains in {path}")
        data = text.encode("utf-8")
        target.write_bytes(data)
        hashes[path.as_posix()] = hashlib.sha256(data).hexdigest()
    (destination / "source-manifest.json").write_text(
        json.dumps({"source_only": True, "client_only": True,
                    "files_sha256": hashes}, indent=2, sort_keys=True) + "\n",
        encoding="utf-8")
    return hashes


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client-only", action="store_true",
                        help="compatibility option; exports are always client-only")
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    files = export(args.destination.resolve())
    print(f"Exported {len(files)} source and documentation files to {args.destination}")


if __name__ == "__main__":
    main()
