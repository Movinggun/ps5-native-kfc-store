"""Build the public Store profile using native Windows LLVM, without a shell.

Requires a populated PS5 SDK, the pinned OnionHEN source, and npm ci in
apps/kfc-store-ems. No console operations are performed.
"""
from pathlib import Path
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

p = argparse.ArgumentParser(description=__doc__)
for name in ('sdk', 'llvm', 'cmake', 'ninja', 'node', 'onion'):
    p.add_argument('--' + name, required=True, type=Path)
p.add_argument('--diagnostics', action='store_true')
args = p.parse_args()
root = Path(__file__).resolve().parents[3]
sdk, llvm, cmake, ninja, node, onion = (
    getattr(args, name).resolve() for name in ('sdk', 'llvm', 'cmake', 'ninja', 'node', 'onion'))
project = root / 'apps/native-store-client'
out = project / 'build-store-windows'
inputs = out / 'inputs'
for name in ('http', 'broker', 'resident', 'stubs', 'host'):
    (inputs / name).mkdir(parents=True, exist_ok=True)
shop = root / 'apps/kfc-shop/native'
http = shop / 'http-installer-helper'
broker = root / 'apps/kfc-store-broker'
resident = broker / 'resident-helper'
target = sdk / 'target'
homebrew = target / 'user/homebrew'
for file in (homebrew / 'include/jansson.h', homebrew / 'lib/libjansson.a',
             homebrew / 'include/sodium.h', homebrew / 'lib/libsodium.a',
             onion / 'cmake/OnionTarget.cmake', llvm / 'clang.exe', cmake, ninja, node):
    if not file.is_file():
        raise SystemExit('Missing dependency: ' + str(file))

env = os.environ.copy()
env['PS5_PAYLOAD_SDK'] = sdk.as_posix()
env['PATH'] = os.pathsep.join((str(inputs / 'host'), str(llvm), env['PATH']))

def run(*command, capture=False):
    command = [str(x) for x in command]
    result = subprocess.run(command, env=env, cwd=root, check=True,
                            text=True, stdout=subprocess.PIPE if capture else None)
    return result.stdout if capture else None

pin = run('git', '-C', onion.parent, 'rev-parse', 'HEAD', capture=True).strip()
if pin != '286de65a797f6420dbb84da1d201704d9c70bf6a':
    raise SystemExit('Unexpected OnionHEN revision: ' + pin)
version = run(llvm / 'clang.exe', '--version', capture=True)
if not re.search(r'clang version 18\.', version):
    raise SystemExit('This build profile requires LLVM 18')
print('Building with LLVM 18 and pinned OnionHEN libraries', flush=True)
run(llvm / 'clang.exe', '-D_CRT_SECURE_NO_WARNINGS', '-O2',
    root / 'scripts/prospero-lld-spawn.c', '-o', inputs / 'host/prospero-lld.exe')

common = ['--target=x86_64-sie-ps5', '-isysroot', sdk,
          '-isystem', target / 'include', '-fno-stack-protector', '-fno-plt', '-femulated-tls']
deps = ['-L' + str(target / 'lib'), '-L' + str(homebrew / 'lib'),
        '-lc', '-lkernel_web', target / 'lib/crt1.o', '-lSceLibcInternal', '-lSceNet']
def cc(*flags, link=False):
    run(llvm / 'clang.exe', *flags, *common, *(deps if link else []))

installer = inputs / 'http/kfc-http-installer.elf'
cc('-std=c11', '-Os', '-Wall', '-Wextra', '-Wno-visibility', '-DPS5_BUILD', '-D_BSD_SOURCE',
   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections', '-Wl,--build-id=none',
   '-I' + str(http), '-I' + str(homebrew / 'include'), '-o', installer,
   *(http / (s + '.c') for s in ('main', 'install_lifecycle', 'url_policy', 'title_probe',
                                'completion_policy', 'cancel_policy')),
   homebrew / 'lib/libjansson.a', '-lpthread', '-ldl', '-lSceNetCtl', '-lSceUserService',
   '-lSceSystemService', '-lSceAppInstUtil', '-lSceNet', link=True)
run(llvm / 'llvm-strip.exe', installer)

compile_flags = ['-fvisibility-nodllstorageclass=default', '-isystem', target / 'include/c++/v1',
                 '-O2', '-Wall', '-Wextra', '-Werror', '-ffunction-sections', '-fdata-sections']
