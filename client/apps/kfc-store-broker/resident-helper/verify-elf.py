#!/usr/bin/env python3
"""Pin the pristine resident ELF and reject missing or duplicate nonce slots."""
import hashlib
import pathlib
import sys

elf = pathlib.Path(sys.argv[1]).read_bytes()
if not elf.startswith(b"\x7fELF") or len(elf) > 32 * 1024 * 1024:
    raise SystemExit("Invalid resident helper ELF")
slot = (b"KFC_STORE_HELPER_NONCE_V1:" + b"0" * 64 + b":END")
if elf.count(slot) != 1:
    raise SystemExit(f"Expected one helper nonce slot, found {elf.count(slot)}")
digest = hashlib.sha256(elf).digest()
header = pathlib.Path(sys.argv[2])
header.write_text("#pragma once\n#include <cstdint>\n\n"
                  "inline constexpr std::uint8_t kfc_resident_helper_sha256[32] = {\n    "
                  + ", ".join(f"0x{byte:02x}" for byte in digest)
                  + "\n};\n", encoding="utf-8")
print(f"Pristine resident helper SHA-256: {digest.hex()}")
