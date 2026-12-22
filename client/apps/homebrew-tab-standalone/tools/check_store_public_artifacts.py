"""Fail a public Store build if private origins or build markers leak into ELFs."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


PRIVATE_IP = re.compile(
    rb"\b(?:10\.\d{1,3}\.\d{1,3}\.\d{1,3}|"
    rb"192\.168\.\d{1,3}\.\d{1,3}|"
    rb"172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3})\b")
REQUIRED = (b"/user/data/kfcstore", b"server-origin.txt")
UNRELATED = (b"__homebrewTabConfig", b"__homebrewTab")


def verify_artifacts(shell: Path, launcher: Path, helper: Path,
                     broker: Path, installer: Path) -> dict[str, str]:
    artifacts = {
        "shellui": shell,
        "launcher": launcher,
        "resident_helper": helper,
        "broker_archive": broker,
        "http_installer": installer,
    }
    digests: dict[str, str] = {}
    for name, path in artifacts.items():
        blob = path.read_bytes()
        if not blob:
            raise ValueError(f"{name} is empty")
        if name == "broker_archive" and not blob.startswith(b"!<arch>\n"):
            raise ValueError("broker_archive is not an archive")
        if name != "broker_archive" and not blob.startswith(b"\x7fELF"):
            raise ValueError(f"{name} is not an ELF")
        if PRIVATE_IP.search(blob):
            raise ValueError(f"{name} contains a private server literal")
        digests[name] = hashlib.sha256(blob).hexdigest()
    shell_bytes = shell.read_bytes()
    for unrelated in UNRELATED:
        if unrelated in shell_bytes:
            raise ValueError("ShellUI still embeds Homebrew Tab configuration")
    for required in REQUIRED:
        if required not in shell_bytes:
            raise ValueError(f"ShellUI is missing public config marker {required!r}")
    return digests


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("shell", type=Path)
    parser.add_argument("launcher", type=Path)
    parser.add_argument("helper", type=Path)
    parser.add_argument("broker", type=Path)
    parser.add_argument("installer", type=Path)
    parser.add_argument("manifest", type=Path)
    args = parser.parse_args()
    digests = verify_artifacts(args.shell, args.launcher, args.helper,
                               args.broker, args.installer)
    args.manifest.write_text(json.dumps({"public_build": True,
                                         "sha256": digests}, indent=2,
                                        sort_keys=True) + "\n", encoding="utf-8")
    print(f"Public Store artifact scan passed: {args.manifest}")


if __name__ == "__main__":
    main()
