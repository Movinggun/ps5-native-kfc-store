cmake_minimum_required(VERSION 3.20)
project(HomebrewTab C CXX ASM)
option(HOMEBREW_TAB_STORE_PUBLIC_BUILD
  "Build only the native Store launcher and ShellUI component" ON)

# The linked PS5 system libraries resolve by their platform names. Do not
# embed host build paths as an ELF RUNPATH in either payload.
set(CMAKE_SKIP_RPATH TRUE)

# Build only the few process-injection and hook libraries needed by this
# companion payload. The official OnionHEN checkout is an input, not a
# subproject: its HEN/bootstrapper/daemon targets are never added here.
set(ONIONHEN_SOURCE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../references/onionhen-v1-homebrew/source"
    CACHE PATH "Pinned official OnionHEN v1.0.0-beta2 source")
get_filename_component(ONIONHEN_SOURCE_DIR "${ONIONHEN_SOURCE_DIR}" ABSOLUTE)
get_filename_component(ONIONHEN_ROOT "${ONIONHEN_SOURCE_DIR}/.." ABSOLUTE)
set(ONIONHEN_THIRD_PARTY_DIR "${ONIONHEN_ROOT}/third_party")
set(ONIONHEN_PS5_STUB_DIR "${ONIONHEN_SOURCE_DIR}/platform/ps5/stubs")
set(ONIONHEN_OUT_LIB "${CMAKE_BINARY_DIR}/lib")
set(ONIONHEN_GENERATED_INCLUDE_DIR "${CMAKE_BINARY_DIR}/generated/include")
file(MAKE_DIRECTORY "${ONIONHEN_OUT_LIB}" "${CMAKE_BINARY_DIR}/generated")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ONIONHEN_OUT_LIB}")

if(NOT EXISTS "${ONIONHEN_SOURCE_DIR}/cmake/OnionTarget.cmake")
  message(FATAL_ERROR "Missing official OnionHEN beta2 source: ${ONIONHEN_SOURCE_DIR}")
endif()
execute_process(
  COMMAND git -C "${ONIONHEN_ROOT}" rev-parse HEAD
  OUTPUT_VARIABLE _onion_commit
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE _onion_git_status)
if(NOT _onion_git_status EQUAL 0 OR
   NOT _onion_commit STREQUAL "286de65a797f6420dbb84da1d201704d9c70bf6a")
  message(FATAL_ERROR
    "Expected official OnionHEN v1.0.0-beta2 source at 286de65; got ${_onion_commit}")
endif()

include("${ONIONHEN_SOURCE_DIR}/cmake/OnionTarget.cmake")
onion_define_base_targets()

# Catalog parser used by the ShellUI module.
set(_cjson "${ONIONHEN_THIRD_PARTY_DIR}/cjson/cJSON.cpp")
set_source_files_properties("${_cjson}" PROPERTIES
  LANGUAGE C COMPILE_OPTIONS "-Wno-unreachable-code-generic-assoc")
add_library(onion_cjson STATIC "${_cjson}")
onion_configure_library(onion_cjson C_STANDARD 11)
target_include_directories(onion_cjson PUBLIC
  "${ONIONHEN_THIRD_PARTY_DIR}/cjson")

# A small subset of the official libraries is compiled into separate static
# archives. The linker pulls only referenced objects into HomebrewTab.elf.
add_library(onion_x64_reloc STATIC
  "${ONIONHEN_SOURCE_DIR}/libonion_detour/source/hde64.cpp"
  "${ONIONHEN_SOURCE_DIR}/libonion_detour/source/x64_relocator.cpp")
onion_configure_library(onion_x64_reloc C_STANDARD 11 CXX_STANDARD 20
  NO_EXCEPTIONS)
target_include_directories(onion_x64_reloc PUBLIC
  "${ONIONHEN_SOURCE_DIR}/libonion_detour/include")

add_subdirectory("${ONIONHEN_SOURCE_DIR}/libonion_platform"
  "${CMAKE_BINARY_DIR}/onion_platform")
add_subdirectory("${ONIONHEN_SOURCE_DIR}/libonion_proc"
  "${CMAKE_BINARY_DIR}/onion_proc")
add_subdirectory("${ONIONHEN_SOURCE_DIR}/libonion_ipc"
  "${CMAKE_BINARY_DIR}/onion_ipc")
add_subdirectory("${ONIONHEN_SOURCE_DIR}/libonion_detour"
  "${CMAKE_BINARY_DIR}/onion_detour")