cxx_flags = ['-std=c++20', '-fno-exceptions', '-fno-rtti',
             '-I' + str(broker / 'include'), '-I' + str(homebrew / 'include')]
broker_objects = []
for name in ('broker', 'transport', 'ps5_backend', 'ps5_helper', 'ps5_session_files'):
    obj = inputs / ('broker/' + name + '.o')
    cc(*compile_flags, *cxx_flags, '-c', broker / ('src/' + name + '.cpp'), '-o', obj)
    broker_objects.append(obj)
policy = inputs / 'broker/url_policy.o'
cc(*compile_flags, '-std=c11', '-c', http / 'url_policy.c', '-o', policy)
blob = inputs / 'broker/ps5_helper_blob.S'
blob.write_text('.section .rodata\n.balign 16\n.global kfc_broker_helper_elf\n'
                '.global kfc_broker_helper_elf_end\nkfc_broker_helper_elf:\n'
                f'.incbin "{installer.as_posix()}"\nkfc_broker_helper_elf_end:\n')
blob_obj = blob.with_suffix('.o')
cc(*compile_flags, '-c', blob, '-o', blob_obj)
archive = inputs / 'broker/libkfc-store-broker.a'
run(llvm / 'llvm-ar.exe', 'rcs', archive, *broker_objects, blob_obj, policy)

resident_objects = []
for name in ('main', 'store_queue_snapshot', 'store_saved_snapshot', 'store_guest_preview'):
    obj = inputs / ('resident/' + name + '.o')
    cc(*compile_flags, *cxx_flags, '-DKFC_STORE_DEVICE_INSTALL_ENABLE=1',
       '-DKFC_STORE_DEVICE_INSTALL_SHAPE_ONLY=1', '-DKFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT=1',
       '-c', resident / (name + '.cpp'), '-o', obj)
    resident_objects.append(obj)
for name, source in (('protocol', broker / 'src/session_handoff_protocol.c'),
                     ('sha256', shop / 'self-updater/self_update_sha256.c')):
    obj = inputs / ('resident/' + name + '.o')
    cc(*compile_flags, '-std=c11', '-I' + str(broker / 'include'), '-c', source, '-o', obj)
    resident_objects.append(obj)
helper = inputs / 'resident/kfc-resident-store-broker.elf'
cc('-Wl,--gc-sections', '-Wl,--build-id=none', '-o', helper, *resident_objects,
   archive, homebrew / 'lib/libjansson.a', homebrew / 'lib/libsodium.a',
   *(target / ('lib/' + lib) for lib in ('libc++.a', 'libc++abi.a', 'libunwind.a', 'libpthread.a')),
   '-lSceHttp', '-lSceSsl', '-lSceNet', '-lSceNetCtl', link=True)
run(llvm / 'llvm-strip.exe', helper)
symbols = run(llvm / 'llvm-readelf.exe', '-Ws', helper, capture=True)
if re.search(r'UND\s+(arc4random_buf|sceNetBind|sceNetListen)(?:\s|$)', symbols):
    raise SystemExit('Resident helper has an unverified runtime import')
digest = inputs / 'resident/store_broker_helper_digest.hpp'
run(sys.executable, resident / 'verify-elf.py', helper, digest)
stub_obj = inputs / 'stubs/libSceCommonDialog.o'
stub = inputs / 'stubs/libSceCommonDialog.so'
cc(*compile_flags, '-fPIC', '-c', project / 'tools/libSceCommonDialog.c', '-o', stub_obj)
run(llvm / 'ld.lld.exe', '-m', 'elf_x86_64', '--shared', '-soname', 'libSceCommonDialog.sprx',
    '-o', stub, stub_obj)

def quote(value):
    return '"' + str(value).replace('\\', '/').replace('"', '\\"') + '"'
