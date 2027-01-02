#!/usr/bin/env bash
# Run from MSYS2 CLANG64 through scripts/invoke-msys2.ps1 -UseLlvm18.
# All outputs stay in build-store-public; this script never sends an ELF.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../../.." && pwd)
cd "$root"
sdk=${PS5_PAYLOAD_SDK:-"$root/toolchains/ps5-payload-sdk"}
onion_source=${ONIONHEN_SOURCE_DIR:-"$root/references/onionhen-v1-homebrew/source"}
shop="$root/apps/kfc-shop/native"
http="$shop/http-installer-helper"
broker="$root/apps/kfc-store-broker"
resident="$broker/resident-helper"
project="$root/apps/native-store-client"
out=${NATIVE_STORE_BUILD_DIR:-"$project/build-store-public"}
inputs="$out/inputs"
mkdir -p "$inputs/http" "$inputs/broker" "$inputs/resident" "$inputs/stubs"
export PS5_PAYLOAD_SDK="$sdk"

if [[ ! -f "$sdk/target/user/homebrew/include/jansson.h" ||
      ! -f "$onion_source/CMakeLists.txt" ]]; then
    echo "Missing PS5 SDK or pinned OnionHEN checkout" >&2
    exit 2
fi
node_exe=${NODE_EXE:-}
if [[ -z "$node_exe" ]]; then
  node_exe=$(command -v node.exe || true)
fi
if [[ -z "$node_exe" && -f '/c/Program Files/nodejs/node.exe' ]]; then
  node_exe='/c/Program Files/nodejs/node.exe'
fi
if [[ -z "$node_exe" || ! -f "$node_exe" ]]; then
  echo "Node.js was not found; set NODE_EXE to its node.exe path" >&2
  exit 2
fi
node_for_cmake=$(cygpath -m "$node_exe")
if [[ ! -d "$root/apps/kfc-store-ems/node_modules/terser" ||
      ! -d "$root/apps/kfc-store-ems/node_modules/typescript" ]]; then
    "$node_exe" "$(dirname "$node_exe")/node_modules/npm/bin/npm-cli.js" \
        ci --prefix "$root/apps/kfc-store-ems"
fi

# Developer checks ran before this source-only export.

# Build the transport ELF under this profile rather than updating the native
# Store candidate's helper. This one is embedded into the isolated archive.
PATH="/clang64/bin:$PATH" "$sdk/bin/prospero-clang" \
    -std=c11 -Os -Wall -Wextra -Wno-visibility -DPS5_BUILD -D_BSD_SOURCE \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Wl,--build-id=none \
    -I"$http" -I"$sdk/target/user/homebrew/include" \
    -o "$inputs/http/kfc-http-installer.elf" \
    "$http/main.c" "$http/install_lifecycle.c" \
    "$http/url_policy.c" "$http/title_probe.c" \
    "$http/completion_policy.c" "$http/cancel_policy.c" \
    "$sdk/target/user/homebrew/lib/libjansson.a" \
    -lpthread -ldl -lSceNetCtl -lSceUserService \
    -lSceSystemService -lSceAppInstUtil -lSceNet
"$sdk/bin/prospero-strip" "$inputs/http/kfc-http-installer.elf"

for source in broker transport ps5_backend ps5_helper ps5_session_files; do
    PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
        -std=c++20 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
        -ffunction-sections -fdata-sections \
        -I"$broker/include" -I"$sdk/target/user/homebrew/include" \
        -c "$broker/src/$source.cpp" -o "$inputs/broker/$source.o"
done
PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
    -std=c11 -O2 -Wall -Wextra -Werror \
    -c "$http/url_policy.c" -o "$inputs/broker/url_policy.o"
installer_asm=$(cygpath -m "$inputs/http/kfc-http-installer.elf")
cat > "$inputs/broker/ps5_helper_blob.S" <<EOF
.section .rodata
.balign 16
.global kfc_broker_helper_elf
.global kfc_broker_helper_elf_end
kfc_broker_helper_elf:
.incbin "$installer_asm"
kfc_broker_helper_elf_end:
EOF
PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
    -c "$inputs/broker/ps5_helper_blob.S" \
    -o "$inputs/broker/ps5_helper_blob.o"
broker_archive="$inputs/broker/libkfc-store-broker.a"
llvm-ar rcs "$broker_archive" \
    "$inputs/broker/broker.o" "$inputs/broker/transport.o" \
    "$inputs/broker/ps5_backend.o" "$inputs/broker/ps5_helper.o" \
    "$inputs/broker/ps5_session_files.o" \
    "$inputs/broker/ps5_helper_blob.o" "$inputs/broker/url_policy.o"

for source in main store_queue_snapshot store_saved_snapshot store_guest_preview; do
    PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
        -std=c++20 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
        -ffunction-sections -fdata-sections \
        -DKFC_STORE_DEVICE_INSTALL_ENABLE=1 \
        -DKFC_STORE_DEVICE_INSTALL_SHAPE_ONLY=1 \
        -DKFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT=1 \
        -I"$broker/include" -I"$sdk/target/user/homebrew/include" \
        -c "$resident/$source.cpp" -o "$inputs/resident/$source.o"
done
PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
    -std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
    -I"$broker/include" \
    -c "$broker/src/session_handoff_protocol.c" \
    -o "$inputs/resident/protocol.o"
PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
    -std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
    -c "$shop/self-updater/self_update_sha256.c" \
    -o "$inputs/resident/sha256.o"
helper="$inputs/resident/kfc-resident-store-broker.elf"
PATH="/clang64/bin:$PATH" "$sdk/bin/prospero-clang" \
    -Wl,--gc-sections -Wl,--build-id=none \
    -o "$helper" \
    "$inputs/resident/main.o" "$inputs/resident/store_queue_snapshot.o" \
    "$inputs/resident/store_saved_snapshot.o" \
    "$inputs/resident/store_guest_preview.o" \
    "$inputs/resident/protocol.o" "$inputs/resident/sha256.o" \
    "$broker_archive" \
    "$sdk/target/user/homebrew/lib/libjansson.a" \
    "$sdk/target/user/homebrew/lib/libsodium.a" \
    "$sdk/target/lib/libc++.a" "$sdk/target/lib/libc++abi.a" \
    "$sdk/target/lib/libunwind.a" "$sdk/target/lib/libpthread.a" \
    -L"$sdk/target/lib" -lSceHttp -lSceSsl -lSceNet -lSceNetCtl
"$sdk/bin/prospero-strip" "$helper"
if llvm-readelf -Ws "$helper" | \
    grep -Eq 'UND[[:space:]]+(arc4random_buf|sceNetBind|sceNetListen)([[:space:]]|$)'; then
    echo "Resident helper has an unverified runtime import" >&2
    exit 2
fi
python3 "$resident/verify-elf.py" "$helper" \
    "$inputs/resident/store_broker_helper_digest.hpp"

PS5_PAYLOAD_SDK="$sdk" sh "$shop/tooling/prospero-clang18" \
    -fPIC -c "$project/tools/libSceCommonDialog.c" \
    -o "$inputs/stubs/libSceCommonDialog.o"
ld.lld -m elf_x86_64 --shared -soname libSceCommonDialog.sprx \
    -o "$inputs/stubs/libSceCommonDialog.so" \
    "$inputs/stubs/libSceCommonDialog.o"

"$sdk/bin/prospero-cmake" -S "$project" -B "$out" -G Ninja \
    -D_store_node_executable:FILEPATH="$node_for_cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DHOMEBREW_TAB_STORE_PUBLIC_BUILD=ON \
    -DONIONHEN_SOURCE_DIR="$onion_source" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
    -DPS5_PAYLOAD_SDK="$sdk" \
    -DHOMEBREW_TAB_STORE_BROKER_ARCHIVE="$broker_archive" \
    -DHOMEBREW_TAB_STORE_COMMON_DIALOG_STUB="$inputs/stubs/libSceCommonDialog.so" \
    -DHOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF="$helper" \
    -DHOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER="$inputs/resident/store_broker_helper_digest.hpp" \
    -DHOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_AVAILABILITY_NOTIFICATIONS="${STORE_AVAILABILITY_NOTIFICATIONS:-ON}" \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_LAYOUT_V2_TRANSPORT=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION=OFF \
    -DHOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_TEN20_ACCOUNT_PRIME=OFF \
    -DHOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK=OFF \
    -DHOMEBREW_TAB_ENABLE_STORE_TARGET_RETRY=ON \
    -DHOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK=OFF

# Fail if the intended public compile definition or isolated broker archive
# was silently ignored by the selected CMake profile.
python3 - "$out" "$(cygpath -m "$broker_archive")" <<'PY'
import json
import sys
from pathlib import Path

out = Path(sys.argv[1])
broker_windows = sys.argv[2]
commands = json.loads((out / "compile_commands.json").read_text())
shell = [item for item in commands if item["file"].endswith("/source/shellui/main.cpp")]
if len(shell) != 1 or "-DHBT_STORE_PUBLIC_BUILD=1" not in shell[0]["command"]:
    raise SystemExit("Public ShellUI compile definition is missing")
cache = (out / "CMakeCache.txt").read_text()
if f"HOMEBREW_TAB_STORE_BROKER_ARCHIVE:FILEPATH={broker_windows}" not in cache:
    raise SystemExit("The isolated public broker archive override was ignored")
if "inputs/broker/libkfc-store-broker.a" not in (out / "build.ninja").read_text():
    raise SystemExit("The isolated public broker archive is not linked")
PY

# The PS5 linker wrapper expands objects via cmd.exe. Keep its argument list
# below that limit with the same locally built spawn shim used by build.ps1.
/clang64/bin/cc -Wall -Wextra -Werror -O2 \
    "$root/scripts/prospero-lld-spawn.c" -o "$out/prospero-lld.exe"
PATH="$out:$PATH" cmake --build "$out" --target HomebrewTab --parallel 4

python3 "$project/tools/check_store_public_artifacts.py" \
    "$out/HomebrewTabShell.elf" "$out/HomebrewTab.elf" \
    "$helper" "$broker_archive" "$inputs/http/kfc-http-installer.elf" \
    "$out/store-public-build.json"
printf 'Public Store ELF: %s\n' "$out/HomebrewTab.elf"

# Keep the public launcher name independent of the legacy CMake target.
cp "$out/HomebrewTab.elf" "$out/NativeStore.elf"
printf "Native Store ELF: %s\n" "$out/NativeStore.elf"