add_subdirectory("${ONIONHEN_SOURCE_DIR}/libonion_elfldr"
  "${CMAKE_BINARY_DIR}/onion_elfldr")
add_subdirectory("${ONIONHEN_SOURCE_DIR}/libNineS"
  "${CMAKE_BINARY_DIR}/NineS")

add_subdirectory(source/shellui)

# Assemble the ShellUI ELF into the single ELF sent to the console. The
# generated assembly is rebuilt whenever HomebrewTabShell.elf changes.
set(_embedded_shell "${CMAKE_BINARY_DIR}/generated/embedded_shell.S")
add_custom_command(
  OUTPUT "${_embedded_shell}"
  COMMAND "${CMAKE_COMMAND}"
    "-DINPUT=$<TARGET_FILE:HomebrewTabShell>"
    "-DOUTPUT=${_embedded_shell}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedShell.cmake"
  DEPENDS HomebrewTabShell "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedShell.cmake"
  VERBATIM)

add_executable(HomebrewTab
  source/launcher/main.cpp
  "${_embedded_shell}")
onion_configure_executable(HomebrewTab CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTab.elf")
add_dependencies(HomebrewTab HomebrewTabShell)
target_include_directories(HomebrewTab PRIVATE
  "${ONIONHEN_SOURCE_DIR}/libNineS/include")
target_link_libraries(HomebrewTab PRIVATE
  NineS
  onion_proc
  onion_platform
  kernel_sys)

# The public release must say which remote-injection operation stalled before
# the loader times out. These link-time observers leave OnionHEN's pinned
# injector untouched and only affect this launcher, never the ShellUI module.
if(HOMEBREW_TAB_STORE_PUBLIC_BUILD)
  target_sources(HomebrewTab PRIVATE source/launcher/injection_trace.c)
  foreach(_trace_symbol IN ITEMS inject_elf pt_attach elfldr_load pt_mmap
      pt_copyin pt_mprotect pt_msync pt_call2 pt_detach waitpid)
    target_link_options(HomebrewTab PRIVATE "LINKER:--wrap=${_trace_symbol}")
  endforeach()
endif()

# Standalone diagnostic executables are absent from the public Store profile.
if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD)
# Independent, read-only diagnostic for the OnionHEN ready-marker gate. It
# never links the injector or embeds HomebrewTabShell.
add_executable(HomebrewTabReadyDiag source/diagnostics/ready_diag.cpp)
onion_configure_executable(HomebrewTabReadyDiag CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabReadyDiag.elf")
target_link_libraries(HomebrewTabReadyDiag PRIVATE
  onion_proc
  onion_platform
  kernel_sys)

# Read-only probe for the launcher's /data versus ShellUI /user/data view.
add_executable(HomebrewTabRuntimeDiag source/diagnostics/runtime_dir_diag.cpp)
onion_configure_executable(HomebrewTabRuntimeDiag CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabRuntimeDiag.elf")
target_link_libraries(HomebrewTabRuntimeDiag PRIVATE
  kernel_sys)

# Read only the passive ShellUI query probe, without loading or injecting it.
add_executable(HomebrewTabQueryProbeDiag source/diagnostics/query_probe_diag.cpp)
onion_configure_executable(HomebrewTabQueryProbeDiag CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabQueryProbeDiag.elf")
target_link_libraries(HomebrewTabQueryProbeDiag PRIVATE
  onion_platform
  kernel_sys)

# Inspect only the first 64 bytes of two allowlisted RNPS bundles.
add_executable(HomebrewTabBundleHeaderDiag
  source/diagnostics/rnps_bundle_header_diag.cpp)
onion_configure_executable(HomebrewTabBundleHeaderDiag CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabBundleHeaderDiag.elf")
target_link_libraries(HomebrewTabBundleHeaderDiag PRIVATE
  kernel_sys)

# Read-only loopback query for the app-launched KFC resident helper. This ELF
# neither embeds nor injects HomebrewTabShell, and it cannot submit an install.
add_executable(HomebrewTabResidentStatusDiag
  source/diagnostics/store_resident_status_diag.cpp)
onion_configure_executable(HomebrewTabResidentStatusDiag CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabResidentStatusDiag.elf")
target_link_libraries(HomebrewTabResidentStatusDiag PRIVATE
  StoreResidentClient SceNetCtl kernel_sys
  "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/ps5-payload-sdk/target/lib/crt1.o")
target_link_options(HomebrewTabResidentStatusDiag PRIVATE -nostartfiles)

add_subdirectory(source/diagnostics/mono_dispatch)
endif()