flags = ' '.join(quote(x) for x in common)
cxx = '-isystem ' + quote(target / 'include/c++/v1') + ' ' + flags + ' -frtti -fexceptions'
# Both CMake executables explicitly link kernel_sys. Match the SDK wrapper's
# behavior of omitting its default kernel_web when a kernel import is supplied.
libs = ' '.join(quote(x) for x in deps if x != '-lkernel_web')
search = ' '.join(quote('-L' + str(x)) for x in (target / 'lib', homebrew / 'lib'))
toolchain = out / 'windows-ps5.cmake'
toolchain.write_text(f'''set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 9)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER_TARGET x86_64-sie-ps5)
set(CMAKE_CXX_COMPILER_TARGET x86_64-sie-ps5)
set(CMAKE_ASM_COMPILER_TARGET x86_64-sie-ps5)
set(CMAKE_C_COMPILER {quote(llvm / 'clang.exe')})
set(CMAKE_CXX_COMPILER {quote(llvm / 'clang++.exe')})
set(CMAKE_ASM_COMPILER {quote(llvm / 'clang.exe')})
set(CMAKE_AR {quote(llvm / 'llvm-ar.exe')})
set(CMAKE_RANLIB {quote(llvm / 'llvm-ranlib.exe')})
set(CMAKE_OBJCOPY {quote(llvm / 'llvm-objcopy.exe')})
set(CMAKE_C_FLAGS_INIT [=[{flags}]=])
set(CMAKE_CXX_FLAGS_INIT [=[{cxx}]=])
set(CMAKE_ASM_FLAGS_INIT [=[{flags}]=])
set(CMAKE_EXE_LINKER_FLAGS_INIT [=[{search}]=])
set(CMAKE_C_STANDARD_LIBRARIES [=[{libs}]=])
set(CMAKE_CXX_STANDARD_LIBRARIES [=[-lunwind -lc++abi -lc++ {libs}]=])
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_FIND_ROOT_PATH {quote(target)})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
''')
options = {
    'CMAKE_TOOLCHAIN_FILE': toolchain, 'CMAKE_MAKE_PROGRAM': ninja,
    '_store_node_executable:FILEPATH': node, 'CMAKE_BUILD_TYPE': 'Release',
    'ONIONHEN_SOURCE_DIR': onion, 'PS5_PAYLOAD_SDK': sdk,
    'CMAKE_EXPORT_COMPILE_COMMANDS': 'ON', 'HOMEBREW_TAB_STORE_PUBLIC_BUILD': 'ON',
    'HOMEBREW_TAB_STORE_DIAGNOSTICS': 'ON' if args.diagnostics else 'OFF',
    'HOMEBREW_TAB_STORE_BROKER_ARCHIVE': archive,
    'HOMEBREW_TAB_STORE_COMMON_DIALOG_STUB': stub,
    'HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF': helper,
    'HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER': digest,
    'HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION': 'OFF',
}
# Follow the canonical public profile as upstream adds runtime-family options.
profile = (project / 'tools/build-store-public.sh').read_text()
feature_options = dict(re.findall(
    r'-D(HOMEBREW_TAB_ENABLE_STORE_[A-Z0-9_]+)=(ON|OFF)\b', profile))
if not feature_options or feature_options.get(
        'HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL') != 'ON':
    raise SystemExit('Cannot read the public Store feature profile')
options.update(feature_options)
run(cmake, '--fresh', '-S', project, '-B', out, '-G', 'Ninja',
    *(f'-D{k}={v.as_posix() if isinstance(v, Path) else v}' for k, v in options.items()))
commands = json.loads((out / 'compile_commands.json').read_text())
shell = [x for x in commands if x['file'].replace('\\', '/').endswith('/source/shellui/main.cpp')]
if len(shell) != 1 or '-DHBT_STORE_PUBLIC_BUILD=1' not in shell[0]['command']:
    raise SystemExit('Public ShellUI compile definition is missing')
if args.diagnostics and '-DHBT_STORE_DIAGNOSTICS=1' not in shell[0]['command']:
    raise SystemExit('Store diagnostic compile definition is missing')
if archive.as_posix() not in (out / 'CMakeCache.txt').read_text():
    raise SystemExit('The isolated public broker archive override was ignored')
run(cmake, '--build', out, '--target', 'HomebrewTab', '--parallel', '4')
for elf in (out / 'HomebrewTab.elf', out / 'HomebrewTabShell.elf'):
    dynamic = run(llvm / 'llvm-readelf.exe', '-d', elf, capture=True)
    needed = re.findall(r'\(NEEDED\).*?\[([^\]]+)\]', dynamic)
    if 'libkernel_sys.sprx' not in needed or 'libkernel_sys.so' in needed:
        raise SystemExit(f'{elf.name} selected an incompatible kernel import: {needed}')
run(sys.executable, project / 'tools/check_store_public_artifacts.py',
    out / 'HomebrewTabShell.elf', out / 'HomebrewTab.elf', helper, archive, installer,
    out / 'store-public-build.json')
shutil.copy2(out / 'HomebrewTab.elf', out / 'NativeStore.elf')
print('Native Store ELF:', out / 'NativeStore.elf')
