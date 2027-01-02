// SPDX-License-Identifier: GPL-3.0-or-later
// A small ShellUI companion with guarded Mono detours, no HEN bootstrapper.
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
#include "homebrew_catalog.hpp"
#endif
#include "home_reload_gate.hpp"
#include "query_probe.hpp"
#include "query_rewrite.hpp"
#include "shape_probe.hpp"
#include "store_target_retry.hpp"
#include "kfchen_broker_client.hpp"
#include "store_helper_start_policy.hpp"
#include "store_helper_launcher_report.hpp"
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#include "executor_name_probe.hpp"
#include "store_executor_name.hpp"
#include "store_executor_prelude_gate.hpp"
#include "store_run_arg.hpp"
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
#include "ten20_bundle_gate.hpp"
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
#include "native_capability_status.hpp"
#include "native_cached_route_status.hpp"
#include "native_category_status.hpp"
#include "native_cart_status.hpp"
#include "native_stock_catalog_status.hpp"
#include "native_account_stage_status.hpp"
#include "native_diagnostic_detail_status.hpp"
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
#include "native_detail_wait_status.hpp"
#include "native_lifecycle_trace_status.hpp"
#endif
#include "native_discovery_status.hpp"
#include "native_relation_status.hpp"
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
#include "native_dynamic_action_status.hpp"
#include "native_dynamic_late_factory_status.hpp"
#endif
#endif
#if defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT
#include "store_bundle_support_runtime.hpp"
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
#include "store_firmware_route.hpp"
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
#include "store_launch_notification.hpp"
#include "store_runtime_family_route.hpp"
#include "store_runtime_family_public_state.hpp"
#include "store_runtime_public_feed_status.hpp"
#endif
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
#include "store_ui_update_probe.hpp"
#endif
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
#include "mono_pinned_object_set.hpp"
#endif
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
#include "store_ui_scene_challenge.hpp"
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
#include "search_probe_identity.hpp"
#endif
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#include "store_hbc_identity.hpp"
#else
#include "../../../store-rnps-probe/active_hbc_identity.hpp"
#endif
#include "../../../kfc-shop/native/self-updater/self_update_sha256.h"
#endif
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE)
#include "store_diagnostic_executor_counts.hpp"
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
#include "store_hbc_identity.hpp"
#include "store_system_experience_status.hpp"
#include "store_bgs_timing_status.hpp"
#include "../../../kfc-shop/native/self-updater/self_update_sha256.h"
#endif
#include "store_session_probe.hpp"
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
#include "store_session_path_probe.hpp"
#endif
#if defined(HBT_STORE_NATIVE_FOCUS_PROBE) && HBT_STORE_NATIVE_FOCUS_PROBE
#include "store_native_focus_probe.hpp"
#include "store_native_focus_relation.hpp"
#endif
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
#include "mono_pinned_object_set.hpp"
#include "store_native_scene_probe.hpp"
#endif
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#include "store_visual_probe.hpp"
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
#include "store_live_visual.hpp"
#if (defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK) || \
    (defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN) || \
    (defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE)
#include "store_live_visual_loopback.hpp"
#endif
#endif
#if (!defined(HBT_STORE_RESIDENT_VISUAL) || !HBT_STORE_RESIDENT_VISUAL) && \
    (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY)
#include "store_visual_hash.hpp"
#endif
#include "store_visual_status.hpp"
#endif
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
#include "store_search_back_telemetry.hpp"
#endif
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
#include "store_resident_client.hpp"
#include "store_periodic_resident_reader.hpp"
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
#include "store_resident_launcher.hpp"
#include "store_resident_helper_liveness.hpp"
#include "store_periodic_refresh_due.hpp"
#endif
extern "C" int sceNetInit(void);
extern "C" int sceNetCtlInit(void);
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
#include "store_install_bridge.hpp"
#include "store_press_message_channel.hpp"
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
#include "store_install_scene_foreground.hpp"
#endif
#include "store_resident_private_key.hpp"
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
#include "store_install_runtime_coordinator.hpp"
#endif
#endif
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
#include "store_system_openurl_telemetry.hpp"
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
#include "store_system_navigation_shape_telemetry.hpp"
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#include "store_native_login.hpp"
#include "store_native_login_adapters.hpp"
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#include "store_public_origin.hpp"
#endif
#include "store_native_login_helper.hpp"
#include "store_native_login_ime_ps5.hpp"
#include "store_native_login_press.hpp"
#include "store_native_login_policy.hpp"
#include "store_native_search.hpp"
#include "store_native_search_press.hpp"
#include "store_delayed_readiness.hpp"
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
#include "store_search_eval_probe.hpp"
#endif
#include "store_search_diagnostic.hpp"
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
#include "store_install_navigation_telemetry.hpp"
#endif
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
#include "store_search_mailbox.hpp"
#include "store_search_loopback.hpp"
#include "store_search_mailbox_status.hpp"
#endif
#include "../../../kfc-store-broker/include/ps5_transport.hpp"
#include <sodium.h>
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
#include "store_native_login_adapters.hpp"
#include "store_public_origin.hpp"
#include <sodium.h>
#endif
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
#include <sodium.h>
#endif

#include <onion/detour.h>
#include <onion/log.h>
#include <onion/proc.h>
#include <onion/proc_dmap.h>
#include <onion/proc_query.h>
#include <ps5/kernel.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <mutex>
#include <signal.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN) && \
    (!defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) || \
     !HBT_STORE_TEN20_EXPERIENCE_PROBE) && \
    (!defined(HBT_STORE_TEN20_VISUAL_SMOKE) || \
     !HBT_STORE_TEN20_VISUAL_SMOKE) && \
    (!defined(HBT_STORE_TEN20_DYNAMIC_SCENE) || \
     !HBT_STORE_TEN20_DYNAMIC_SCENE)
#error Public Store build requires the native account/status channel
#endif

// libonion_detour expects this variable, not a function symbol.
int (*sceKernelMprotect)(void *, size_t, int) = nullptr;
bool has_hv_bypass = false;

#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
struct StoreSystemSwVersion {
  std::uint64_t pad0;
  char version_str[0x1c];
  std::uint32_t version;
  std::uint64_t pad1;
};
extern "C" int sceKernelGetProsperoSystemSwVersion(StoreSystemSwVersion *);
#endif

namespace {

struct MonoDomain;
struct MonoThread;
struct MonoAssembly;
struct MonoImage;
struct MonoClass;
struct MonoClassField;
struct MonoType;
struct MonoMethod;
struct MonoMethodSignature;
struct MonoObject;
struct MonoString;

constexpr const char *kDir = "/user/data/HomebrewTabRuntime";
constexpr const char *kMarker = "/user/data/HomebrewTabRuntime/loaded.pid";
constexpr const char *kStatus = "/user/data/HomebrewTabRuntime/status.txt";
constexpr const char *kDisabled = "/user/data/HomebrewTab/disabled";
constexpr const char *kEnableAutoReload =
    "/user/data/HomebrewTab/enable_auto_reload";
constexpr const char *kProbeReport =
    "/user/data/HomebrewTabRuntime/query-probe.txt";
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
constexpr const char *kStoreProbeDir = "/user/data/KfcStoreProbe";
constexpr const char *kStoreExecutorReport =
    "/user/data/KfcStoreProbe/executor.txt";
constexpr const char *kExecutorNamesReport =
    "/user/data/KfcStoreProbe/executor-names.txt";
constexpr const char *kStoreSessionReport =
    "/user/data/KfcStoreProbe/session-probe.txt";
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
constexpr const char *kStoreUiUpdateReport =
    "/user/data/KfcStoreProbe/ui-scene.txt";
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE && \
    (!defined(HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH) || !HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH)
constexpr const char *kStoreUiSceneEnableRequest =
    "/user/data/KfcStoreProbe/ui-scene-enable.request";
#endif
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
constexpr const char *kStoreSessionPathsRequest =
    "/user/data/KfcStoreProbe/session-paths.request";
constexpr const char *kStoreSessionPathsReport =
    "/user/data/KfcStoreProbe/session-paths.txt";
#endif
#if defined(HBT_STORE_NATIVE_FOCUS_PROBE) && HBT_STORE_NATIVE_FOCUS_PROBE
constexpr const char *kStoreNativeFocusRequest =
    "/user/data/KfcStoreProbe/focus-phase.request";
constexpr const char *kStoreNativeFocusReport =
    "/user/data/KfcStoreProbe/focus.txt";
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
constexpr const char *kStoreNativeSceneReport =
    "/user/data/KfcStoreProbe/scene.txt";
#endif
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
constexpr const char *kStoreSearchReport =
    "/user/data/KfcStoreProbe/search-transport.txt";
#endif
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if (!defined(HBT_STORE_RESIDENT_VISUAL) || !HBT_STORE_RESIDENT_VISUAL) && \
    (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY)
constexpr const char *kStoreVisualSnapshot =
    "/user/data/KfcStoreProbe/store-safe.json";
#endif
constexpr const char *kStoreVisualReport =
    "/user/data/KfcStoreProbe/visual.txt";
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
constexpr const char *kStoreCtaProbeReport =
    "/user/data/KfcStoreProbe/install-cta.txt";
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
constexpr const char *kStoreSystemOpenUrlReport =
    "/user/data/KfcStoreProbe/system-openurl.txt";
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
constexpr const char *kStoreSystemNavigationShapeReport =
    "/user/data/KfcStoreProbe/system-navigation-shape.txt";
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
constexpr const char *kStoreNativeLoginReport =
    "/user/data/KfcStoreProbe/native-login.txt";
constexpr const char *kStoreNativeSearchReport =
    "/user/data/KfcStoreProbe/native-search.txt";
#endif
#endif
#endif
constexpr int kCustomLimit = 7780;

using GetRootDomain = MonoDomain *(*)();
using DomainGet = MonoDomain *(*)();
using ThreadAttach = MonoThread *(*)(MonoDomain *);
using ThreadCurrent = MonoThread *(*)();
using ThreadDetach = void (*)(MonoThread *);
using OpenAssembly = MonoAssembly *(*)(MonoDomain *, const char *);
using AssemblyImage = MonoImage *(*)(MonoAssembly *);
using ClassFromName = MonoClass *(*)(MonoImage *, const char *, const char *);
using ClassParent = MonoClass *(*)(MonoClass *);
using MethodFromName = MonoMethod *(*)(MonoClass *, const char *, int);
using CompileMethod = uint64_t (*)(MonoMethod *);
using MethodSignature = MonoMethodSignature *(*)(MonoMethod *);
using MethodGetFlags = uint32_t (*)(MonoMethod *, uint32_t *);
using SignatureParamCount = uint32_t (*)(MonoMethodSignature *);
using SignatureGetParam = MonoType *(*)(MonoMethodSignature *, void **);
using SignatureReturnType = MonoType *(*)(MonoMethodSignature *);
using ObjectClass = MonoClass *(*)(MonoObject *);
using ClassGetName = const char *(*)(MonoClass *);
using FieldFromName = MonoClassField *(*)(MonoClass *, const char *);
using FieldGetType = MonoType *(*)(MonoClassField *);
using TypeGetName = char *(*)(MonoType *);
using FieldGetValue = void (*)(MonoObject *, MonoClassField *, void *);
using RuntimeInvoke = MonoObject *(*)(MonoMethod *, void *, void **, MonoObject **);
using StringNew = MonoString *(*)(MonoDomain *, const char *);
using StringToUtf8 = char *(*)(MonoString *);
using ObjectToString = MonoString *(*)(MonoObject *, MonoObject **);
using MonoFree = void (*)(void *);
using TypeGetType = int (*)(MonoType *);
using StringLength = int (*)(MonoString *);
using StringChars = uint16_t *(*)(MonoString *);
using ClassFromMonoType = MonoClass *(*)(MonoType *);
using ClassIsEnum = int (*)(MonoClass *);
using ClassValueSize = int32_t (*)(MonoClass *, uint32_t *);
using GcHandleNew = std::uint32_t (*)(MonoObject *, int);
using GcHandleNewWeakref = std::uint32_t (*)(MonoObject *, int);
using GcHandleGetTarget = MonoObject *(*)(std::uint32_t);
using GcHandleFree = void (*)(std::uint32_t);
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL)) || \
    (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY)
using ClassGetType = MonoType *(*)(MonoClass *);
using ArrayLength = std::uintptr_t (*)(MonoObject *);
using ArrayAddrWithSize = char *(*)(MonoObject *, int, std::uintptr_t);
#endif

struct MonoApi {
  GetRootDomain root = nullptr;
  DomainGet domain = nullptr;
  ThreadAttach attach = nullptr;
  ThreadCurrent thread_current = nullptr; // optional scene-reader thread guard
  ThreadDetach detach = nullptr; // optional scene-reader thread guard
  OpenAssembly open = nullptr;
  AssemblyImage image = nullptr;
  ClassFromName klass = nullptr;
  ClassParent parent = nullptr;
  MethodFromName method = nullptr;
  CompileMethod compile = nullptr;
  MethodSignature method_signature = nullptr;
  MethodGetFlags method_flags = nullptr;
  SignatureParamCount param_count = nullptr;
  SignatureGetParam param = nullptr;
  SignatureReturnType return_type = nullptr;
  ObjectClass object_class = nullptr;
  ClassGetName class_name = nullptr; // optional, fixed exception categories only
  FieldFromName field = nullptr;
  FieldGetType field_type = nullptr;
  TypeGetName type_name = nullptr;
  FieldGetValue field_value = nullptr;
  RuntimeInvoke invoke = nullptr;
  StringNew string_new = nullptr;
  StringToUtf8 utf8 = nullptr;
  ObjectToString object_to_string = nullptr; // optional read-only scene probe
  MonoFree free = nullptr;
  TypeGetType type_code = nullptr; // optional diagnostic API
  StringLength string_length = nullptr; // optional diagnostic API
  StringChars string_chars = nullptr; // optional diagnostic API
  ClassFromMonoType class_from_type = nullptr; // optional probe metadata
  ClassIsEnum class_is_enum = nullptr; // optional probe metadata
  ClassValueSize class_value_size = nullptr; // optional probe metadata
  GcHandleNew gchandle_new = nullptr;
  GcHandleNewWeakref gchandle_new_weakref = nullptr; // diagnostic only
  GcHandleGetTarget gchandle_get_target = nullptr;
  GcHandleFree gchandle_free = nullptr;
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL)) || \
    (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY)
  ClassGetType class_get_type = nullptr; // optional HBC identity gate
  ArrayLength array_length = nullptr;
  ArrayAddrWithSize array_addr_with_size = nullptr;
#endif
};
MonoApi g_mono;
MonoDomain *g_root = nullptr;
MonoClass *g_executor = nullptr;
MonoMethod *g_get_name = nullptr;
MonoMethod *g_eval = nullptr;
MonoClassField *g_content_limit = nullptr;
MonoClassField *g_probe_space_field = nullptr;
MonoClassField *g_probe_switcher_field = nullptr;
int g_probe_space_type = -1;
int g_probe_switcher_type = -1;
homebrew_tab::QueryProbe g_query_probe;
homebrew_tab::ShapeProbe g_shape_probe;
uint64_t g_probe_generation = 0;
std::atomic<bool> g_shape_bridge_armed{false};
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
homebrew_tab::StoreUiUpdateProbe g_store_ui_update_probe;
std::uint32_t g_store_ui_update_firmware = 0;
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
MonoMethod *g_store_ui_focused_scene = nullptr;
std::atomic_flag g_store_ui_scene_sampling = ATOMIC_FLAG_INIT;
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
homebrew_tab::StoreUiSceneChallengeForeground g_store_ui_scene_foreground;
std::atomic<std::uint32_t> g_store_ui_install_latch_status{0};
#if defined(HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH) && HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH
std::atomic<std::uint64_t> g_store_ui_hook_generation{0};
#endif
#endif
#endif
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
// Exactly one mutable marker in the experimental ShellUI ELF. A future
// verified app handoff may patch it; the current build consumes and scrubs it
// at startup, and deliberately has no active-HBC byte provider to arm installs.
char g_store_action_slot[] = KFC_HANDOFF_SHELL_ACTION_SLOT;
homebrew_tab::StoreInstallBridge g_store_install_bridge;
homebrew_tab::StorePressMessageChannel g_store_press_channel;
homebrew_tab::StoreResidentPrivateKey g_store_install_private_key;
std::atomic<bool> g_store_install_private_key_ready{false};
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
// The native worker publishes complete, immutable JS for one bridge epoch.
// RunScript copies it under the mutex, then evaluates only on the Store UI
// thread after a fresh native scene check. No bridge state is read by that
// thread because the bridge itself is worker-owned.
struct StoreInstallUiScripts {
  std::uint64_t epoch = 0;
  std::string observer_arm_js;
  std::string observer_arm_json;
  std::string display_status_js;
};
std::mutex g_store_install_ui_scripts_mutex;
StoreInstallUiScripts g_store_install_ui_scripts;
std::atomic<std::uint64_t> g_store_install_ui_epoch{0};
// Only the exact capability/epoch-bound observer marker may set this. The
// worker consumes it and performs its own fresh Store scene check.
std::atomic<std::uint64_t> g_store_install_observer_ready_epoch{0};
std::atomic<unsigned> g_store_install_activation_attempts{0};
std::atomic<unsigned> g_store_install_activation_outcome{0};
std::atomic<unsigned> g_store_install_first_activation_outcome{0};
std::atomic<int> g_store_install_observer_eval{0};
std::atomic<int> g_store_install_observer_arm_eval{0};
std::atomic<int> g_store_install_observer_replay_eval{0};
// 9 means this Store prelude has not reported a replay outcome.
std::atomic<unsigned> g_store_install_observer_replay_outcome{9};
std::atomic<int> g_store_install_display_status_eval{0};
std::atomic<int> g_store_install_observer_status_eval{0};
std::atomic<int> g_store_install_observer_ready_eval{0};
std::atomic<int> g_store_install_ui_pre_bgs_scene{0};
int current_install_scene_code();
#endif
#endif
std::atomic<uint64_t> g_shape_install_ms{0};
std::atomic<uint64_t> g_shape_library_ms{0};
std::vector<std::string> g_ids;
std::string g_config_js;
std::mutex g_catalog_mutex;
// A full-visual Store build can continue without touching the unrelated Home
// row query when that query target cannot be safely patched on this boot.
std::atomic<bool> g_store_only_hook{false};
std::atomic<bool> g_home_evaluated{false};
std::atomic<bool> g_query_rejection_reported{false};
#if (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL) || \
    (defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED)
// Changed before a new public account projection is published. The verified
// Store prelude skips account priming when this changes during its snapshot.
std::atomic<unsigned> g_store_account_epoch{0};
std::atomic<unsigned> g_store_queue_revision{0};
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
std::atomic<bool> g_store_executor_ready{false};
std::atomic<bool> g_store_eval_succeeded{false};
std::atomic<bool> g_store_pre_fetch_check{false};
std::atomic<bool> g_store_post_fetch_check{false};
std::atomic<bool> g_store_post_promise_check{false};
std::atomic<bool> g_store_post_response_check{false};
std::atomic<bool> g_run_script_armed{false};
char g_store_executor_name[257] = {};
homebrew_tab::ExecutorNameProbe g_executor_names;
homebrew_tab::StoreExecutorPreludeGate g_store_prelude_gate;
homebrew_tab::StoreRunArg g_store_run_arg;
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE)
homebrew_tab::StoreDiagnosticExecutorCounts g_diagnostic_executor_counts;
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
// 0 = not attempted, 1 = written, 2 = failed. Unsigned values survive the
// redacted support ZIP's numeric-only sanitizer.
std::atomic<int> g_diagnostic_support_write_result{0};
std::atomic<int> g_diagnostic_support_errno_hint{0};
#endif
#endif
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
std::array<std::atomic<unsigned>, 55> g_ten20_experience_values{};
std::atomic<unsigned> g_ten20_experience_revision{0};
std::atomic<unsigned> g_ten20_experience_eval{0};
#endif
#if (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)
std::array<std::atomic<unsigned>, 14> g_ten20_smoke_values{};
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
std::array<std::atomic<unsigned>, 9> g_ten20_route_values{};
#endif
std::atomic<unsigned> g_ten20_smoke_revision{0};
std::atomic<unsigned> g_ten20_smoke_eval{0};
std::atomic<unsigned> g_ten20_smoke_model_eval{0};
std::atomic<unsigned> g_ten20_smoke_hook_eval{0};
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
std::array<std::atomic<unsigned>, 21> g_ten20_native_seed_values{};
std::atomic<unsigned> g_ten20_native_seed_revision{0};
// A queue projection is evaluated only from the verified Store RunScript
// callback. The worker never invokes Mono EvalScript.
std::atomic<unsigned> g_native_queue_prime_eval{0};
std::atomic<unsigned> g_native_queue_prime_ready{0};
std::atomic<unsigned> g_native_queue_prime_revision{0};
std::atomic<unsigned> g_native_queue_prime_epoch{0};
// Weak handles let a bounded diagnostic distinguish repeated RunScript on
// one Store executor from distinct managed executors without retaining old
// Store realms or writing object addresses to a public report.
std::mutex g_native_executor_identity_mutex;
std::array<std::uint32_t, 4> g_native_executor_weak_handles{};
std::array<unsigned, 4> g_native_executor_ordinals{};
unsigned g_native_executor_next_slot = 0;
unsigned g_native_executor_next_ordinal = 0;
unsigned g_native_executor_last_ordinal = 0;
std::atomic<unsigned> g_native_executor_current_ordinal{0};
std::atomic<unsigned> g_native_executor_previous_ordinal{0};
std::atomic<unsigned> g_native_executor_same_previous{0};
std::atomic<unsigned> g_native_executor_distinct_seen{0};
std::atomic<unsigned> g_native_executor_identity_status{0};
std::atomic<unsigned> g_native_executor_identity_revision{0};
std::array<std::atomic<unsigned>, 9> g_native_search_flow_values{};
std::atomic<unsigned> g_native_search_flow_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeCachedRouteStatusFields> g_native_cached_route_values{};
std::atomic<unsigned> g_native_cached_route_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeCategoryStatusFields> g_native_category_values{};
std::atomic<unsigned> g_native_category_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeCartStatusFields> g_native_cart_values{};
std::atomic<unsigned> g_native_cart_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeStockCatalogStatusFields>
    g_native_stock_catalog_values{};
std::atomic<unsigned> g_native_stock_catalog_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeAccountStageStatusFields>
    g_native_account_stage_values{};
std::atomic<unsigned> g_native_account_stage_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiagnosticDetailStatusFields>
    g_native_select_detail_values{};
std::atomic<unsigned> g_native_select_detail_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiagnosticDetailStatusFields>
    g_native_account_detail_values{};
std::atomic<unsigned> g_native_account_detail_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiagnosticDetailStatusFields>
    g_native_install_detail_values{};
std::atomic<unsigned> g_native_install_detail_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiagnosticDetailStatusFields>
    g_native_install_poll_values{};
std::atomic<unsigned> g_native_install_poll_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiagnosticDetailStatusFields>
    g_native_install_press_values{};
std::atomic<unsigned> g_native_install_press_revision{0};
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDetailWaitStatusFields>
    g_native_detail_wait_values{};
std::atomic<unsigned> g_native_detail_wait_revision{0};
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeLifecycleTraceFields>
    g_native_lifecycle_trace_values{};
std::atomic<unsigned> g_native_lifecycle_trace_revision{0};
#endif
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeCapabilityStatusFields> g_native_capability_values{};
std::atomic<unsigned> g_native_capability_revision{0};
std::atomic<unsigned> g_native_capability_eval{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDiscoveryStatusFields> g_native_discovery_values{};
std::atomic<unsigned> g_native_discovery_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeRelationStatusFields> g_native_relation_values{};
std::atomic<unsigned> g_native_relation_revision{0};
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDynamicActionStatusFields>
    g_native_dynamic_action_values{};
std::atomic<unsigned> g_native_dynamic_action_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDynamicCatalogStatusFields>
    g_native_dynamic_catalog_values{};
std::atomic<unsigned> g_native_dynamic_catalog_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDynamicRequestStatusFields>
    g_native_dynamic_request_values{};
std::atomic<unsigned> g_native_dynamic_request_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDynamicOptionalRoleStatusFields>
    g_native_dynamic_optional_role_values{};
std::atomic<unsigned> g_native_dynamic_optional_role_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kNativeDynamicLateFactoryStatusFields>
    g_native_dynamic_late_factory_values{};
std::atomic<unsigned> g_native_dynamic_late_factory_revision{0};
#endif
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
std::array<std::atomic<std::int32_t>,
    homebrew_tab::kSystemExperienceStatusFields>
    g_system_experience_values{};
std::atomic<unsigned> g_system_experience_revision{0};
std::array<std::atomic<std::uint32_t>,
    homebrew_tab::kStoreBgsTimingStatusFields>
    g_store_bgs_timing_values{};
std::atomic<unsigned> g_store_bgs_timing_revision{0};
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
std::atomic<bool> g_store_native_prelude_seen{false};
std::atomic<bool> g_store_native_diagnostic_route{false};
std::atomic<unsigned> g_ten20_dynamic_bundle_match{0};
std::atomic<unsigned> g_ten20_dynamic_catalog_ready{0};
std::atomic<unsigned> g_ten20_dynamic_stages_expected{0};
std::atomic<unsigned> g_ten20_dynamic_stages_applied{0};
std::atomic<unsigned> g_ten20_dynamic_stage_eval{0};
#if !defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY
std::atomic<unsigned> g_ten20_dynamic_outcome{0};
#endif
std::mutex g_ten20_dynamic_bundle_digest_mutex;
std::string g_ten20_dynamic_bundle_digest;
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
const char kStoreSearchTransportProbeScript[] =
#include "store_search_transport_probe_js.inc"
    ;
std::mutex g_store_search_probe_mutex;
std::string g_store_search_probe_report;
std::atomic<unsigned> g_store_search_probe_revision{0};
std::atomic<bool> g_store_search_executor_seen{false};
std::atomic<bool> g_store_search_probe_installed{false};
#endif
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
bool g_store_visual_ready = false;
homebrew_tab::StoreVisualLoad g_store_visual_load =
    homebrew_tab::StoreVisualLoad::file_unavailable;
std::size_t g_store_visual_bytes = 0;
std::vector<std::string> g_store_stage_scripts;
std::string g_store_install_script;
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
homebrew_tab::StoreLiveVisual g_store_live_visual;
int g_store_live_fetch_result = -1;
int g_store_live_load_result = -1;
unsigned g_store_live_refresh_revision = 0;
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
std::atomic<unsigned> g_runtime_family_run_script_ordinal{0};
std::atomic<unsigned> g_runtime_family_stage{0};
std::atomic<unsigned> g_runtime_family_prelude_count{0};
std::atomic<unsigned> g_runtime_family_eval_code{0};
std::atomic<unsigned> g_runtime_family_stages_expected{0};
std::atomic<unsigned> g_runtime_family_stages_applied{0};
std::atomic<unsigned> g_runtime_family_projection_eval_ms{0};
std::atomic<unsigned> g_runtime_family_adapter_install_ms{0};
std::atomic<unsigned> g_runtime_family_overlay_eval_ms{0};
std::atomic<unsigned> g_runtime_family_draft_install_ms{0};
std::atomic<unsigned> g_runtime_family_module_eval_ms{0};
std::atomic<unsigned> g_runtime_family_pre_original_ms{0};
std::atomic<unsigned> g_runtime_family_original_bundle_ms{0};
std::atomic<unsigned> g_runtime_family_post_original_ms{0};
std::atomic<unsigned> g_runtime_family_total_prelude_ms{0};
std::atomic<bool> g_runtime_family_first_prelude_complete{false};
std::atomic<unsigned> g_runtime_family_revision{0};
std::atomic<unsigned> g_runtime_family_preflight_bundle{0};
std::atomic<unsigned> g_runtime_family_preflight_live{0};
std::atomic<unsigned> g_runtime_family_preflight_stages{0};
std::atomic<unsigned> g_runtime_family_preflight_category_length{0};
std::atomic<unsigned> g_runtime_family_preflight_wait_ms{0};
std::atomic<unsigned> g_runtime_family_preflight_projection_age_ms{0};
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
std::atomic<int> g_runtime_family_search_module_eval{0};
std::atomic<int> g_runtime_family_search_arm_eval{0};
std::atomic<int> g_runtime_family_search_enable_eval{0};
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
std::atomic<int> g_runtime_family_install_module_eval{0};
std::atomic<int> g_runtime_family_install_nonce_eval{0};
#endif
#endif
std::mutex g_runtime_public_nonce_mutex;
char g_runtime_public_nonce[33]{};
std::atomic<bool> g_runtime_public_nonce_ready{false};
std::atomic<bool> g_runtime_public_account_signed_in{false};
std::atomic<bool> g_runtime_public_listener_active{false};
std::atomic<unsigned> g_runtime_public_poll_served{0};
std::atomic<unsigned> g_runtime_public_poll_rejected{0};
std::atomic<unsigned> g_runtime_public_js_refresh{0};
std::atomic<unsigned> g_runtime_public_js_errors{0};
std::atomic<unsigned> g_runtime_public_js_polls{0};
std::atomic<unsigned> g_runtime_public_js_accepted{0};
std::atomic<unsigned> g_runtime_public_js_rejected{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyStatusFields>
    g_runtime_family_status_values{};
std::atomic<unsigned> g_runtime_family_status_revision{0};
homebrew_tab::StoreLaunchNotification g_store_launch_notification;
std::atomic<bool> g_store_launch_failure_pending{false};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyActionFields>
    g_runtime_family_action_values{};
std::atomic<unsigned> g_runtime_family_action_revision{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyRouteLatencyFields>
    g_runtime_family_route_latency_values{};
std::atomic<unsigned> g_runtime_family_route_latency_revision{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyPageFields>
    g_runtime_family_page_values{};
std::atomic<unsigned> g_runtime_family_page_revision{0};
std::array<std::atomic<std::uint32_t>,
            homebrew_tab::kRuntimeFamilyImageFields>
    g_runtime_family_image_values{};
std::atomic<unsigned> g_runtime_family_image_revision{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyScanFields>
    g_runtime_family_scan_values{};
std::atomic<unsigned> g_runtime_family_scan_revision{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeFamilyInstallFields>
    g_runtime_family_install_values{};
std::atomic<unsigned> g_runtime_family_install_revision{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kRuntimeNativeHandoffFields>
    g_runtime_native_handoff_values{};
std::atomic<unsigned> g_runtime_native_handoff_revision{0};
#endif
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
std::mutex g_store_live_listener_nonce_mutex;
char g_store_live_listener_nonce[33]{};
std::atomic<int> g_store_live_client_eval{0};
std::atomic<int> g_store_live_wiring_eval{0};
std::atomic<int> g_store_live_client_arm_eval{0};
const char kStoreLiveVisualClientScript[] =
#include "store_live_visual_client_js.inc"
    ;
const char kStoreLiveVisualWiringScript[] =
#include "store_live_visual_wiring_js.inc"
    ;
std::atomic<bool> g_store_live_listener_started{false};
std::atomic<unsigned> g_store_live_listener_served{0};
std::atomic<unsigned> g_store_live_listener_unchanged{0};
std::atomic<unsigned> g_store_live_listener_preflight{0};
std::atomic<unsigned> g_store_live_listener_unavailable{0};
std::atomic<unsigned> g_store_live_listener_rejected{0};
std::atomic<unsigned> g_store_live_listener_errors{0};
std::atomic<unsigned> g_store_live_listener_last_reject{0};
#endif
#endif
std::atomic<bool> g_store_adapter_eval{false};
std::atomic<bool> g_store_install_eval{false};
std::atomic<bool> g_store_pre_promise_check{false};
std::atomic<bool> g_store_pre_response_check{false};
std::atomic<bool> g_store_post_owns_fetch_check{false};
std::atomic<bool> g_store_post_timeout_available{false};
std::atomic<bool> g_store_post_console_available{false};
std::atomic<bool> g_store_pre_canary_fetch_calls{false};
std::atomic<bool> g_store_pre_canary_ems_requests{false};
std::atomic<bool> g_store_pre_canary_synthetic_ems{false};
std::atomic<int> g_store_canary_eval_code{0};
std::atomic<bool> g_store_status_bridge_available{false};
std::atomic<bool> g_store_status_capture_armed{false};
std::atomic<bool> g_store_status_timer_eval{false};
std::atomic<bool> g_store_status_received{false};
std::atomic<unsigned> g_store_status_samples{0};
std::atomic<bool> g_store_canary_response_received{false};
std::atomic<uint64_t> g_store_status_started_ms{0};
std::array<std::atomic<std::uint32_t>,
           homebrew_tab::kStoreVisualStatusFields> g_store_status_values{};
std::array<std::atomic<std::uint32_t>, 4> g_store_canary_flags{};
std::atomic<unsigned> g_store_pre_stages_applied{0};
std::atomic<unsigned> g_store_post_stages_applied{0};
std::atomic<int> g_store_pre_adapter_code{0};
std::atomic<int> g_store_pre_stage_code{0};
std::atomic<int> g_store_pre_install_code{0};
std::atomic<int> g_store_post_adapter_code{0};
std::atomic<int> g_store_post_stage_code{0};
std::atomic<int> g_store_post_install_code{0};
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
bool g_store_resident_projection_valid = false;
unsigned g_store_resident_product_count = 0;
std::string g_store_resident_category_id;
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
std::mutex g_store_account_mutex;
std::string g_store_account_js =
    "globalThis.__kfcStoreAccountStateV1={state:'error'};";
// Initial 10.20 detail views need the public account state before the Store
// model is built. This projection excludes pairing codes and URIs.
std::string g_store_account_public_js =
    "globalThis.__kfcStoreAccountStateV1={state:'error'};";
unsigned g_store_account_public_epoch = 0;
// These counters expose only the result of the helper's bounded account
// frame, never its console secret or bearer. A live catalog alone does not
// prove that account status was accepted.
std::atomic<unsigned> g_store_account_fetch_revision{0};
std::atomic<unsigned> g_store_account_fetch_ready_revision{0};
std::atomic<int> g_store_account_fetch_result{-1};
std::atomic<unsigned> g_store_account_fetch_state{4};
std::mutex g_store_queue_mutex;
std::string g_store_queue_js =
    "globalThis.__kfcStoreQueueStateV1=null;";
unsigned g_store_queue_public_epoch = 0;
// The resident reader has already parsed and bounded this public projection.
// Keep JSON separately so the nonce-bound status listener never has to serve
// an executable script or any account credential.
std::string g_store_queue_public_json = "null";
std::mutex g_store_saved_mutex;
std::string g_store_saved_js =
    "globalThis.__kfcStoreSavedStateV1=null;";
std::string g_store_saved_public_json = "null";
unsigned g_store_saved_public_epoch = 0;
std::atomic<bool> g_store_helper_launch_attempted{false};
std::atomic<bool> g_store_helper_control_ready{false};
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
homebrew_tab::StoreNativeLoginPressChannel g_store_login_press_channel;
homebrew_tab::StoreNativeSearchPressChannel g_store_search_press_channel;
homebrew_tab::StoreSearchDiagnosticChannel g_store_search_diagnostic;
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
homebrew_tab::StoreSearchMailbox g_store_search_mailbox;
homebrew_tab::StoreSearchMailboxStatusChannel g_store_search_mailbox_status;
std::atomic<int> g_store_search_mailbox_client_eval{0};
std::atomic<int> g_store_search_mailbox_client_arm_eval{0};
std::atomic<unsigned> g_store_search_mailbox_action_revision{0};
std::atomic<unsigned> g_store_search_mailbox_published{0};
std::atomic<unsigned> g_store_search_mailbox_listen_started{0};
std::atomic<unsigned> g_store_search_mailbox_served{0};
std::atomic<unsigned> g_store_search_mailbox_preflight{0};
std::atomic<unsigned> g_store_search_mailbox_rejected{0};
std::atomic<unsigned> g_store_search_mailbox_errors{0};
std::atomic<unsigned> g_store_search_mailbox_last_reject_reason{0};
std::atomic<unsigned> g_store_search_mailbox_status_accepted{0};
std::atomic<unsigned> g_store_search_mailbox_status_rejected{0};
std::atomic<unsigned> g_store_search_mailbox_status_phase{0};
std::atomic<unsigned> g_store_search_mailbox_status_polls{0};
std::atomic<unsigned> g_store_search_mailbox_status_submitted{0};
std::atomic<unsigned> g_store_search_mailbox_status_client_rejected{0};
std::atomic<unsigned> g_store_search_mailbox_status_errors{0};
#endif
std::mutex g_store_search_executor_mutex;
std::uint32_t g_store_search_executor_handle = 0;
std::string g_store_search_executor_name;
std::atomic<unsigned> g_store_search_executor_revision{0};
std::atomic<unsigned> g_store_search_probe_eligible_revision{0};
std::atomic<unsigned> g_store_search_ready_revision{0};
std::atomic<unsigned> g_store_search_probe_attempts{0};
std::atomic<int> g_store_search_worker_probe_status{0};
std::atomic<bool> g_store_search_probe_in_flight{false};
std::atomic<bool> g_store_search_worker_probe_marker{false};
std::atomic<bool> g_store_search_delivery_ready{false};
std::atomic<int> g_store_search_observer_eval{0};
std::atomic<int> g_store_search_observer_arm_eval{0};
std::atomic<unsigned> g_store_search_observer_arm_revision{0};
std::atomic<unsigned> g_store_search_marker_queued{0};
std::atomic<unsigned> g_store_search_marker_rejected{0};
std::atomic<unsigned> g_store_search_diag_accepted{0};
std::atomic<unsigned> g_store_search_diag_rejected{0};
std::atomic<unsigned> g_store_search_diag_phase{0};
std::atomic<unsigned> g_store_search_diag_state{0};
std::atomic<unsigned> g_store_search_diag_presses{0};
std::atomic<unsigned> g_store_search_diag_observer_rejected{0};
std::atomic<unsigned> g_store_search_diag_errors{0};
std::atomic<unsigned> g_store_search_diag_utility_state{0};
std::atomic<unsigned> g_store_search_diag_decorated{0};
std::atomic<unsigned> g_store_search_diag_routed{0};
std::atomic<unsigned> g_store_search_diag_full_active{0};
std::atomic<unsigned> g_store_search_diag_utility_views{0};
std::atomic<unsigned> g_store_search_diag_button_nav{0};
std::atomic<unsigned> g_store_search_ime_open{0};
std::atomic<unsigned> g_store_search_delivery_attempts{0};
std::atomic<unsigned> g_store_search_delivery_success{0};
std::atomic<unsigned> g_store_search_revision{0};
std::atomic<bool> g_store_login_entropy_ready{false};
std::atomic<bool> g_store_login_origin_ready{false};
std::string g_store_origin;
std::mutex g_store_login_status_nonce_mutex;
char g_store_login_status_nonce[33]{};
std::atomic<int> g_store_login_observer_eval{0};
std::atomic<int> g_store_login_observer_arm_eval{0};
std::atomic<unsigned> g_store_login_observer_arm_revision{0};
std::atomic<int> g_store_install_navigation_probe_eval{0};
std::atomic<int> g_store_install_navigation_probe_arm_eval{0};
std::atomic<int> g_store_install_navigation_telemetry_eval{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_messages{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_rejected{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_state{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_calls{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_matches{0};
std::atomic<unsigned> g_store_install_navigation_telemetry_errors{0};
std::atomic<unsigned> g_store_install_poll_messages{0};
std::atomic<unsigned> g_store_install_poll_rejected{0};
std::atomic<unsigned> g_store_install_poll_heartbeat{0};
std::atomic<unsigned> g_store_install_poll_started{0};
std::atomic<unsigned> g_store_install_poll_settled{0};
std::atomic<unsigned> g_store_install_poll_failures{0};
std::atomic<unsigned> g_store_install_poll_in_flight{0};
std::atomic<unsigned> g_store_install_poll_timer_armed{0};
std::mutex g_store_install_navigation_suffix_mutex;
char g_store_install_navigation_product_suffix[17]{};
std::atomic<unsigned> g_store_install_action_route_messages{0};
std::atomic<unsigned> g_store_install_action_route_rejected{0};
std::atomic<unsigned> g_store_install_action_route_sequence{0};
std::mutex g_store_install_action_route_mutex;
char g_store_install_action_target[37]{};
char g_store_install_action_route_source[7]{};
char g_store_install_action_route_name[15]{};
char g_store_install_action_route_view[37]{};
std::atomic<unsigned> g_store_login_marker_queued{0};
std::atomic<unsigned> g_store_login_marker_rejected{0};
std::atomic<unsigned> g_store_login_category_diag_invalid{0};
std::atomic<unsigned> g_store_login_status_diag_invalid{0};
std::atomic<unsigned> g_store_login_route_diag_invalid{0};
std::atomic<unsigned> g_store_login_navigation_diag_invalid{0};
std::atomic<unsigned> g_store_login_openurl_diag_accepted{0};
std::atomic<unsigned> g_store_login_openurl_diag_invalid{0};
std::atomic<unsigned> g_store_login_executor_match{0};
std::atomic<unsigned> g_store_login_press_accepted{0};
std::atomic<unsigned> g_store_login_revision{0};
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
const std::string kStoreLoginActionObserverScript =
#include "store_login_action_observer_js.inc"
    ;
#endif
const char kStoreSearchActionObserverScript[] =
#include "store_search_action_observer_js.inc"
    ;
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
const char kStoreSearchMailboxClientScript[] =
#include "store_search_mailbox_client_js.inc"
    ;
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
const char kStoreInstallNavigationProbeScript[] =
#include "store_install_navigation_probe_js.inc"
    ;
const char kStoreInstallNavigationTelemetryScript[] =
#include "store_install_navigation_telemetry_js.inc"
    ;
#endif
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
const char kStoreInstallCtaProbeScript[] =
#include "store_install_cta_probe_js.inc"
    ;
#endif
std::atomic<int> g_store_cta_probe_eval{0};
std::atomic<int> g_store_cta_probe_arm_eval{0};
std::atomic<unsigned> g_store_cta_probe_renders{0};
std::atomic<unsigned> g_store_cta_probe_presses{0};
std::atomic<unsigned> g_store_cta_probe_revision{0};
std::mutex g_store_cta_probe_mutex;
char g_store_cta_probe_last_view[37]{};
// The experimental payload may retain a key only when it actually launches
// the pinned helper. No foreground predicate has been measured on this
// console, so this diagnostic never calls KFS2 or arms a press channel.
[[maybe_unused]] bool ensure_store_resident_helper_for_shell(
    homebrew_tab::StoreResidentIo &io) {
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
  std::array<std::uint8_t, 32> candidate{};
  const auto result =
      homebrew_tab::ensure_store_resident_helper_with_private_key(io,
                                                                   candidate);
  const bool retained = g_store_install_private_key.replace(result, candidate);
  g_store_install_private_key_ready.store(retained,
                                          std::memory_order_release);
  g_store_cta_probe_revision.fetch_add(1, std::memory_order_release);
  return result != homebrew_tab::StoreResidentLaunchKeyResult::failed;
#else
  return homebrew_tab::ensure_store_resident_helper(io);
#endif
}
#endif
std::atomic<int> g_store_bgs_observer_eval{0};
std::atomic<int> g_store_bgs_finish_eval{0};
std::atomic<int> g_store_bgs_entry_eval{0};
std::atomic<int> g_store_bgs_table_eval{0};
std::atomic<int> g_store_bgs_factory_eval{0};
std::atomic<int> g_store_bgs_system_entry_eval{0};
std::atomic<int> g_store_bgs_system_table_eval{0};
std::atomic<int> g_store_bgs_system_factory_eval{0};
std::atomic<int> g_store_bgs_restored_eval{0};
std::atomic<int> g_store_bgs_adapter_eval{0};
std::atomic<int> g_store_bgs_arm_eval{0};
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
std::atomic<int> g_store_search_back_eval{0};
std::atomic<int> g_store_search_back_arm_eval{0};
std::atomic<unsigned> g_store_search_back_state{0};
std::atomic<unsigned> g_store_search_back_eligible{0};
std::atomic<unsigned> g_store_search_back_handled{0};
std::atomic<unsigned> g_store_search_back_delegated{0};
std::atomic<unsigned> g_store_search_back_errors{0};
std::atomic<unsigned> g_store_search_back_accepted{0};
std::atomic<unsigned> g_store_search_back_rejected{0};
#endif
std::atomic<int> g_store_bgs_cleanup_eval{0};
std::atomic<int> g_store_bgs_finish_bundle_eval{0};
std::atomic<int> g_store_bgs_overlay_eval{0};
std::atomic<int> g_store_bgs_capture_eval{0};
std::atomic<int> g_store_bgs_calls_eval{0};
std::atomic<int> g_store_bgs_shim_system_entry_eval{0};
std::atomic<int> g_store_bgs_shim_system_table_eval{0};
std::atomic<int> g_store_catalog_adapter_eval{0};
std::atomic<int> g_store_catalog_arm_eval{0};
std::atomic<int> g_store_catalog_synthetic_eval{0};
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
std::atomic<int> g_store_full_overlay_eval{0};
std::atomic<int> g_store_full_install_eval{0};
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
const char kStoreSystemOpenUrlProbeScript[] =
#include "store_system_openurl_probe_js.inc"
    ;
std::atomic<int> g_store_system_openurl_eval{0};
std::atomic<int> g_store_system_openurl_arm_eval{0};
std::atomic<unsigned> g_store_system_openurl_messages{0};
std::atomic<unsigned> g_store_system_openurl_rejected{0};
std::atomic<unsigned> g_store_system_openurl_revision{0};
std::array<std::atomic<unsigned>, 10> g_store_system_openurl_values{};
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
const char kStoreSystemNavigationShapeProbeScript[] =
#include "store_system_navigation_shape_probe_js.inc"
    ;
std::atomic<int> g_store_system_nav_shape_eval{0};
std::atomic<int> g_store_system_nav_shape_arm_eval{0};
std::atomic<int> g_store_system_nav_shape_post_eval{0};
std::atomic<unsigned> g_store_system_nav_shape_messages{0};
std::atomic<unsigned> g_store_system_nav_shape_rejected{0};
std::atomic<unsigned> g_store_system_nav_shape_revision{0};
std::array<std::atomic<unsigned>, 6> g_store_system_nav_shape_values{};
#endif
std::atomic<int> g_store_navigation_eval{0};
std::atomic<int> g_store_navigation_arm_eval{0};
std::atomic<int> g_store_image_eval{0};
std::atomic<int> g_store_image_arm_eval{0};
std::atomic<int> g_store_utility_eval{0};
std::atomic<int> g_store_utility_arm_eval{0};
std::atomic<int> g_store_full_active_eval{0};
std::atomic<int> g_store_detail_views_eval{0};
std::atomic<int> g_store_navigation_ready_eval{0};
std::atomic<int> g_store_image_ready_eval{0};
std::atomic<int> g_store_utility_ready_eval{0};
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
const char kStoreInstallPressObserverScript[] =
#include "store_install_press_observer_js.inc"
    ;
#endif
std::atomic<bool> g_store_hbc_api_ready{false};
std::atomic<unsigned> g_store_hbc_export_mask{0};
std::atomic<bool> g_store_hbc_type_match{false};
std::atomic<bool> g_store_hbc_candidate{false};
std::atomic<bool> g_store_hbc_confirmed{false};
std::atomic<unsigned> g_store_hbc_array_bytes{0};
std::atomic<unsigned> g_store_hbc_payload_bytes{0};
std::atomic<int> g_store_hbc_variant{0}; // 0 unknown, 1 system, 2 OTA
std::atomic<bool> g_store_bgs_report_received{false};
std::atomic<bool> g_store_bgs_capture_armed{false};
std::array<std::atomic<std::uint32_t>, 5> g_store_bgs_values{};
std::atomic<bool> g_store_bgs_shim_status_received{false};
std::array<std::atomic<std::uint32_t>, 7> g_store_bgs_shim_values{};
#endif
#endif
DetourHandle g_query_hook{};
DetourHandle g_script_hook{};
DetourHandle g_console_hook{};
DetourHandle g_update_hook{};
using BuildWhere = MonoString *(*)(MonoObject *, MonoObject *);
using RunScript = void (*)(MonoObject *, MonoObject *);
using ConsoleLog = void (*)(MonoString *, int, void *, void *);
using Update = void (*)(MonoObject *);
BuildWhere g_query_original = nullptr;
RunScript g_script_original = nullptr;
ConsoleLog g_console_original = nullptr;
std::atomic<Update> g_update_original{nullptr};
struct KFCHenBrokerConnection {
  KFCHenHookBrokerV1 *page = nullptr;
  uint64_t generation = 0;
  uint64_t token = 0;
  uint64_t run_method = 0;
  uint64_t update_method = 0;
  uint64_t console_method = 0;
};
KFCHenBrokerConnection g_kfchen_broker{};
std::atomic<bool> g_kfchen_broker_connected{false};
std::atomic<bool> g_kfchen_client_ready{false};
std::atomic<bool> g_kfchen_client_startup_complete{false};
uint64_t g_kfchen_run_method = 0;
MonoMethod *g_reload_method = nullptr;
std::atomic<uint64_t> g_hooks_published_ms{0};
std::atomic<uint64_t> g_home_started_ms{0};
std::atomic<bool> g_reload_pending{false};

#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
const char kHomeScript[] =
#include "homebrew_tab_js.inc"
    ;
#endif
#if defined(HBT_SHAPE_PROBE) && HBT_SHAPE_PROBE
const char kShapeProbeScript[] =
#include "shape_probe_js.inc"
    ;
#endif
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
const char kTen20ExperienceProbeScript[] =
#include "ten20_experience_probe_js.inc"
    ;
#endif
#if defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE
const char kTen20VisualSmokeModelScript[] =
#include "ten20_visual_smoke_model_js.inc"
    ;
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE && \
    (!defined(HBT_STORE_TEN20_NATIVE_SEED) || !HBT_STORE_TEN20_NATIVE_SEED)
const char kTen20DynamicSceneScript[] =
#include "ten20_dynamic_scene_js.inc"
    ;
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
const char kNativeCapabilityClassifierScript[] =
#include "native_capability_classifier_js.inc"
    ;
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
const char kStoreFirmwareDiagnosticObserverScript[] =
#include "store_firmware_diagnostic_observer_js.inc"
    ;
const char kStoreSystemExperienceShapeProbeScript[] =
#include "system_experience_shape_probe_js.inc"
    ;
#else
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
const char kTen20NativeFullModelScript[] =
#include "ten20_native_full_model_js.inc"
    ;
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
const std::string kTen20NativeStockTemplateScript =
#include "ten20_native_stock_template_js.inc"
    ;
const std::string kTen20NativeStockTemplatePart2Script =
#include "ten20_native_stock_template_part2_js.inc"
    ;
const std::string kTen20NativeStockTemplatePart3Script =
#include "ten20_native_stock_template_part3_js.inc"
    ;
const std::string kTen20NativeStockTemplatePart4Script =
#include "ten20_native_stock_template_part4_js.inc"
    ;
const char kTen20NativeStockExperienceScript[] =
#include "ten20_native_stock_experience_js.inc"
    ;
const char kTen20NativeStockRefreshScript[] =
#include "ten20_native_stock_refresh_js.inc"
    ;
const char kTen20NativeStockCatalogScript[] =
#include "ten20_native_stock_catalog_js.inc"
    ;
#endif
const char kTen20NativeRoutesScript[] =
#include "ten20_native_routes_js.inc"
    ;
const char kTen20NativeSearchScript[] =
#include "ten20_native_search_js.inc"
    ;
const char kTen20NativeAccountScript[] =
#include "ten20_native_account_js.inc"
    ;
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
const char kTen20NativeLifecycleTraceScript[] =
#include "ten20_native_lifecycle_trace_js.inc"
;
#endif
const char kTen20NativeCartScript[] =
#include "ten20_native_cart_js.inc"
    ;
const char kTen20NativeInstallScript[] =
#include "ten20_native_install_js.inc"
    ;
const char kTen20NativeFullBridgeScript[] =
#include "ten20_native_full_bridge_js.inc"
    ;
const char kTen20NativeLateFactoryScript[] =
#include "ten20_native_late_factory_js.inc"
    ;
#else
const char kTen20NativeSeedModelScript[] =
#include "ten20_native_seed_model_js.inc"
    ;
#endif
const char kTen20NativeSeedHookScript[] =
#include "ten20_native_seed_hook_js.inc"
    ;
#endif
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
const char kLegacyBgsCapabilityClassifierScript[] =
#include "legacy_bgs_capability_classifier_js.inc"
    ;
const char kLegacyBgsRoleResolverScript[] =
#include "legacy_bgs_role_resolver_js.inc"
    ;
const char kStoreRuntimeFamilySelectorScript[] =
#include "store_runtime_family_selector_js.inc"
    ;
const char kDynamicBgsExperienceScript[] =
#include "dynamic_bgs_experience_js.inc"
    ;
const char kColdInlineFirstViewScript[] =
#include "cold_inline_first_view_js.inc"
    ;
const char kColdStockShapeTemplateScript[] =
#include "cold_stock_shape_template_js.inc"
    ;
const char kColdBgsSeedScript[] =
#include "cold_bgs_seed_js.inc"
    ;
const char kNativeDeliveryCapturedScript[] =
#include "native_delivery_captured_js.inc"
    ;
const char kLegacyRuntimeCompanionsScript[] =
#include "legacy_runtime_companions_js.inc"
    ;
const char kLegacyRuntimeSearchScript[] =
#include "legacy_runtime_search_js.inc"
    ;
const char kStoreFamilyBootstrapScript[] =
#include "store_family_bootstrap_js.inc"
    ;
const char kStoreRuntimeFamilyStatusScript[] =
#include "store_runtime_family_status_js.inc"
    ;
const char kLegacyRuntimeStatusFeedScript[] =
#include "legacy_runtime_status_feed_js.inc"
    ;
const char kStoreRuntimeFamilyCleanupScript[] =
    "(function(){var r=globalThis;function stop(name,method){try{"
    "var a=r[name];if(a&&typeof a[method]==='function')a[method]();}"
    "catch(_){}}"
    "stop('KfcStoreFamilyBootstrap','uninstall');"
    "stop('KfcLegacyRuntimeInstall','uninstall');"
    "stop('KfcLegacyRuntimeAccount','disarm');"
    "stop('KfcLegacyCompanions','uninstall');"
    "stop('KfcNativeDeliveryCaptured','uninstall');"
    "stop('KfcTen20NativeSearch','detach');"
    "stop('KfcTen20NativeAccount','detach');"
    "stop('KfcTen20NativeInstall','uninstall');"
    "stop('KfcDynamicBgsExperience','uninstall');"
    "stop('KfcColdBgsSeed','stop');"
    "stop('__kfcStoreRuntimePublicFeedV1','stop');"
    "stop('KfcFullOverlay','uninstall');"
    "stop('__kfcStoreFetchAdapterV1','uninstall');"
    "stop('__kfcStoreRuntimeFamilyStatusV1','stop');"
    "r.__kfcTen20NativeInstallCandidateV1=false;"
    "if(r.__kfcStoreInstallPressObserverV1==="
    "r.KfcTen20NativeInstall)r.__kfcStoreInstallPressObserverV1=null;"
    "try{delete r.__kfcStoreVisualJsonV1;}catch(_){}"
    "try{delete r.__kfcStoreEnableV2VisualTrialV1;}catch(_){}"
    "try{delete r.__kfcStoreUseCanonicalColdTemplateV1;}catch(_){}"
    "try{delete r.KfcColdStockShapeTemplate;}catch(_){}"
    "})()";
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
const char kLegacyRuntimeInstallScript[] =
#include "legacy_runtime_install_js.inc"
    ;
const char kLegacyRuntimeAccountScript[] =
#include "legacy_runtime_account_js.inc"
    ;
#endif
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
const char kTen20FocusDetailPlanScript[] =
#include "ten20_focus_detail_plan_js.inc"
    ;
const char kTen20LocalDetailRouteScript[] =
#include "ten20_local_detail_route_js.inc"
    ;
const char kTen20LocalClientRouteScript[] =
#include "ten20_local_client_route_js.inc"
    ;
#endif
#if (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    ((defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE) && \
     (!defined(HBT_STORE_TEN20_NATIVE_SEED) || !HBT_STORE_TEN20_NATIVE_SEED))
const char kTen20VisualSmokeHookScript[] =
#include "ten20_visual_smoke_hook_js.inc"
    ;
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
const char kStoreAdapterScript[] =
#include "store_adapter_js.inc"
    ;
const char kStoreCanaryScript[] =
#include "store_visual_canary_js.inc"
    ;
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
const char kStoreBgsObserverScript[] =
#include "store_bgs_observer_js.inc"
    ;
const char kStoreBgsAdapterScript[] =
#include "store_bgs_adapter_js.inc"
    ;
const char kStoreCatalogAdapterScript[] =
#include "store_catalog_adapter_js.inc"
    ;
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
const std::string kStoreFullOverlayScript =
#include "store_full_overlay_js.inc"
    ;
const char kStoreNavigationAdapterScript[] =
#include "store_navigation_adapter_js.inc"
    ;
const char kStoreImageAdapterScript[] =
#include "store_image_adapter_js.inc"
    ;
const char kStoreUtilityAdapterScript[] =
#include "store_utility_adapter_js.inc"
    ;
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
const char kStoreSearchBackAdapterScript[] =
#include "store_search_back_adapter_js.inc"
    ;
#endif
#endif
#endif
const char kStoreStatusTimerScript[] =
    "(function(){var a=globalThis.__kfcStoreFetchAdapterV1;"
    "if(!a||typeof globalThis.setTimeout!=='function'||"
    "!globalThis.console||typeof globalThis.console.log!=='function')return;"
    "globalThis.setTimeout(function(){try{var s=a.status();"
    "var x=[s.ownsFetch?1:0,s.fetchCalls,s.emsRequests,"
    "s.syntheticEmsReplies,s.overlayAttempts,s.overlayHooks,"
    "s.fallbacks,s.syntheticReplies];"
    "for(var i=0;i<x.length;i++)if(typeof x[i]!=='number'||"
    "x[i]<0||x[i]>999999||x[i]!==Math.floor(x[i]))return;"
    "globalThis.console.log('kfcv1|'+x.join('|'));"
    "var b=globalThis.__kfcStoreBgsAdapterV1;if(b){var q=b.status();"
    "var y=[q.state,q.captures,q.bgsCalls,q.cacheSeen,"
    "q.overlayApplied,q.overlayMissed,q.errors];"
    "for(var j=0;j<y.length;j++)if(typeof y[j]!=='number'||"
    "y[j]<0||y[j]>(j===0?8:65535)||"
    "y[j]!==Math.floor(y[j]))return;"
    "globalThis.console.log('kfcm1|'+y.join('|'));}"
    "}catch(_){}},10000);})()";
#endif

bool state_dir() {
  if (mkdir(kDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat st {};
  return lstat(kDir, &st) == 0 && S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode);
}

// Separate, best-effort breadcrumb for first-run failures that occur before
// status.txt can be updated. It contains only fixed stage names, never input.
void origin_stage(const char *stage) {
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN && \
    defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && \
    HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (!stage || !state_dir()) return;
  constexpr char path[] = "/user/data/HomebrewTabRuntime/origin-stage.txt";
  const int fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0644);
  if (fd < 0) return;
  struct stat file{};
  if (fstat(fd, &file) == 0 && S_ISREG(file.st_mode) &&
      (file.st_uid == 0 || file.st_uid == geteuid()) &&
      ftruncate(fd, 0) == 0) {
    const std::size_t length = std::strlen(stage);
    if (length < 64 && write(fd, stage, length) ==
                           static_cast<ssize_t>(length)) {
      (void)write(fd, "\n", 1);
      (void)fsync(fd);
    }
  }
  (void)close(fd);
#else
  (void)stage;
#endif
}

void status(const char *message) {
  if (!state_dir()) return;
  char tmp[] = "/user/data/HomebrewTabRuntime/status.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return;
  const size_t length = std::strlen(message);
  bool ok = write(fd, message, length) == static_cast<ssize_t>(length) &&
            write(fd, "\n", 1) == 1 && fchmod(fd, 0644) == 0 &&
            fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStatus) == 0;
  if (!ok) (void)unlink(tmp);
}

bool disabled() {
  struct stat st {};
  return stat(kDisabled, &st) == 0;
}

[[maybe_unused]] bool auto_reload_opted_in() {
  struct stat st {};
  return lstat(kEnableAutoReload, &st) == 0 && S_ISREG(st.st_mode);
}

bool shape_probe_opted_in() {
#if defined(HBT_SHAPE_PROBE) && HBT_SHAPE_PROBE
  return true;
#else
  return false;
#endif
}

bool store_visual_probe_opted_in() {
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  return true;
#else
  return false;
#endif
}

bool ten20_experience_probe_opted_in() {
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
  return true;
#else
  return false;
#endif
}

bool ten20_visual_smoke_opted_in() {
#if (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)
  return true;
#else
  return false;
#endif
}

bool marker_matches(pid_t pid, uint64_t generation) {
  if (!state_dir()) return false;
  const int fd = open(kMarker, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  char buf[80] = {};
  const ssize_t n = read(fd, buf, sizeof(buf) - 1);
  close(fd);
  if (n <= 0) return false;
  long long saved_pid = -1;
  unsigned long long saved_gen = 0;
  return std::sscanf(buf, "%lld %llu", &saved_pid, &saved_gen) == 2 &&
         saved_pid == pid && saved_gen == generation;
}

bool publish_marker(pid_t pid, uint64_t generation) {
  if (!generation || !state_dir()) return false;
  char text[80];
  const int length = std::snprintf(text, sizeof(text), "%d %llu\n", pid,
                                   static_cast<unsigned long long>(generation));
  if (length <= 0 || length >= static_cast<int>(sizeof(text))) return false;
  char tmp[] = "/user/data/HomebrewTabRuntime/loaded.pid.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = write(fd, text, static_cast<size_t>(length)) == length &&
            fchmod(fd, 0644) == 0;
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kMarker) == 0;
  if (!ok) unlink(tmp);
  return ok;
}

template <typename T> bool resolve(int handle, const char *name, T &out) {
  out = reinterpret_cast<T>(kernel_dynlib_dlsym(-1, handle, name));
  return out != nullptr;
}

#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
void send_store_launch_notification(const char *message) {
  // Resolve this optional libkernel service at runtime: its absence on an
  // unfamiliar firmware must never prevent the Store payload from loading.
  std::intptr_t address = 0;
  for (const char *name : {"libkernel_sys.sprx", "libkernel.sprx"}) {
    const int kernel = get_module_handle(getpid(), name);
    if (kernel <= 0) continue;
    address = kernel_dynlib_dlsym(
        -1, kernel, "sceKernelSendNotificationRequest");
    if (address > 0x10000 && address < 0x800000000000) break;
  }
  if (address <= 0x10000 || address >= 0x800000000000) return;
  using Send = int (*)(int, void *, std::size_t, int);
  const auto send = reinterpret_cast<Send>(address);
  struct NotificationRequest {
    std::uint8_t reserved[45];
    char message[3075];
  } request{};
  static_assert(sizeof(request) == 3120);
  std::snprintf(request.message, sizeof(request.message), "%s", message);
  (void)send(0, &request, sizeof(request), 0);
}

void notify_store_startup_failure(const char *stage,
                                  bool run_script_already_hooked = false) {
  const char *message = g_store_launch_notification.claim_startup_failure_message(
      run_script_already_hooked);
  if (!message) return;
  if (run_script_already_hooked) {
    send_store_launch_notification(message);
    return;
  }
  char detail[192];
  std::snprintf(detail, sizeof(detail),
                "KFC Store: startup failed (%s). See /user/data/HomebrewTabRuntime/status.txt.",
                stage);
  send_store_launch_notification(detail);
}
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
bool prompt_public_store_origin() {
  // A pre-existing invalid selection needs administrator repair. Do not let
  // the keyboard silently replace it or change an existing server binding.
  origin_stage("prompt_lstat_begin");
  struct stat existing{};
  const int existing_rc = lstat("/user/data/kfcstore/server-origin.txt",
                                &existing);
  const int existing_error = errno;
  origin_stage("prompt_lstat_done");
  if (existing_rc == 0 || existing_error != ENOENT) {
    status("store_origin_existing_file_invalid");
    notify_store_startup_failure("store_origin_existing_file_invalid");
    return false;
  }
  status("store_origin_prompt_start");
  origin_stage("prompt_status_done");
  homebrew_tab::Ps5StoreImePlatform ime;
  homebrew_tab::NativeStoreLoginPrompt prompt(ime);
  for (unsigned attempt = 0; attempt < 3; ++attempt) {
    status("store_origin_ime_opening");
    origin_stage("prompt_ime_open_begin");
    const bool opened = prompt.open("KFC Store server URL", false, 128);
    origin_stage(opened ? "prompt_ime_open_ok" : "prompt_ime_open_failed");
    if (!opened) {
      status("store_origin_keyboard_unavailable");
      notify_store_startup_failure("store_origin_keyboard_unavailable");
      return false;
    }
    status("store_origin_keyboard_open");
    send_store_launch_notification(
        "KFC Store: Enter the server URL, including its port.");
    homebrew_tab::StorePromptResult result =
        homebrew_tab::StorePromptResult::open;
    for (unsigned poll = 0; poll < 3600; ++poll) {
      result = prompt.poll();
      if (result != homebrew_tab::StorePromptResult::open) break;
      (void)usleep(50000);
    }
    if (result == homebrew_tab::StorePromptResult::open) {
      prompt.close_and_clear();
      status("store_origin_keyboard_timed_out");
      notify_store_startup_failure("store_origin_keyboard_timed_out");
      return false;
    }
    if (result != homebrew_tab::StorePromptResult::accepted) {
      status(result == homebrew_tab::StorePromptResult::cancelled
                 ? "store_origin_entry_cancelled"
                 : "store_origin_keyboard_failed");
      notify_store_startup_failure(
          result == homebrew_tab::StorePromptResult::cancelled
              ? "store_origin_entry_cancelled"
              : "store_origin_keyboard_failed");
      return false;
    }
    status("store_origin_keyboard_accepted");
    std::string typed = prompt.take_text_and_clear();
    if (typed.find("://") == std::string::npos) typed.insert(0, "http://");
    const std::string origin = kfc::normalize_store_origin(typed);
    if (!homebrew_tab::valid_public_store_origin(origin)) {
      send_store_launch_notification(
          "KFC Store: Invalid server URL. Use a private LAN IP or HTTPS.");
      continue;
    }
    status("store_origin_validated");
    homebrew_tab::PublicStoreOriginWriteDiagnostic write_diagnostic{};
    if (!homebrew_tab::write_public_store_origin_if_absent(
            origin, "/user/data/kfcstore", &write_diagnostic)) {
      char failure[128];
      std::snprintf(failure, sizeof(failure),
                    "store_origin_save_failed stage=%s errno=%d",
                    homebrew_tab::public_store_origin_write_stage_name(
                        write_diagnostic.stage),
                    write_diagnostic.error);
      status(failure);
      notify_store_startup_failure(failure);
      return false;
    }
    status("store_origin_saved");
    send_store_launch_notification("KFC Store: server address saved.");
    return true;
  }
  status("store_origin_entry_invalid");
  notify_store_startup_failure("store_origin_entry_invalid");
  return false;
}
#endif
#if defined(HBT_STORE_AVAILABILITY_NOTIFICATIONS) && HBT_STORE_AVAILABILITY_NOTIFICATIONS
const char *install_activation_outcome_label(
    homebrew_tab::StoreInstallActivationOutcome outcome) {
  using Outcome = homebrew_tab::StoreInstallActivationOutcome;
  switch (outcome) {
  case Outcome::disabled: return "disabled";
  case Outcome::ready: return "ready";
  case Outcome::invalid_evidence: return "invalid evidence";
  case Outcome::missing_foreground: return "Store scene not verified";
  case Outcome::missing_private_key: return "helper key missing";
  case Outcome::private_projection_unavailable: return "private catalog unavailable";
  case Outcome::helper_refused: return "helper refused";
  case Outcome::helper_uncertain: return "helper reply uncertain";
  case Outcome::helper_error: return "helper error";
  case Outcome::bridge_unavailable: return "install bridge unavailable";
  case Outcome::channel_unavailable: return "install channel unavailable";
  case Outcome::reconciliation_required: return "reconciliation required";
  }
  return "unknown";
}
#endif
#endif

bool resolve_mono(pid_t pid) {
  const int handle = get_module_handle(pid, "libmonosgen-2.0.sprx");
  if (handle <= 0) return false;
  bool ok = true;
#define HB_MONO(member, sym)                                               \
  do {                                                                     \
    if (!resolve(handle, #sym, g_mono.member)) {                            \
      LOG_ERROR("Mono symbol missing: %s", #sym);                          \
      ok = false;                                                           \
    }                                                                      \
  } while (0)
  HB_MONO(root, mono_get_root_domain);
  HB_MONO(domain, mono_domain_get);
  HB_MONO(attach, mono_thread_attach);
  HB_MONO(open, mono_domain_assembly_open);
  HB_MONO(image, mono_assembly_get_image);
  HB_MONO(klass, mono_class_from_name);
  HB_MONO(parent, mono_class_get_parent);
  HB_MONO(method, mono_class_get_method_from_name);
  HB_MONO(compile, mono_compile_method);
  HB_MONO(method_signature, mono_method_signature);
  HB_MONO(method_flags, mono_method_get_flags);
  HB_MONO(param_count, mono_signature_get_param_count);
  HB_MONO(param, mono_signature_get_params);
  HB_MONO(return_type, mono_signature_get_return_type);
  HB_MONO(object_class, mono_object_get_class);
  HB_MONO(field, mono_class_get_field_from_name);
  HB_MONO(field_type, mono_field_get_type);
  HB_MONO(type_name, mono_type_get_name);
  HB_MONO(field_value, mono_field_get_value);
  HB_MONO(invoke, mono_runtime_invoke);
  HB_MONO(string_new, mono_string_new);
  HB_MONO(utf8, mono_string_to_utf8);
  HB_MONO(free, mono_free);
#undef HB_MONO
  (void)resolve(handle, "mono_type_get_type", g_mono.type_code);
  (void)resolve(handle, "mono_class_get_name", g_mono.class_name);
  (void)resolve(handle, "mono_string_length", g_mono.string_length);
  (void)resolve(handle, "mono_string_chars", g_mono.string_chars);
#if (defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE) || \
    (defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE)
  (void)resolve(handle, "mono_object_to_string", g_mono.object_to_string);
#endif
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
  (void)resolve(handle, "mono_thread_current", g_mono.thread_current);
  (void)resolve(handle, "mono_thread_detach", g_mono.detach);
#endif
  (void)resolve(handle, "mono_class_from_mono_type", g_mono.class_from_type);
  (void)resolve(handle, "mono_class_is_enum", g_mono.class_is_enum);
  (void)resolve(handle, "mono_class_value_size", g_mono.class_value_size);
  (void)resolve(handle, "mono_gchandle_new", g_mono.gchandle_new);
  (void)resolve(handle, "mono_gchandle_new_weakref",
                g_mono.gchandle_new_weakref);
  (void)resolve(handle, "mono_gchandle_get_target", g_mono.gchandle_get_target);
  (void)resolve(handle, "mono_gchandle_free", g_mono.gchandle_free);
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL)) || \
    (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY)
  (void)resolve(handle, "mono_class_get_type", g_mono.class_get_type);
  (void)resolve(handle, "mono_array_length", g_mono.array_length);
  (void)resolve(handle, "mono_array_addr_with_size", g_mono.array_addr_with_size);
#endif
  if (!ok) return false;
  g_root = g_mono.root();
  return g_root && g_mono.attach(g_root);
}

MonoImage *dll_image(const char *filename) {
  const std::string path = std::string("/system_ex/common_ex/lib/") + filename;
  MonoAssembly *assembly = g_mono.open(g_root, path.c_str());
  return assembly ? g_mono.image(assembly) : nullptr;
}

std::string type_name(MonoType *type) {
  char *text = type ? g_mono.type_name(type) : nullptr;
  if (!text) return {};
  std::string name(text);
  g_mono.free(text);
  return name;
}

bool method_shape(const char *label, MonoMethod *method, const char *returns,
                  const char *arg0 = nullptr, const char *arg1 = nullptr,
                  std::string *observed_arg = nullptr) {
  if (!method || !returns || (observed_arg && (arg0 || arg1))) {
    LOG_ERROR("Mono shape %s: method missing or invalid expectation", label);
    return false;
  }
  MonoMethodSignature *sig = g_mono.method_signature(method);
  if (!sig) {
    LOG_ERROR("Mono shape %s: signature unavailable", label);
    return false;
  }
  uint32_t implementation_flags = 0;
  if (g_mono.method_flags(method, &implementation_flags) & 0x0010u) {
    LOG_ERROR("Mono shape %s: method is static", label);
    return false;
  }
  const uint32_t expected = arg1 ? 2u : (arg0 || observed_arg ? 1u : 0u);
  const uint32_t actual_count = g_mono.param_count(sig);
  const std::string actual_return = type_name(g_mono.return_type(sig));
  if (actual_count != expected || actual_return != returns) {
    LOG_ERROR("Mono shape %s: params=%u expected=%u return=%s expected=%s",
              label, actual_count, expected, actual_return.c_str(), returns);
    return false;
  }
  void *iter = nullptr;
  if (observed_arg) {
    MonoType *param = g_mono.param(sig, &iter);
    const std::string observed = type_name(param);
    if (observed.empty()) {
      LOG_ERROR("Mono shape %s: parameter type unavailable", label);
      return false;
    }
    *observed_arg = observed;
  } else {
    if (arg0) {
      const std::string observed = type_name(g_mono.param(sig, &iter));
      if (observed != arg0) {
        LOG_ERROR("Mono shape %s: parameter 0=%s expected=%s", label,
                  observed.c_str(), arg0);
        return false;
      }
    }
    if (arg1) {
      const std::string observed = type_name(g_mono.param(sig, &iter));
      if (observed != arg1) {
        LOG_ERROR("Mono shape %s: parameter 1=%s expected=%s", label,
                  observed.c_str(), arg1);
        return false;
      }
    }
  }
  return true;
}

bool resolve_methods(uint64_t &run_address, uint64_t &query_address) {
  MonoImage *react = dll_image("ReactNative.PUI.dll");
  MonoImage *db = dll_image("Sce.Vsh.Accessor.Db.dll");
  if (!react || !db) {
    LOG_ERROR("Mono shape: ReactNative.PUI.dll=%d Sce.Vsh.Accessor.Db.dll=%d",
              react != nullptr, db != nullptr);
    return false;
  }
  const char *ns = "ReactNative.JavaScriptCore.Executor";
  g_executor = g_mono.klass(react, ns, "JSJavaScriptExecutor");
  if (!g_executor) {
    LOG_ERROR("Mono shape: JSJavaScriptExecutor class missing");
    return false; // 11.40+ path; older JSC requires separate review.
  }
  g_get_name = g_mono.method(g_executor, "get_Name", 0);
  g_eval = g_mono.method(g_executor, "EvalScript", 2);
  MonoMethod *run = g_mono.method(g_executor, "RunScript", 1);
  MonoClass *accessor = g_mono.klass(db, "Sce.Vsh.Accessor.Db",
                                     "AppBrowseItemAccessor");
  if (!accessor) {
    LOG_ERROR("Mono shape: AppBrowseItemAccessor class missing");
    return false;
  }
  MonoMethod *query = g_mono.method(accessor, "BuildWhereClause", 1);
  std::string run_arg, bind_arg;
  if (!method_shape("get_Name/0", g_get_name, "System.String") ||
      !method_shape("EvalScript/2", g_eval, "System.Void", "System.String",
                    "System.String") ||
      !method_shape("RunScript/1", run, "System.Void", nullptr, nullptr,
                    &run_arg) ||
      !method_shape("BuildWhereClause/1", query, "System.String", nullptr,
                    nullptr, &bind_arg))
    return false;
  LOG_INFO("Mono RunScript bundle type: %s; BuildWhereClause bind type: %s",
           run_arg.c_str(), bind_arg.c_str());
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  g_store_run_arg = homebrew_tab::describe_store_run_arg(run_arg);
#endif
  run_address = g_mono.compile(run);
  query_address = g_mono.compile(query);
  for (MonoClass *k = accessor; k && !g_content_limit; k = g_mono.parent(k))
    g_content_limit = g_mono.field(k, "contentLimit");
  if (!g_content_limit) {
    LOG_ERROR("Mono shape: contentLimit field missing");
    return false;
  }
  MonoType *type = g_mono.field_type(g_content_limit);
  char *name = type ? g_mono.type_name(type) : nullptr;
  const bool int32_field = name && std::strcmp(name, "System.Int32") == 0;
  if (!int32_field)
    LOG_ERROR("Mono shape: contentLimit type=%s expected=System.Int32",
              name ? name : "(unavailable)");
  if (name) g_mono.free(name);
  for (MonoClass *k = accessor; k; k = g_mono.parent(k)) {
    if (!g_probe_space_field)
      g_probe_space_field = g_mono.field(k, "filterTypeDispLocationSpace");
    if (!g_probe_switcher_field)
      g_probe_switcher_field =
          g_mono.field(k, "filterTypeDispLocationExperienceSwitcher");
  }
  const auto probe_enum = [](MonoClassField *&field, int &code,
                             const char *part) {
    if (!field || !g_mono.type_code || !g_mono.class_from_type ||
        !g_mono.class_is_enum || !g_mono.class_value_size) {
      field = nullptr;
      return;
    }
    MonoType *field_type = g_mono.field_type(field);
    const std::string name = type_name(field_type);
    const int observed = field_type ? g_mono.type_code(field_type) : -1;
    MonoClass *field_class = observed == 0x11
                                 ? g_mono.class_from_type(field_type)
                                 : nullptr;
    const bool is_enum = field_class && g_mono.class_is_enum(field_class);
    const int size = is_enum ? g_mono.class_value_size(field_class, nullptr) : -1;
    if (name.find(part) != std::string::npos &&
        homebrew_tab::probe_enum_fits_raw64(observed, is_enum, size)) {
      code = observed;
    } else {
      field = nullptr;
    }
  };
  probe_enum(g_probe_space_field, g_probe_space_type, "DispLocationSpace");
  probe_enum(g_probe_switcher_field, g_probe_switcher_type,
             "ExperienceSwitcher");
  return run_address && query_address && int32_field;
}

bool foreign_jump(const uint8_t *code) {
  // Known native detour/prelude forms. Never intentionally chain a foreign hook.
  return (code[0] == 0xff && code[1] == 0x25) ||
         code[0] == 0xe9 || code[0] == 0xeb ||
         (code[0] == 0x48 && code[1] == 0xb8 && code[10] == 0xff &&
          code[11] == 0xe0) ||
         (code[0] == 0x49 && code[1] == 0xbb && code[10] == 0x41 &&
          code[11] == 0xff && code[12] == 0xe3);
}

enum class TargetReject {
  none, missing_or_unaligned, protection_unavailable, not_executable,
  copy_failed, foreign_jump, trap_or_zero, unknown_prologue
};

struct TargetCheck {
  TargetReject reason = TargetReject::none;
  int first_protection = -1;
  int last_protection = -1;
  int copy_result = 0;
  bool copied = false;
};

const char *target_reject_name(TargetReject reason) {
  switch (reason) {
  case TargetReject::none: return "ok";
  case TargetReject::missing_or_unaligned: return "missing_or_unaligned";
  case TargetReject::protection_unavailable: return "protection_unavailable";
  case TargetReject::not_executable: return "not_executable";
  case TargetReject::copy_failed: return "copy_failed";
  case TargetReject::foreign_jump: return "foreign_jump";
  case TargetReject::trap_or_zero: return "trap_or_zero";
  case TargetReject::unknown_prologue: return "unknown_prologue";
  }
  return "unknown";
}

bool safe_target(pid_t pid, uint64_t address, uint8_t (&code)[16],
                 TargetCheck *diagnostic = nullptr) {
  TargetCheck local{};
  TargetCheck &check = diagnostic ? *diagnostic : local;
  check = {};
  std::memset(code, 0, sizeof(code));
  if (!address || (address & 15)) {
    check.reason = TargetReject::missing_or_unaligned;
    return false;
  }
  const int first = kernel_get_vmem_protection(pid, address, 1);
  const int last = kernel_get_vmem_protection(pid, address + 29, 1);
  check.first_protection = first;
  check.last_protection = last;
  if (first < 0 || last < 0) {
    check.reason = TargetReject::protection_unavailable;
    return false;
  }
  if (!(first & PROT_EXEC) || !(last & PROT_EXEC)) {
    check.reason = TargetReject::not_executable;
    return false;
  }
  // PS5 text is commonly execute-only. Read via the kernel mapping without
  // changing page protections; PrepareDetour performs the later mprotect.
  check.copy_result = onion_proc_copyout(pid, address, code, sizeof(code));
  if (check.copy_result != 0) {
    check.reason = TargetReject::copy_failed;
    return false;
  }
  check.copied = true;
  if (foreign_jump(code)) {
    check.reason = TargetReject::foreign_jump;
    return false;
  }
  if (code[0] == 0xcc || code[0] == 0x00) {
    check.reason = TargetReject::trap_or_zero;
    return false;
  }
  // AOT x64 method entry must begin with a stack/frame or saved-register
  // prologue. An unfamiliar build is left untouched for explicit review.
  const bool safe = code[0] == 0x55 || code[0] == 0x48 || code[0] == 0x41 ||
                    code[0] == 0x53 || code[0] == 0x56 || code[0] == 0x57;
  if (!safe) check.reason = TargetReject::unknown_prologue;
  return safe;
}

#if defined(HBT_STORE_TARGET_RETRY) && HBT_STORE_TARGET_RETRY
bool safe_target_bounded(pid_t pid, uint64_t address, uint8_t (&code)[16],
                         TargetCheck &diagnostic, unsigned &attempts) {
  return homebrew_tab::retry_store_target(
      [&] {
        if (safe_target(pid, address, code, &diagnostic))
          return homebrew_tab::StoreTargetProbeResult::safe;
        return diagnostic.reason == TargetReject::protection_unavailable
            ? homebrew_tab::StoreTargetProbeResult::protection_unavailable
            : homebrew_tab::StoreTargetProbeResult::rejected;
      },
      [] { usleep(150000); }, attempts);
}
#endif

void target_bytes_hex(const uint8_t (&code)[16], bool copied,
                      char (&out)[33]) {
  if (!copied) {
    std::strcpy(out, "not_read");
    return;
  }
  static constexpr char digits[] = "0123456789abcdef";
  for (std::size_t i = 0; i < sizeof(code); ++i) {
    out[i * 2] = digits[code[i] >> 4];
    out[i * 2 + 1] = digits[code[i] & 15];
  }
  out[32] = '\0';
}

bool console_method_shape(MonoMethod *method) {
  if (!method) return false;
  MonoMethodSignature *signature = g_mono.method_signature(method);
  if (!signature || g_mono.param_count(signature) != 4 ||
      type_name(g_mono.return_type(signature)) != "System.Void")
    return false;
  uint32_t implementation_flags = 0;
  if (!(g_mono.method_flags(method, &implementation_flags) & 0x0010u))
    return false; // ConsoleLog is static; unlike the instance RunScript hook.
  const char *expected[] = {"System.String", "System.Int32",
                            "System.IntPtr", "System.IntPtr"};
  void *iter = nullptr;
  for (const char *wanted : expected)
    if (type_name(g_mono.param(signature, &iter)) != wanted) return false;
  return true;
}

void console_log_hook(MonoString *message, int level, void *a, void *b) {
  // All ordinary ConsoleLog traffic is an immediate pass-through. The only
  // diagnostic work is a short UTF-16 prefix check and fixed-slot copy.
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 22 && length <= 64) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeNativeHandoffFields> parsed{};
      if (homebrew_tab::parse_runtime_native_handoff_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_native_handoff_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_native_handoff_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 17 && length <= 37) {
      std::array<std::uint32_t, 5> parsed{};
      if (homebrew_tab::parse_runtime_public_feed_status(
              g_mono.string_chars(message), length, parsed)) {
        g_runtime_public_js_polls.store(parsed[0], std::memory_order_relaxed);
        g_runtime_public_js_accepted.store(parsed[1], std::memory_order_relaxed);
        g_runtime_public_js_rejected.store(parsed[2], std::memory_order_relaxed);
        g_runtime_public_js_refresh.store(parsed[3], std::memory_order_relaxed);
        g_runtime_public_js_errors.store(parsed[4], std::memory_order_relaxed);
        g_runtime_family_revision.fetch_add(1, std::memory_order_release);
        return;
      }
    }
    if (length >= 107 && length <= 307) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyStatusFields> parsed{};
      if (homebrew_tab::parse_runtime_family_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_status_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_status_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 51 && length <= 152) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyActionFields> parsed{};
      if (homebrew_tab::parse_runtime_family_action_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_action_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_action_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 23 && length <= 80) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyRouteLatencyFields> parsed{};
      if (homebrew_tab::parse_runtime_family_route_latency_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_route_latency_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_route_latency_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 28 && length <= 82) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyPageFields> parsed{};
      if (homebrew_tab::parse_runtime_family_page_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_page_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_page_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 19 && length <= 49) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyImageFields> parsed{};
      if (homebrew_tab::parse_runtime_family_image_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_image_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_image_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 12 && length <= 24) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyScanFields> parsed{};
      if (homebrew_tab::parse_runtime_family_scan_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_scan_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_scan_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 39 && length <= 115) {
      std::array<std::uint32_t,
          homebrew_tab::kRuntimeFamilyInstallFields> parsed{};
      if (homebrew_tab::parse_runtime_family_install_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_runtime_family_install_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_runtime_family_install_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
  }
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 58 && length <= 128) {
      std::array<std::uint32_t,
          homebrew_tab::kStoreBgsTimingStatusFields> parsed{};
      if (homebrew_tab::parse_store_bgs_timing_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_store_bgs_timing_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_store_bgs_timing_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 26 && length <= 128) {
      std::array<std::int32_t,
          homebrew_tab::kSystemExperienceStatusFields> parsed{};
      if (homebrew_tab::parse_system_experience_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t i = 0; i < parsed.size(); ++i)
          g_system_experience_values[i].store(
              parsed[i], std::memory_order_relaxed);
        g_system_experience_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
  }
#endif
#if (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    // "kfct20v|" followed by 14 one-or-two-digit values and 13 separators.
    if (length >= 35 && length <= 49) {
      const auto *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfct20v|";
      bool matched = chars != nullptr;
      for (int i = 0; matched && i < 8; ++i)
        matched = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (matched) {
        unsigned parsed[14]{};
        int pos = 8;
        bool valid = true;
        for (unsigned slot = 0; valid && slot < 14; ++slot) {
          if (pos >= length || chars[pos] < '0' || chars[pos] > '9') {
            valid = false;
            break;
          }
          unsigned value = 0;
          while (pos < length && chars[pos] >= '0' && chars[pos] <= '9') {
            value = value * 10 + static_cast<unsigned>(chars[pos] - '0');
            ++pos;
            if (value > 99) { valid = false; break; }
          }
          parsed[slot] = value;
          if (slot < 13) {
            if (pos >= length || chars[pos] != '|') valid = false;
            else ++pos;
          }
        }
        if (valid && pos == length) {
          for (unsigned slot = 0; slot < 14; ++slot)
            g_ten20_smoke_values[slot].store(parsed[slot],
                                            std::memory_order_relaxed);
          g_ten20_smoke_revision.fetch_add(1, std::memory_order_release);
          return;
        }
      }
    }
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
    // Nine bounded route fields, including exact landing and detail hits.
    if (length >= 25 && length <= 34) {
      const auto *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfct20r|";
      bool matched = chars != nullptr;
      for (int i = 0; matched && i < 8; ++i)
        matched = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (matched) {
        unsigned parsed[9]{};
        int pos = 8;
        bool valid = true;
        for (unsigned slot = 0; valid && slot < 9; ++slot) {
          if (pos >= length || chars[pos] < '0' || chars[pos] > '9') {
            valid = false;
            break;
          }
          unsigned value = 0;
          while (pos < length && chars[pos] >= '0' && chars[pos] <= '9') {
            value = value * 10 + static_cast<unsigned>(chars[pos] - '0');
            ++pos;
            if (value > 99) { valid = false; break; }
          }
          parsed[slot] = value;
          if (slot < 8) {
            if (pos >= length || chars[pos] != '|') valid = false;
            else ++pos;
          }
        }
        if (valid && pos == length) {
          for (unsigned slot = 0; slot < 9; ++slot)
            g_ten20_route_values[slot].store(parsed[slot],
                                             std::memory_order_relaxed);
          g_ten20_smoke_revision.fetch_add(1, std::memory_order_release);
          return;
        }
      }
    }
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (length >= 19 && length <= 34) {
      std::array<std::uint32_t,
          homebrew_tab::kNativeDynamicLateFactoryStatusFields> parsed{};
      if (homebrew_tab::parse_native_dynamic_late_factory_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_dynamic_late_factory_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_dynamic_late_factory_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 23 && length <= 33) {
      std::array<std::uint32_t,
          homebrew_tab::kNativeDynamicOptionalRoleStatusFields> parsed{};
      if (homebrew_tab::parse_native_dynamic_optional_role_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_dynamic_optional_role_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_dynamic_optional_role_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 22 && length <= 43) {
      std::array<std::uint32_t,
          homebrew_tab::kNativeDynamicRequestStatusFields> parsed{};
      if (homebrew_tab::parse_native_dynamic_request_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_dynamic_request_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_dynamic_request_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 13 && length <= 16) {
      std::array<std::uint32_t,
          homebrew_tab::kNativeDynamicCatalogStatusFields> parsed{};
      if (homebrew_tab::parse_native_dynamic_catalog_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_dynamic_catalog_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_dynamic_catalog_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length == 23) {
      std::array<std::uint32_t,
          homebrew_tab::kNativeDynamicActionStatusFields> parsed{};
      if (homebrew_tab::parse_native_dynamic_action_status(
              g_mono.string_chars(message), length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_dynamic_action_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_dynamic_action_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
#endif
    if (length >= 19 && length <= 25) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeCartStatusFields> parsed{};
      if (homebrew_tab::parse_native_cart_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_cart_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_cart_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 19 && length <= 25) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeStockCatalogStatusFields> parsed{};
      if (homebrew_tab::parse_native_stock_catalog_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_stock_catalog_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_stock_catalog_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 23 && length <= 31) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeDiagnosticDetailStatusFields> parsed{};
      if (homebrew_tab::parse_native_diagnostic_detail_status(
              chars, length, 's', parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_select_detail_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_select_detail_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      if (homebrew_tab::parse_native_diagnostic_detail_status(
              chars, length, 'a', parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_account_detail_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_account_detail_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      if (homebrew_tab::parse_native_diagnostic_detail_status(
              chars, length, 'i', parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_install_detail_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_install_detail_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      if (homebrew_tab::parse_native_diagnostic_detail_status(
              chars, length, 'p', parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_install_poll_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_install_poll_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      if (homebrew_tab::parse_native_diagnostic_detail_status(
              chars, length, 'x', parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_install_press_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_install_press_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
    if (length >= 19 && length <= 23) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeDetailWaitStatusFields> parsed{};
      if (homebrew_tab::parse_native_detail_wait_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_detail_wait_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_detail_wait_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
    if (length >= 31 && length <= 43) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeLifecycleTraceFields> parsed{};
      if (homebrew_tab::parse_native_lifecycle_trace_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_lifecycle_trace_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_lifecycle_trace_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
#endif
#endif
    if (length >= 19 && length <= 25) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeAccountStageStatusFields> parsed{};
      if (homebrew_tab::parse_native_account_stage_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_account_stage_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_account_stage_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 15 && length <= 19) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeCategoryStatusFields> parsed{};
      if (homebrew_tab::parse_native_category_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_category_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_category_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    if (length >= 31 && length <= 43) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeCachedRouteStatusFields> parsed{};
      if (homebrew_tab::parse_native_cached_route_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_cached_route_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_cached_route_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
    // Twenty-one bounded counters from the private native-seed JS hook. The
    // diagnostic never sends account data, URLs, or errors through ConsoleLog.
    if (length >= 26 && length <= 35) {
      const auto *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfcsrch2|";
      bool matched = chars != nullptr;
      for (int i = 0; matched && i < 9; ++i)
        matched = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (matched) {
        unsigned parsed[9]{};
        int pos = 9;
        bool valid = true;
        for (unsigned slot = 0; valid && slot < 9; ++slot) {
          if (pos >= length || chars[pos] < '0' || chars[pos] > '9') {
            valid = false;
            break;
          }
          unsigned value = 0;
          while (pos < length && chars[pos] >= '0' && chars[pos] <= '9') {
            value = value * 10 + static_cast<unsigned>(chars[pos] - '0');
            ++pos;
            if (value > 99) { valid = false; break; }
          }
          parsed[slot] = value;
          if (slot < 8) {
            if (pos >= length || chars[pos] != '|') valid = false;
            else ++pos;
          }
        }
        if (valid && pos == length) {
          for (unsigned slot = 0; slot < 9; ++slot)
            g_native_search_flow_values[slot].store(
                parsed[slot], std::memory_order_relaxed);
          g_native_search_flow_revision.fetch_add(
              1, std::memory_order_release);
          return;
        }
      }
    }
    if (length >= 49 && length <= 70) {
      const auto *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfct20n|";
      bool matched = chars != nullptr;
      for (int i = 0; matched && i < 8; ++i)
        matched = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (matched) {
        unsigned parsed[21]{};
        int pos = 8;
        bool valid = true;
        for (unsigned slot = 0; valid && slot < 21; ++slot) {
          if (pos >= length || chars[pos] < '0' || chars[pos] > '9') {
            valid = false;
            break;
          }
          unsigned value = 0;
          while (pos < length && chars[pos] >= '0' && chars[pos] <= '9') {
            value = value * 10 + static_cast<unsigned>(chars[pos] - '0');
            ++pos;
            if (value > 99) { valid = false; break; }
          }
          parsed[slot] = value;
          if (slot < 20) {
            if (pos >= length || chars[pos] != '|') valid = false;
            else ++pos;
          }
        }
        if (valid && pos == length) {
          for (unsigned slot = 0; slot < 21; ++slot)
            g_ten20_native_seed_values[slot].store(
                parsed[slot], std::memory_order_relaxed);
          g_ten20_native_seed_revision.fetch_add(
              1, std::memory_order_release);
          return;
        }
      }
    }
    if (length >= 25 && length <= 128) {
      const auto *chars = g_mono.string_chars(message);
      std::array<std::uint32_t,
          homebrew_tab::kNativeCapabilityStatusFields> parsed{};
      if (homebrew_tab::parse_native_capability_status(
              chars, length, parsed)) {
        for (std::size_t slot = 0; slot < parsed.size(); ++slot)
          g_native_capability_values[slot].store(
              parsed[slot], std::memory_order_relaxed);
        g_native_capability_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      std::array<std::uint32_t,
          homebrew_tab::kNativeDiscoveryStatusFields> discovery{};
      if (homebrew_tab::parse_native_discovery_status(
              chars, length, discovery)) {
        for (std::size_t slot = 0; slot < discovery.size(); ++slot)
          g_native_discovery_values[slot].store(
              discovery[slot], std::memory_order_relaxed);
        g_native_discovery_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
      std::array<std::uint32_t,
          homebrew_tab::kNativeRelationStatusFields> relation{};
      if (homebrew_tab::parse_native_relation_status(
              chars, length, relation)) {
        for (std::size_t slot = 0; slot < relation.size(); ++slot)
          g_native_relation_values[slot].store(
              relation[slot], std::memory_order_relaxed);
        g_native_relation_revision.fetch_add(
            1, std::memory_order_release);
        return;
      }
    }
#endif
  }
#endif
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 117 && length <= 172) {
      const auto *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfct20x|";
      bool matched = chars != nullptr;
      for (int i = 0; matched && i < 8; ++i)
        matched = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (matched) {
        unsigned parsed[55]{};
        int pos = 8;
        bool valid = true;
        for (unsigned slot = 0; valid && slot < 55; ++slot) {
          if (pos >= length || chars[pos] < '0' || chars[pos] > '9') {
            valid = false;
            break;
          }
          unsigned value = 0;
          while (pos < length && chars[pos] >= '0' && chars[pos] <= '9') {
            value = value * 10 + static_cast<unsigned>(chars[pos] - '0');
            ++pos;
            if (value > 99) { valid = false; break; }
          }
          parsed[slot] = value;
          if (slot < 54) {
            if (pos >= length || chars[pos] != '|') valid = false;
            else ++pos;
          }
        }
        if (valid && pos == length) {
          for (unsigned slot = 0; slot < 55; ++slot)
            g_ten20_experience_values[slot].store(parsed[slot],
                                            std::memory_order_relaxed);
          g_ten20_experience_revision.fetch_add(1, std::memory_order_release);
          return;
        }
      }
    }
  }
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length == 12) {
      static constexpr char marker[] = "kfcseval1|ok";
      const auto *chars = g_mono.string_chars(message);
      bool exact = chars != nullptr;
      for (int i = 0; exact && i < length; ++i)
        exact = chars[i] == static_cast<std::uint16_t>(marker[i]);
      if (exact) {
        if (g_store_search_probe_in_flight.load(
                std::memory_order_acquire)) {
          g_store_search_ready_revision.store(
              g_store_search_executor_revision.load(
                  std::memory_order_acquire),
              std::memory_order_release);
          g_store_search_worker_probe_marker.store(true,
                                                    std::memory_order_release);
          g_store_search_delivery_ready.store(true,
                                               std::memory_order_release);
          g_store_search_revision.fetch_add(1, std::memory_order_release);
        }
        return;
      }
    }
    if (length >= 7 && length <= 96) {
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
      homebrew_tab::StoreSearchBackTelemetry search_back{};
      const auto search_back_result =
          homebrew_tab::parse_store_search_back_telemetry(
              g_mono.string_chars(message), length, search_back);
      if (search_back_result ==
          homebrew_tab::StoreSearchBackParse::accepted) {
        g_store_search_back_state.store(search_back.state,
            std::memory_order_relaxed);
        g_store_search_back_eligible.store(search_back.eligible,
            std::memory_order_relaxed);
        g_store_search_back_handled.store(search_back.handled,
            std::memory_order_relaxed);
        g_store_search_back_delegated.store(search_back.delegated,
            std::memory_order_relaxed);
        g_store_search_back_errors.store(search_back.errors,
            std::memory_order_relaxed);
        g_store_search_back_accepted.fetch_add(1,
            std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1,
            std::memory_order_release);
        return;
      }
      if (search_back_result ==
          homebrew_tab::StoreSearchBackParse::rejected) {
        g_store_search_back_rejected.fetch_add(1,
            std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1,
            std::memory_order_release);
        return;
      }
#endif
      const auto result = g_store_login_press_channel.push_message_utf16(
          g_mono.string_chars(message), length);
      if (result == homebrew_tab::StoreLoginPressResult::queued) {
        g_store_login_marker_queued.fetch_add(1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (result == homebrew_tab::StoreLoginPressResult::rejected) {
        g_store_login_marker_rejected.fetch_add(1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto login_category =
          g_store_login_press_channel.push_category_diagnostic_utf16(
              g_mono.string_chars(message), length);
      if (login_category ==
          homebrew_tab::StoreLoginCategoryDiagnosticResult::accepted) {
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (login_category ==
          homebrew_tab::StoreLoginCategoryDiagnosticResult::rejected) {
        g_store_login_category_diag_invalid.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto login_status =
          g_store_login_press_channel.push_status_diagnostic_utf16(
              g_mono.string_chars(message), length);
      if (login_status ==
          homebrew_tab::StoreLoginStatusDiagnosticResult::accepted) {
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (login_status ==
          homebrew_tab::StoreLoginStatusDiagnosticResult::rejected) {
        g_store_login_status_diag_invalid.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto login_route =
          g_store_login_press_channel.push_route_diagnostic_utf16(
              g_mono.string_chars(message), length);
      if (login_route ==
          homebrew_tab::StoreLoginRouteDiagnosticResult::accepted) {
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (login_route ==
          homebrew_tab::StoreLoginRouteDiagnosticResult::rejected) {
        g_store_login_route_diag_invalid.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto login_navigation =
          g_store_login_press_channel.push_navigation_diagnostic_utf16(
              g_mono.string_chars(message), length);
      if (login_navigation ==
          homebrew_tab::StoreLoginNavigationDiagnosticResult::accepted) {
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (login_navigation ==
          homebrew_tab::StoreLoginNavigationDiagnosticResult::rejected) {
        g_store_login_navigation_diag_invalid.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto login_openurl =
          g_store_login_press_channel.push_openurl_diagnostic_utf16(
              g_mono.string_chars(message), length);
      if (login_openurl ==
          homebrew_tab::StoreLoginOpenUrlDiagnosticResult::accepted) {
        g_store_login_openurl_diag_accepted.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (login_openurl ==
          homebrew_tab::StoreLoginOpenUrlDiagnosticResult::rejected) {
        g_store_login_openurl_diag_invalid.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto search = g_store_search_press_channel.push_message_utf16(
          g_mono.string_chars(message), length);
      if (search == homebrew_tab::StoreSearchPressResult::queued) {
        g_store_search_marker_queued.fetch_add(1, std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (search == homebrew_tab::StoreSearchPressResult::rejected) {
        g_store_search_marker_rejected.fetch_add(1,
                                                  std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      const auto diagnostic = g_store_search_diagnostic.push_message_utf16(
          g_mono.string_chars(message), length);
      if (diagnostic == homebrew_tab::StoreSearchDiagnosticResult::accepted) {
        homebrew_tab::StoreSearchDiagnosticSnapshot snapshot{};
        if (g_store_search_diagnostic.take_latest(snapshot)) {
          g_store_search_diag_phase.store(snapshot.phase,
                                          std::memory_order_relaxed);
          g_store_search_diag_state.store(snapshot.observer_state,
                                          std::memory_order_relaxed);
          g_store_search_diag_presses.store(snapshot.observer_presses,
                                            std::memory_order_relaxed);
          g_store_search_diag_observer_rejected.store(
              snapshot.observer_rejected, std::memory_order_relaxed);
          g_store_search_diag_errors.store(snapshot.observer_errors,
                                           std::memory_order_relaxed);
          g_store_search_diag_utility_state.store(snapshot.utility_state,
                                                  std::memory_order_relaxed);
          g_store_search_diag_decorated.store(snapshot.utility_decorated,
                                              std::memory_order_relaxed);
          g_store_search_diag_routed.store(snapshot.utility_routed_search,
                                           std::memory_order_relaxed);
          g_store_search_diag_full_active.store(snapshot.full_active,
                                                std::memory_order_relaxed);
          g_store_search_diag_utility_views.store(
              snapshot.utility_views_committed, std::memory_order_relaxed);
          g_store_search_diag_button_nav.store(snapshot.button_navigations,
                                               std::memory_order_relaxed);
        }
        g_store_search_diag_accepted.fetch_add(1,
                                               std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (diagnostic == homebrew_tab::StoreSearchDiagnosticResult::rejected) {
        g_store_search_diag_rejected.fetch_add(1,
                                               std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
      homebrew_tab::StoreInstallNavigationSnapshot install{};
      const auto install_diagnostic =
          homebrew_tab::parse_install_navigation_telemetry(
              g_mono.string_chars(message), length, install);
      if (install_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::recorded) {
        static constexpr const char *states[] = {
            "idle", "armed", "captured", "ready", "entry_missed",
            "unsupported_export", "unsupported_table", "stopped"};
        for (unsigned i = 0; i < 8; ++i)
          if (std::strcmp(install.state.data(), states[i]) == 0)
            g_store_install_navigation_telemetry_state.store(
                i, std::memory_order_relaxed);
        g_store_install_navigation_telemetry_calls.store(
            install.calls, std::memory_order_relaxed);
        g_store_install_navigation_telemetry_matches.store(
            install.matches, std::memory_order_relaxed);
        g_store_install_navigation_telemetry_errors.store(
            install.errors, std::memory_order_relaxed);
        {
          std::lock_guard<std::mutex> lock(
              g_store_install_navigation_suffix_mutex);
          std::memcpy(g_store_install_navigation_product_suffix,
                      install.product_suffix.data(), 17);
        }
        g_store_install_navigation_telemetry_messages.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (install_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::rejected) {
        g_store_install_navigation_telemetry_rejected.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      homebrew_tab::StoreInstallPollSnapshot install_poll{};
      const auto poll_diagnostic =
          homebrew_tab::parse_install_poll_telemetry(
              g_mono.string_chars(message), length, install_poll);
      if (poll_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::recorded) {
        g_store_install_poll_heartbeat.store(install_poll.heartbeat,
                                             std::memory_order_relaxed);
        g_store_install_poll_started.store(install_poll.started,
                                           std::memory_order_relaxed);
        g_store_install_poll_settled.store(install_poll.settled,
                                           std::memory_order_relaxed);
        g_store_install_poll_failures.store(install_poll.failures,
                                            std::memory_order_relaxed);
        g_store_install_poll_in_flight.store(install_poll.in_flight,
                                             std::memory_order_relaxed);
        g_store_install_poll_timer_armed.store(install_poll.timer_armed,
                                               std::memory_order_relaxed);
        g_store_install_poll_messages.fetch_add(1,
                                                std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (poll_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::rejected) {
        g_store_install_poll_rejected.fetch_add(1,
                                                std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      homebrew_tab::StoreInstallActionRouteSnapshot install_route{};
      const auto install_route_diagnostic =
          homebrew_tab::parse_install_action_route_telemetry(
              g_mono.string_chars(message), length, install_route);
      if (install_route_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::recorded) {
        {
          std::lock_guard<std::mutex> lock(g_store_install_action_route_mutex);
          std::memcpy(g_store_install_action_target,
                      install_route.target_view.data(), 37);
          std::memcpy(g_store_install_action_route_source,
                      install_route.source.data(), 7);
          std::memcpy(g_store_install_action_route_name,
                      install_route.route_name.data(), 15);
          std::memcpy(g_store_install_action_route_view,
                      install_route.route_view.data(), 37);
        }
        g_store_install_action_route_sequence.store(
            install_route.sequence, std::memory_order_relaxed);
        g_store_install_action_route_messages.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (install_route_diagnostic ==
          homebrew_tab::StoreInstallNavigationTelemetryResult::rejected) {
        g_store_install_action_route_rejected.fetch_add(
            1, std::memory_order_relaxed);
        g_store_login_revision.fetch_add(1, std::memory_order_release);
        return;
      }
#endif
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
      const auto mailbox_status =
          g_store_search_mailbox_status.push_message_utf16(
              g_mono.string_chars(message), length);
      if (mailbox_status ==
          homebrew_tab::StoreSearchMailboxStatusResult::accepted) {
        homebrew_tab::StoreSearchMailboxStatusSnapshot snapshot{};
        if (g_store_search_mailbox_status.take_latest(snapshot)) {
          if (snapshot.phase == 5 && snapshot.submitted != 0)
            (void)g_store_search_mailbox.acknowledge(
                snapshot.request_tag, snapshot.last_sequence);
          g_store_search_mailbox_status_phase.store(
              snapshot.phase, std::memory_order_relaxed);
          g_store_search_mailbox_status_polls.store(
              snapshot.polls, std::memory_order_relaxed);
          g_store_search_mailbox_status_submitted.store(
              snapshot.submitted, std::memory_order_relaxed);
          g_store_search_mailbox_status_client_rejected.store(
              snapshot.rejected, std::memory_order_relaxed);
          g_store_search_mailbox_status_errors.store(
              snapshot.errors, std::memory_order_relaxed);
        }
        g_store_search_mailbox_status_accepted.fetch_add(
            1, std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
      if (mailbox_status ==
          homebrew_tab::StoreSearchMailboxStatusResult::rejected) {
        g_store_search_mailbox_status_rejected.fetch_add(
            1, std::memory_order_relaxed);
        g_store_search_revision.fetch_add(1, std::memory_order_release);
        return;
      }
#endif
    }
  }
#endif
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
  if (g_store_system_openurl_eval.load(std::memory_order_acquire) == 1 &&
      message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 8 && length <= 67) {
      homebrew_tab::StoreSystemOpenUrlSnapshot snapshot{};
      const auto result = homebrew_tab::parse_store_system_openurl_telemetry(
          g_mono.string_chars(message), length, snapshot);
      if (result ==
          homebrew_tab::StoreSystemOpenUrlTelemetryResult::recorded) {
        const unsigned values[] = {
            snapshot.state, snapshot.calls, snapshot.category,
            snapshot.detail, snapshot.confirmation, snapshot.search,
            snapshot.sign_in, snapshot.unmatched, snapshot.errors,
            snapshot.shape};
        for (std::size_t i = 0; i < 10; ++i)
          g_store_system_openurl_values[i].store(values[i],
              std::memory_order_relaxed);
        g_store_system_openurl_messages.fetch_add(1,
            std::memory_order_relaxed);
        g_store_system_openurl_revision.fetch_add(1,
            std::memory_order_release);
        return; // Count-only diagnostic; no navigation or install dispatch.
      }
      if (result ==
          homebrew_tab::StoreSystemOpenUrlTelemetryResult::rejected) {
        g_store_system_openurl_rejected.fetch_add(1,
            std::memory_order_relaxed);
        g_store_system_openurl_revision.fetch_add(1,
            std::memory_order_release);
        return;
      }
    }
  }
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
  if (g_store_system_nav_shape_eval.load(std::memory_order_acquire) == 1 &&
      message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 27 && length <= 38) {
      homebrew_tab::StoreSystemNavigationShapeSnapshot snapshot{};
      const auto result = homebrew_tab::parse_store_system_navigation_shape(
          g_mono.string_chars(message), length, snapshot);
      if (result ==
          homebrew_tab::StoreSystemNavigationShapeResult::recorded) {
        const unsigned values[] = {
            snapshot.attempted, snapshot.stage, snapshot.depth,
            snapshot.ref, snapshot.dispatch, snapshot.errors};
        for (std::size_t i = 0; i < 6; ++i)
          g_store_system_nav_shape_values[i].store(values[i],
              std::memory_order_relaxed);
        g_store_system_nav_shape_messages.fetch_add(1,
            std::memory_order_relaxed);
        g_store_system_nav_shape_revision.fetch_add(1,
            std::memory_order_release);
        return; // Numeric diagnostic only; no navigation or install dispatch.
      }
      if (result ==
          homebrew_tab::StoreSystemNavigationShapeResult::rejected) {
        g_store_system_nav_shape_rejected.fetch_add(1,
            std::memory_order_relaxed);
        g_store_system_nav_shape_revision.fetch_add(1,
            std::memory_order_release);
        return;
      }
    }
  }
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
  if (g_store_search_probe_installed.load(std::memory_order_acquire) &&
      message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 7 && length <= 6007) {
      const std::uint16_t *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfcss1|";
      bool ours = chars != nullptr;
      for (int i = 0; ours && i < 7; ++i)
        ours = chars[i] == static_cast<std::uint16_t>(prefix[i]);
      if (ours) {
        std::string report;
        report.reserve(static_cast<std::size_t>(length - 7));
        for (int i = 7; ours && i < length; ++i) {
          if (chars[i] < 32 || chars[i] > 126) ours = false;
          else report.push_back(static_cast<char>(chars[i]));
        }
        if (ours && !report.empty() && report.front() == '{' &&
            report.back() == '}') {
          std::lock_guard<std::mutex> lock(g_store_search_probe_mutex);
          g_store_search_probe_report.swap(report);
          g_store_search_probe_revision.fetch_add(1,
              std::memory_order_release);
          return;
        }
      }
    }
  }
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL && \
    (!defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD)
  if (g_store_cta_probe_arm_eval.load(std::memory_order_acquire) == 1 &&
      message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length == 45) {
      const std::uint16_t *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "kfcsp1|";
      bool valid = chars && (chars[7] == 'r' || chars[7] == 'p') &&
                   chars[8] == '|';
      for (int i = 0; valid && i < 7; ++i) valid = chars[i] == prefix[i];
      char view[37]{};
      for (int i = 0; valid && i < 36; ++i) {
        const std::uint16_t ch = chars[i + 9];
        const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
        valid = dash ? ch == '-' :
            ((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'));
        if (valid) view[i] = static_cast<char>(ch);
      }
      valid = valid && view[14] == '8' && view[19] == '8' &&
          view[21] == '0' && view[22] == '0' &&
          std::memcmp(view + 24, "4b4643444554", 12) == 0;
      if (valid) {
        {
          std::lock_guard<std::mutex> lock(g_store_cta_probe_mutex);
          std::memcpy(g_store_cta_probe_last_view, view, sizeof(view));
        }
        if (chars[7] == 'r')
          g_store_cta_probe_renders.fetch_add(1, std::memory_order_relaxed);
        else g_store_cta_probe_presses.fetch_add(1, std::memory_order_relaxed);
        g_store_cta_probe_revision.fetch_add(1, std::memory_order_release);
        return; // Diagnostic only; no Store action or installer dispatch.
      }
    }
  }
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
  if (message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
    if (length == 8) {
      const std::uint16_t *chars = g_mono.string_chars(message);
      static constexpr char replay_prefix[] = "kfcrp1|";
      bool replay = chars != nullptr && chars[7] >= '0' && chars[7] <= '4';
      for (int i = 0; replay && i < 7; ++i)
        replay = chars[i] == static_cast<std::uint16_t>(replay_prefix[i]);
      if (replay) {
        g_store_install_observer_replay_outcome.store(
            static_cast<unsigned>(chars[7] - '0'),
            std::memory_order_release);
        return; // Diagnostic only; this never grants install consent.
      }
    }
#endif
    if (length >= 7) {
      std::uint64_t ready_epoch = 0;
      const auto result = g_store_press_channel.push_message_utf16(
          g_mono.string_chars(message), length, &ready_epoch);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      if (result == homebrew_tab::StorePressMessageResult::observer_ready &&
          ready_epoch)
        g_store_install_observer_ready_epoch.store(
            ready_epoch, std::memory_order_release);
#endif
      if (result != homebrew_tab::StorePressMessageResult::unrelated) return;
    }
  }
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  if (g_store_status_capture_armed.load(std::memory_order_relaxed) &&
      message && g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 13 && length <= 96) {
      const std::uint16_t *chars = g_mono.string_chars(message);
      std::array<std::uint32_t, homebrew_tab::kStoreVisualStatusFields> values{};
      if (g_store_status_samples.load(std::memory_order_relaxed) < 2 &&
          homebrew_tab::parse_store_visual_status(chars, length, values)) {
        for (std::size_t i = 0; i < values.size(); ++i)
          g_store_status_values[i].store(values[i], std::memory_order_relaxed);
        g_store_status_received.store(true, std::memory_order_release);
        g_store_status_samples.fetch_add(1, std::memory_order_acq_rel);
        return; // Swallow only the strict numeric Store diagnostic.
      }
      std::array<std::uint32_t, 4> canary{};
      if (!g_store_canary_response_received.load(std::memory_order_relaxed) &&
          homebrew_tab::parse_store_visual_canary(chars, length, canary)) {
        for (std::size_t i = 0; i < canary.size(); ++i)
          g_store_canary_flags[i].store(canary[i], std::memory_order_relaxed);
        g_store_canary_response_received.store(true,
                                                std::memory_order_release);
        return;
      }
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
      std::array<std::uint32_t, 5> bgs{};
      if (g_store_bgs_capture_armed.load(std::memory_order_relaxed) &&
          !g_store_bgs_report_received.load(std::memory_order_relaxed) &&
          homebrew_tab::parse_store_bgs_observer(chars, length, bgs)) {
        for (std::size_t i = 0; i < bgs.size(); ++i)
          g_store_bgs_values[i].store(bgs[i], std::memory_order_relaxed);
        g_store_bgs_report_received.store(true, std::memory_order_release);
        return;
      }
      std::array<std::uint32_t, 7> shim{};
      if (!g_store_bgs_shim_status_received.load(std::memory_order_relaxed) &&
          homebrew_tab::parse_store_bgs_shim(chars, length, shim)) {
        for (std::size_t i = 0; i < shim.size(); ++i)
          g_store_bgs_shim_values[i].store(shim[i], std::memory_order_relaxed);
        g_store_bgs_shim_status_received.store(true, std::memory_order_release);
        return;
      }
#endif
    }
  }
#endif
  if (g_shape_bridge_armed.load(std::memory_order_relaxed) && message &&
      g_mono.string_length && g_mono.string_chars) {
    const int length = g_mono.string_length(message);
    if (length >= 7) {
      const uint16_t *chars = g_mono.string_chars(message);
      static constexpr char prefix[] = "hbtsp1|";
      bool ours = chars != nullptr;
      for (int i = 0; ours && i < 7; ++i)
        ours = chars[i] == static_cast<uint16_t>(prefix[i]);
      if (ours && g_shape_probe.push(chars, length)) {
        return; // Do not send our diagnostic to the system console log.
      }
    }
  }
  if (g_console_original) g_console_original(message, level, a, b);
}

[[maybe_unused]] bool install_optional_console_bridge(pid_t pid) {
#if defined(HBT_TEN20_DISABLE_CONSOLE_BRIDGE) && HBT_TEN20_DISABLE_CONSOLE_BRIDGE
  if (ten20_visual_smoke_opted_in()) return false;
#endif
  if (!shape_probe_opted_in() && !store_visual_probe_opted_in() &&
      !ten20_experience_probe_opted_in() &&
      !ten20_visual_smoke_opted_in()) return false;
  if (!g_mono.string_length || !g_mono.string_chars) {
    LOG_WARN("Shape probe disabled: Mono string length/chars unavailable");
    return false;
  }
  MonoMethod *method = g_mono.method(g_executor, "ConsoleLog", 4);
  if (!console_method_shape(method)) {
    LOG_WARN("Shape probe disabled: ConsoleLog/4 signature differs");
    return false;
  }
  const uint64_t address = g_mono.compile(method);
  uint8_t original[16] = {};
  if (!safe_target(pid, address, original)) {
    LOG_WARN("Shape probe disabled: ConsoleLog occupied or unknown prelude");
    return false;
  }
  if (!PrepareDetour(address, reinterpret_cast<void *>(&console_log_hook),
                     &g_console_hook, false)) {
    LOG_WARN("Shape probe disabled: ConsoleLog detour preparation failed");
    return false;
  }
  if (std::memcmp(g_console_hook.patch.expected, original, sizeof(original))) {
    AbortDetour(&g_console_hook);
    LOG_WARN("Shape probe disabled: ConsoleLog changed during preparation");
    return false;
  }
  g_console_original = reinterpret_cast<ConsoleLog>(g_console_hook.trampoline);
  if (!g_console_original || !CommitDetour(&g_console_hook, false)) {
    AbortDetour(&g_console_hook);
    g_console_original = nullptr;
    LOG_WARN("Shape probe disabled: ConsoleLog detour commit failed");
    return false;
  }
  g_shape_bridge_armed.store(shape_probe_opted_in(),
                             std::memory_order_release);
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  g_store_status_bridge_available.store(true, std::memory_order_release);
#endif
  LOG_INFO("Opt-in ConsoleLog diagnostic bridge armed");
  return true;
}

uint64_t monotonic_ms() {
  timespec now{};
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 || now.tv_sec < 0 ||
      now.tv_nsec < 0 || now.tv_nsec >= 1000000000L)
    return 0;
  return static_cast<uint64_t>(now.tv_sec) * 1000 +
         static_cast<uint64_t>(now.tv_nsec) / 1000000;
}

// Called by PUI.Application.Update on ShellUI's managed UI thread, never by
// the injector worker or Home's JavaScript executor. The hook is one-shot.
void update_hook(MonoObject *instance) {
  if (g_reload_pending.load(std::memory_order_acquire)) {
    const uint64_t now = monotonic_ms();
    if (!now) {
      g_reload_pending.store(false, std::memory_order_release);
      LOG_WARN("Home auto reload: monotonic clock unavailable; manual reload required");
    } else if (g_home_evaluated.load(std::memory_order_acquire)) {
      // A natural Home start already evaluated our prelude.
      g_reload_pending.store(false, std::memory_order_release);
    } else if (homebrew_tab::home_reload_due(
                   now, g_hooks_published_ms.load(std::memory_order_acquire),
                   g_home_started_ms.load(std::memory_order_acquire),
                   g_home_evaluated.load(std::memory_order_acquire)) &&
               g_reload_pending.exchange(false, std::memory_order_acq_rel)) {
      // Recheck immediately before the one call; another thread may have
      // begun Home while this Update frame was waiting for the clock.
      if (!g_home_evaluated.load(std::memory_order_acquire) && !disabled()) {
        MonoDomain *domain = g_mono.domain();
        MonoString *title = domain ? g_mono.string_new(domain, "NPXS40002") : nullptr;
        if (title && g_reload_method) {
          void *args[] = {title};
          MonoObject *exception = nullptr;
          LOG_INFO("Home auto reload: applying NPXS40002 on PUI UI thread");
          (void)g_mono.invoke(g_reload_method, nullptr, args, &exception);
          if (exception)
            LOG_WARN("Home auto reload: ReloadApp raised a managed exception");
        } else {
          LOG_WARN("Home auto reload: UI Mono domain/string unavailable; manual reload required");
        }
      }
    }
  }
  Update original = g_update_original.load(std::memory_order_acquire);
  if (original) original(instance);
}

#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
using UiAppPin = homebrew_tab::MonoPinnedObjectSet<MonoObject, 1>;
using UiScenePins = homebrew_tab::MonoPinnedObjectSet<MonoObject, 9>;

// This separately opted-in stage runs only on the hooked PUI Update thread.
// It never logs scene text, writes a file, or publishes an Install decision.
bool store_ui_focused_getter_shape(MonoMethod *method) {
  if (!method) return false;
  MonoMethodSignature *signature = g_mono.method_signature(method);
  if (!signature || g_mono.param_count(signature) != 0) return false;
  std::uint32_t implementation_flags = 0;
  if (g_mono.method_flags(method, &implementation_flags) & 0x0010u)
    return false;
  const std::string returned = type_name(g_mono.return_type(signature));
  return returned.find("Scene") != std::string::npos;
}

homebrew_tab::StoreUiSceneKind store_ui_scene_kind(
    MonoObject *scene, homebrew_tab::StoreUiSceneStatus &status) {
  using homebrew_tab::StoreUiSceneKind;
  using homebrew_tab::StoreUiSceneStatus;
  MonoObject *exception = nullptr;
  MonoString *managed = g_mono.object_to_string(scene, &exception);
  if (exception) {
    status = StoreUiSceneStatus::managed_exception;
    return StoreUiSceneKind::unknown;
  }
  UiAppPin string_pin(g_mono.gchandle_new, g_mono.gchandle_get_target,
                      g_mono.gchandle_free);
  MonoObject *pinned = string_pin.pin(reinterpret_cast<MonoObject *>(managed));
  if (!pinned) {
    status = StoreUiSceneStatus::pin_failed;
    return StoreUiSceneKind::unknown;
  }
  char *utf8 = g_mono.utf8(reinterpret_cast<MonoString *>(pinned));
  if (!utf8) {
    status = StoreUiSceneStatus::invalid_text;
    return StoreUiSceneKind::unknown;
  }
  const std::size_t length = strnlen(utf8, 97);
  bool valid = length > 0 && length <= 96;
  for (std::size_t index = 0; valid && index < length; ++index) {
    const auto ch = static_cast<unsigned char>(utf8[index]);
    if (ch < 0x20 || ch > 0x7e || ch == '|' || ch == '=') valid = false;
  }
  const StoreUiSceneKind kind = valid
      ? homebrew_tab::classify_store_ui_scene_text(
            std::string_view(utf8, length))
      : StoreUiSceneKind::unknown;
  g_mono.free(utf8);
  if (!valid) status = StoreUiSceneStatus::invalid_text;
  return kind;
}

homebrew_tab::StoreUiSceneObservation sample_store_ui_scene(
    MonoObject *application) {
  using homebrew_tab::StoreUiSceneKind;
  using homebrew_tab::StoreUiSceneObservation;
  using homebrew_tab::StoreUiSceneStatus;
  StoreUiSceneObservation sample{};
  if (!application || !g_store_ui_focused_scene ||
      !g_mono.object_to_string || !g_mono.gchandle_new ||
      !g_mono.gchandle_get_target || !g_mono.gchandle_free) {
    sample.status = StoreUiSceneStatus::api_missing;
    return sample;
  }
  MonoObject *exception = nullptr;
  MonoObject *scene = g_mono.invoke(g_store_ui_focused_scene, application,
                                    nullptr, &exception);
  if (exception) {
    sample.status = StoreUiSceneStatus::managed_exception;
    return sample;
  }
  if (!scene) {
    sample.status = StoreUiSceneStatus::null_scene;
    return sample;
  }
  UiScenePins scenes(g_mono.gchandle_new, g_mono.gchandle_get_target,
                     g_mono.gchandle_free);
  if (!scenes.pin(scene)) {
    sample.status = StoreUiSceneStatus::pin_failed;
    return sample;
  }
  for (std::uint32_t depth = 0; depth < 9; ++depth) {
    MonoObject *current = scenes.at(depth);
    if (!current) {
      sample.status = StoreUiSceneStatus::pin_failed;
      return sample;
    }
    const StoreUiSceneKind kind = store_ui_scene_kind(current, sample.status);
    if (sample.status != StoreUiSceneStatus::not_sampled) return sample;
    if (depth == 0) sample.leaf = kind;
    if (kind == StoreUiSceneKind::store_app ||
        kind == StoreUiSceneKind::home_app ||
        kind == StoreUiSceneKind::other_app) {
      sample.nearest_app = kind;
      sample.app_depth = depth;
      sample.status = StoreUiSceneStatus::ok;
      return sample;
    }
    if (depth == 8) {
      sample.status = StoreUiSceneStatus::depth_limit;
      return sample;
    }
    MonoClass *klass = g_mono.object_class(current);
    MonoClassField *field = nullptr;
    for (unsigned base = 0; klass && base < 16; ++base) {
      field = g_mono.field(klass, "superScene");
      if (field) break;
      klass = g_mono.parent(klass);
    }
    if (!field) {
      sample.status = StoreUiSceneStatus::missing_parent;
      return sample;
    }
    const std::string parent_type = type_name(g_mono.field_type(field));
    if (parent_type.find("Scene") == std::string::npos &&
        parent_type != "System.Object") {
      sample.status = StoreUiSceneStatus::unsafe_parent;
      return sample;
    }
    MonoObject *parent = nullptr;
    g_mono.field_value(current, field, &parent);
    if (!parent) {
      sample.status = StoreUiSceneStatus::missing_parent;
      return sample;
    }
    if (scenes.contains(parent)) {
      sample.status = StoreUiSceneStatus::cycle;
      return sample;
    }
    if (!scenes.pin(parent)) {
      sample.status = StoreUiSceneStatus::pin_failed;
      return sample;
    }
  }
  sample.status = StoreUiSceneStatus::depth_limit;
  return sample;
}
#endif

// The direct detour pins the receiver before the original and samples after.
// KFCHen's broker calls the sample-only variant after its own original call.
void record_store_ui_update(MonoObject *instance, bool call_original) {
  const std::uint64_t now_ms = monotonic_ms();
  g_store_ui_update_probe.record_callback(now_ms);
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  g_store_ui_scene_foreground.mark_ui_thread();
  const auto scene_ticket = g_store_ui_scene_foreground.claim_pending();
#endif
  // After the boot-local Install latch, periodic scene walks are diagnostic
  // only. A pending foreground challenge still samples the current scene.
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  const bool install_latched = g_store_ui_install_latch_status.load(
      std::memory_order_acquire) == 1;
#else
  const bool install_latched = false;
#endif
  const bool periodic_due = g_store_ui_update_probe.begin_scene_sample(
      now_ms, !install_latched);
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  const bool needed = periodic_due || scene_ticket.has_value();
#else
  const bool needed = periodic_due;
#endif
  const bool sample_due = needed &&
      !g_store_ui_scene_sampling.test_and_set(std::memory_order_acquire);
  UiAppPin app_pin(g_mono.gchandle_new, g_mono.gchandle_get_target,
                   g_mono.gchandle_free);
  MonoObject *pinned_app = sample_due ? app_pin.pin(instance) : nullptr;
#endif
  if (call_original) {
    Update original = g_update_original.load(std::memory_order_acquire);
    if (original) original(instance);
  }
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
  if (sample_due) {
    homebrew_tab::StoreUiSceneObservation sample{};
    if (pinned_app) {
      pinned_app = app_pin.at(0);
      sample = sample_store_ui_scene(pinned_app);
    } else {
      sample.status = homebrew_tab::StoreUiSceneStatus::pin_failed;
    }
    g_store_ui_update_probe.record_scene(sample, monotonic_ms());
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
    if (scene_ticket) (void)g_store_ui_scene_foreground.publish_sample(
        *scene_ticket, sample);
#endif
    g_store_ui_scene_sampling.clear(std::memory_order_release);
  }
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  else if (scene_ticket) {
    homebrew_tab::StoreUiSceneObservation failed{};
    failed.status = homebrew_tab::StoreUiSceneStatus::api_missing;
    (void)g_store_ui_scene_foreground.publish_sample(*scene_ticket, failed);
  }
#endif
#endif
}

void store_ui_update_probe_hook(MonoObject *instance) {
  record_store_ui_update(instance, true);
}

void store_ui_update_probe_after_original(MonoObject *instance) {
  record_store_ui_update(instance, false);
}

uint64_t resolve_store_ui_update_probe_target() {
  using homebrew_tab::StoreUiUpdateHookStatus;
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
  using homebrew_tab::StoreUiSceneStatus;
#endif
  StoreSystemSwVersion version{};
  if (sceKernelGetProsperoSystemSwVersion(&version) != 0) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::firmware_unavailable);
    return 0;
  }
  g_store_ui_update_firmware = version.version;
#if !defined(HBT_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE) || !HBT_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE
  if (!homebrew_tab::is_ten20_firmware_code(version.version)) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::wrong_firmware);
    return 0;
  }
#else
  // The generic action candidate is admitted by a live PUI image/class,
  // focused-scene getter, Update method signature, and safe detour target.
  // Firmware numbers do not identify those capabilities.
  if (version.version == 0) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::firmware_unavailable);
    return 0;
  }
#endif
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  if (!pui) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::pui_image_missing);
    return 0;
  }
  MonoClass *app = g_mono.klass(pui, "Sce.PlayStation.PUI", "Application");
  if (!app) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::pui_class_missing);
    return 0;
  }
#if defined(HBT_STORE_TEN20_UI_SCENE_PROBE) && HBT_STORE_TEN20_UI_SCENE_PROBE
  g_store_ui_update_probe.set_scene_probe_enabled(true);
  if (!g_mono.object_to_string || !g_mono.gchandle_new ||
      !g_mono.gchandle_get_target || !g_mono.gchandle_free) {
    g_store_ui_update_probe.set_scene_metadata_status(
        StoreUiSceneStatus::api_missing);
  } else {
    MonoMethod *focused = g_mono.method(app, "get_FocusActiveScene", 0);
    if (!store_ui_focused_getter_shape(focused)) {
      g_store_ui_update_probe.set_scene_metadata_status(
          StoreUiSceneStatus::getter_shape);
    } else {
      g_store_ui_focused_scene = focused;
      g_store_ui_update_probe.set_scene_metadata_status(
          StoreUiSceneStatus::ok);
    }
  }
#endif
  MonoMethod *update = g_mono.method(app, "Update", 0);
  if (!method_shape("PUI.Application.Update/0", update, "System.Void")) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::update_shape_unknown);
    return 0;
  }
  const uint64_t address = g_mono.compile(update);
  if (!address)
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::target_unsafe);
  return address;
}

void mark_store_ui_update_probe_armed() {
  using homebrew_tab::StoreUiUpdateHookStatus;
  g_store_ui_update_probe.set_hook_status(StoreUiUpdateHookStatus::armed);
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  // Keep the action gate disarmed until a current-generation scene check.
  g_store_ui_scene_foreground.invalidate();
#if defined(HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH) && HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH
  g_store_ui_hook_generation.store(g_probe_generation,
                                   std::memory_order_release);
#endif
#endif
}

void install_store_ui_update_probe(pid_t pid) {
  using homebrew_tab::StoreUiUpdateHookStatus;
  const uint64_t address = resolve_store_ui_update_probe_target();
  if (!address) return;
  uint8_t original[16]{};
  if (!safe_target(pid, address, original)) {
    // safe_target rejects foreign jumps, traps, non-executable memory and
    // unknown prologues. Never splice a callback into another payload's hook.
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::target_unsafe);
    return;
  }
  if (!PrepareDetour(address,
                     reinterpret_cast<void *>(&store_ui_update_probe_hook),
                     &g_update_hook, false)) {
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::detour_prepare_failed);
    return;
  }
  if (std::memcmp(g_update_hook.patch.expected, original, sizeof(original))) {
    AbortDetour(&g_update_hook);
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::target_changed);
    return;
  }
  g_update_original.store(reinterpret_cast<Update>(g_update_hook.trampoline),
                          std::memory_order_release);
  if (!g_update_original.load(std::memory_order_acquire) ||
      !CommitDetour(&g_update_hook, false)) {
    AbortDetour(&g_update_hook);
    g_update_original.store(nullptr, std::memory_order_release);
    g_store_ui_update_probe.set_hook_status(
        StoreUiUpdateHookStatus::detour_commit_failed);
    return;
  }
  mark_store_ui_update_probe_armed();
}
#endif

bool reload_method_shape(MonoMethod *method) {
  if (!method) {
    LOG_WARN("Home auto reload: ReactApplicationSceneManager.ReloadApp/1 missing");
    return false;
  }
  MonoMethodSignature *signature = g_mono.method_signature(method);
  if (!signature) return false;
  uint32_t implementation_flags = 0;
  const uint32_t flags = g_mono.method_flags(method, &implementation_flags);
  void *iter = nullptr;
  const uint32_t count = g_mono.param_count(signature);
  const std::string returns = type_name(g_mono.return_type(signature));
  const std::string argument = count == 1
                                   ? type_name(g_mono.param(signature, &iter))
                                   : std::string();
  if ((flags & 0x0010u) && count == 1 && returns == "System.Void" &&
      argument == "System.String")
    return true;
  LOG_WARN("Home auto reload: ReloadApp shape static=%d count=%u return=%s arg=%s",
           (flags & 0x0010u) != 0, count, returns.c_str(), argument.c_str());
  return false;
}

// This is optional: many HENs already hook PUI.Application.Update. In that
// case leave the Homebrew tab hooks armed and ask for a natural/manual reload.
// Never splice our callback into a foreign hook's trampoline.
[[maybe_unused]] const char *install_optional_home_reload(pid_t pid) {
  if (g_home_evaluated.load(std::memory_order_acquire))
    return "home_script_evaluated; auto_reload_not_needed";
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  if (!pui) {
    LOG_WARN("Home auto reload: PUI image unavailable");
    return "auto_reload_unavailable; manual_reload_required; pui_image_missing";
  }
  MonoClass *app = g_mono.klass(pui, "Sce.PlayStation.PUI", "Application");
  if (!app) {
    LOG_WARN("Home auto reload: PUI.Application class missing");
    return "auto_reload_unavailable; manual_reload_required; pui_class_missing";
  }
  MonoMethod *update = g_mono.method(app, "Update", 0);
  if (!method_shape("PUI.Application.Update/0", update, "System.Void"))
    return "auto_reload_unavailable; manual_reload_required; update_shape_unknown";
  const uint64_t update_address = g_mono.compile(update);
  uint8_t original[16] = {};
  if (!safe_target(pid, update_address, original)) {
    LOG_WARN("Home auto reload: PUI.Update occupied or unknown; manual reload required");
    return "auto_reload_unavailable; manual_reload_required; ui_update_occupied_or_unknown";
  }
  // Resolve the reload method only after proving that Update can be hooked.
  // This avoids even opening ReactNative.Vsh.Common on a foreign-hooked HEN.
  MonoImage *react = dll_image("ReactNative.Vsh.Common.dll");
  MonoClass *manager = react ? g_mono.klass(
      react, "ReactNative.Vsh.Common", "ReactApplicationSceneManager") : nullptr;
  if (!manager) {
    LOG_WARN("Home auto reload: ReactApplicationSceneManager unavailable");
    return "auto_reload_unavailable; manual_reload_required; reload_class_missing";
  }
  MonoMethod *reload = g_mono.method(manager, "ReloadApp", 1);
  if (!reload_method_shape(reload))
    return "auto_reload_unavailable; manual_reload_required; reload_shape_unknown";
  const uint64_t reload_address = g_mono.compile(reload);
  const int reload_protection =
      reload_address ? kernel_get_vmem_protection(pid, reload_address, 1) : -1;
  if (reload_protection < 0 || !(reload_protection & PROT_EXEC)) {
    LOG_WARN("Home auto reload: ReloadApp target is not executable");
    return "auto_reload_unavailable; manual_reload_required; reload_target_invalid";
  }
  if (!monotonic_ms())
    return "auto_reload_unavailable; manual_reload_required; clock_unavailable";
  if (g_home_evaluated.load(std::memory_order_acquire))
    return "home_script_evaluated; auto_reload_not_needed";
  if (!PrepareDetour(update_address, reinterpret_cast<void *>(&update_hook),
                     &g_update_hook, false))
    return "auto_reload_unavailable; manual_reload_required; ui_detour_prepare_failed";
  if (std::memcmp(g_update_hook.patch.expected, original, sizeof(original))) {
    AbortDetour(&g_update_hook);
    return "auto_reload_unavailable; manual_reload_required; ui_target_changed";
  }
  g_update_original.store(reinterpret_cast<Update>(g_update_hook.trampoline),
                          std::memory_order_release);
  g_reload_method = reload;
  if (!g_update_original.load(std::memory_order_acquire) ||
      !CommitDetour(&g_update_hook, false)) {
    AbortDetour(&g_update_hook);
    g_update_original.store(nullptr, std::memory_order_release);
    g_reload_method = nullptr;
    return "auto_reload_unavailable; manual_reload_required; ui_detour_commit_failed";
  }
  // The callback cannot act until this timestamp and pending flag are
  // published, after the native patch and the two mandatory hooks exist.
  const uint64_t published_ms = monotonic_ms();
  if (!published_ms) {
    LOG_WARN("Home auto reload: clock failed after hook commit; manual reload required");
    return "auto_reload_unavailable; manual_reload_required; clock_unavailable";
  }
  g_hooks_published_ms.store(published_ms, std::memory_order_release);
  g_reload_pending.store(true, std::memory_order_release);
  LOG_INFO("Home auto reload armed on PUI UI thread; waiting 4 seconds");
  return "auto_reload_pending; ui_thread_settle_4s";
}

std::string utf8(MonoString *s) {
  if (!s) return {};
  char *text = g_mono.utf8(s);
  if (!text) return {};
  std::string result(text);
  g_mono.free(text);
  return result;
}

MonoString *build_where_hook(MonoObject *accessor, MonoObject *binds) {
  MonoString *original = g_query_original(accessor, binds);
  if (!original || !accessor || !g_content_limit) return original;
  int32_t limit = 0;
  g_mono.field_value(accessor, g_content_limit, &limit);
  if (g_query_probe.armed()) {
    const uint64_t now = monotonic_ms();
    if (g_query_probe.active(now)) {
      homebrew_tab::QueryProbe::Query sample{};
      sample.content_limit = limit;
      if (g_mono.string_length) sample.sql_chars = g_mono.string_length(original);
      if (g_probe_space_field) {
        g_mono.field_value(accessor, g_probe_space_field, &sample.space_raw);
        sample.fields |= 1;
      }
      if (g_probe_switcher_field) {
        g_mono.field_value(accessor, g_probe_switcher_field,
                           &sample.switcher_raw);
        sample.fields |= 2;
      }
      g_query_probe.query(now, sample);
    }
  }
  if (limit != kCustomLimit) return original;
  const std::string clause = utf8(original);
  std::vector<std::string> ids;
  {
    std::lock_guard<std::mutex> lock(g_catalog_mutex);
    ids = g_ids;
  }
  const auto changed = homebrew_tab::rewrite_custom_query(clause, ids);
  if (!changed) {
    // The reserved query must never fall through to an unfiltered Games row.
    // This hook runs on the query path. Avoid repeated fsyncs if Home retries.
    if (!g_query_rejection_reported.exchange(true, std::memory_order_relaxed))
      status("query_shape_rejected; stock rows unchanged");
    const std::string denied = homebrew_tab::rejected_custom_query(clause);
    return g_mono.string_new(g_mono.domain(), denied.c_str());
  }
  return g_mono.string_new(g_mono.domain(), changed->c_str());
}

bool eval(MonoObject *executor, const char *script, const char *url) {
  MonoDomain *domain = g_mono.domain();
  if (!domain) return false;
  void *args[2] = {g_mono.string_new(domain, script),
                   g_mono.string_new(domain, url)};
  if (!args[0] || !args[1]) return false;
  MonoObject *exception = nullptr;
  g_mono.invoke(g_eval, executor, args, &exception);
  return exception == nullptr;
}

#if (defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE) || \
    (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE)
// Fixed status codes only. Never stringify a managed exception or script body.
// 0=not attempted, 1=success, 2=no domain, 3=string allocation failed,
// 4=other managed exception; 5=JavaScript; 6=argument; 7=invocation;
// 8=invalid operation. Class names and messages are never recorded.
int eval_store_visual(MonoObject *executor, const char *script,
                      const char *url) {
  MonoDomain *domain = g_mono.domain();
  if (!domain) return 2;
  void *args[2] = {g_mono.string_new(domain, script),
                   g_mono.string_new(domain, url)};
  if (!args[0] || !args[1]) return 3;
  MonoObject *exception = nullptr;
  g_mono.invoke(g_eval, executor, args, &exception);
  if (!exception) return 1;
  MonoClass *klass = g_mono.class_name && g_mono.object_class
                         ? g_mono.object_class(exception) : nullptr;
  const char *name = klass ? g_mono.class_name(klass) : nullptr;
  if (!name) return 4;
  if (std::strcmp(name, "JavaScriptException") == 0 ||
      std::strcmp(name, "JSException") == 0 ||
      std::strcmp(name, "SyntaxException") == 0)
    return 5;
  if (std::strcmp(name, "ArgumentException") == 0) return 6;
  if (std::strcmp(name, "TargetInvocationException") == 0) return 7;
  if (std::strcmp(name, "InvalidOperationException") == 0) return 8;
  return 4;
}

#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
const char *store_account_state_name(
    const homebrew_tab::StoreResidentAccount &account,
    bool sign_out_complete) {
  const char *state = sign_out_complete ? "signed_out" : "error";
  if (!sign_out_complete &&
      account.result == homebrew_tab::StoreResidentResult::ready) {
    switch (account.state) {
      case homebrew_tab::StoreAccountState::signed_out: state = "signed_out"; break;
      case homebrew_tab::StoreAccountState::pending: state = "pending"; break;
      case homebrew_tab::StoreAccountState::signed_in: state = "signed_in"; break;
      case homebrew_tab::StoreAccountState::error: state = "error"; break;
    }
  }
  return state;
}

std::string store_account_status_json(
    const homebrew_tab::StoreResidentAccount &account,
    bool sign_out_complete = false) {
  std::string status = "{\"state\":\"" +
      std::string(store_account_state_name(account, sign_out_complete)) + "\"";
  // fetch_store_account_state accepts only a lowercase UUID. The public
  // status feed carries no account secret, pairing token, or verification URL.
  if (!account.console_id.empty())
    status += ",\"consoleId\":\"" + account.console_id + "\"";
  status += "}";
  return status;
}

std::string store_account_script(const homebrew_tab::StoreResidentAccount &account,
                                 bool sign_out_complete = false) {
  const char *state = store_account_state_name(account, sign_out_complete);
  std::string script =
      "globalThis.__kfcStoreAccountStateV1={state:'" +
      std::string(state) + "'";
  if (sign_out_complete) script += ",signedOutComplete:true";
  if (!account.console_id.empty())
    script += ",consoleId:'" + account.console_id + "'";
  if (std::strcmp(state, "pending") == 0 &&
      account.code.size() == 11 &&
      account.verification_uri.size() <= 120) {
    auto add_ascii = [&script](const std::string &value) {
      script.push_back('"');
      for (unsigned char ch : value) {
        if (ch < 32 || ch > 126) return false;
        if (ch == '"' || ch == '\\') script.push_back('\\');
        script.push_back(static_cast<char>(ch));
      }
      script.push_back('"');
      return true;
    };
    script += ",code:";
    if (!add_ascii(account.code))
      return "globalThis.__kfcStoreAccountStateV1={state:'error'};";
    script += ",verificationUri:";
    if (!add_ascii(account.verification_uri))
      return "globalThis.__kfcStoreAccountStateV1={state:'error'};";
  }
  script += "};";
  return script;
}
#endif

#endif // shared bounded EvalScript classifier
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
struct StoreVisualAttempt {
  int adapter = 0;
  int stage = 0;
  int install = 0;
  unsigned applied = 0;
};

StoreVisualAttempt apply_store_visual(
    MonoObject *executor, const std::vector<std::string> &stage_scripts,
    const std::string &install_script) {
  StoreVisualAttempt result{};
  result.adapter = eval_store_visual(executor, kStoreAdapterScript,
                                     "kfc-store-adapter.js");
  if (result.adapter != 1) return result;
  for (std::size_t i = 0; i < stage_scripts.size(); ++i) {
    char url[64];
    const int n = std::snprintf(url, sizeof(url),
                                "kfc-store-visual-stage-%u.js",
                                static_cast<unsigned>(i));
    if (n <= 0 || n >= static_cast<int>(sizeof(url))) {
      result.stage = 3;
      return result;
    }
    result.stage = eval_store_visual(executor,
                                     stage_scripts[i].c_str(), url);
    if (result.stage != 1) return result;
    ++result.applied;
  }
  result.install = eval_store_visual(executor,
                                     install_script.c_str(),
                                     "kfc-store-install-visual.js");
  return result;
}
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
// The managed argument is pinned before accessing bytes. A header candidate
// never authorizes an overlay; only a full SHA-256 match does.
void inspect_store_hbc(MonoObject *bundle) {
  const unsigned exports =
      (g_mono.class_get_type ? 1u : 0u) |
      (g_mono.array_length ? 2u : 0u) |
      (g_mono.array_addr_with_size ? 4u : 0u) |
      (g_mono.gchandle_new ? 8u : 0u) |
      (g_mono.gchandle_get_target ? 16u : 0u) |
      (g_mono.gchandle_free ? 32u : 0u);
  g_store_hbc_export_mask.store(exports, std::memory_order_relaxed);
  const bool api_ready = g_mono.class_get_type && g_mono.array_length &&
      g_mono.array_addr_with_size && g_mono.gchandle_new &&
      g_mono.gchandle_get_target && g_mono.gchandle_free;
  g_store_hbc_api_ready.store(api_ready, std::memory_order_relaxed);
  if (!api_ready || !g_store_run_arg.byte_array || !bundle) return;
  const std::uint32_t handle = g_mono.gchandle_new(bundle, 1);
  if (!handle) return;
  MonoObject *pinned = g_mono.gchandle_get_target(handle);
  if (pinned) {
    MonoClass *klass = g_mono.object_class(pinned);
    const bool correct_type = klass &&
        type_name(g_mono.class_get_type(klass)) == "System.Byte[]";
    g_store_hbc_type_match.store(correct_type, std::memory_order_relaxed);
    if (correct_type) {
      const std::uintptr_t count = g_mono.array_length(pinned);
      if (count >= 36 && count <= 16u * 1024u * 1024u) {
        g_store_hbc_array_bytes.store(static_cast<unsigned>(count),
                                      std::memory_order_relaxed);
        const char *bytes = g_mono.array_addr_with_size(pinned, 1, 0);
        const auto candidate = store_hbc_identity::inspect(bytes, count);
        if (candidate.variant != store_hbc_identity::Variant::unknown) {
          g_store_hbc_candidate.store(true, std::memory_order_relaxed);
          g_store_hbc_payload_bytes.store(static_cast<unsigned>(candidate.size),
                                          std::memory_order_relaxed);
          self_update_sha256 state{};
          unsigned char digest[32]{};
          self_update_sha256_start(&state);
          self_update_sha256_add(&state, candidate.payload, candidate.size);
          self_update_sha256_finish(&state, digest);
          const bool exact = store_hbc_identity::confirm(candidate, digest);
          g_store_hbc_confirmed.store(exact, std::memory_order_relaxed);
          if (exact) g_store_hbc_variant.store(
              candidate.variant == store_hbc_identity::Variant::ota_13_4_1
                  ? 2 : 1, std::memory_order_release);
        }
      }
    }
  }
  g_mono.gchandle_free(handle);
}
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE && \
    (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY)
// This private adapter may run only against one of the captured 10.20 Store
// bytecode builds. A source-header match alone never authorizes a hook.
bool exact_ten20_store_bundle(MonoObject *bundle) {
  if (!bundle || !g_store_run_arg.byte_array || !g_mono.object_class ||
      !g_mono.class_get_type ||
      !g_mono.array_length || !g_mono.array_addr_with_size ||
      !g_mono.gchandle_new || !g_mono.gchandle_get_target ||
      !g_mono.gchandle_free) return false;
  const std::uint32_t handle = g_mono.gchandle_new(bundle, 1);
  if (!handle) return false;
  bool confirmed = false;
  MonoObject *pinned = g_mono.gchandle_get_target(handle);
  if (pinned) {
    MonoClass *klass = g_mono.object_class(pinned);
    if (klass && type_name(g_mono.class_get_type(klass)) == "System.Byte[]") {
      std::size_t size = g_mono.array_length(pinned);
      const auto *bytes = reinterpret_cast<const unsigned char *>(
          size >= 36 && size <= 16u * 1024u * 1024u
              ? g_mono.array_addr_with_size(pinned, 1, 0) : nullptr);
      if (bytes && size >= 0x28 && std::memcmp(bytes, "RNPSHEDR", 8) == 0) {
        const auto le32 = [](const unsigned char *p) {
          return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
              (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
        };
        const std::size_t offset = le32(bytes + 0x1c);
        const std::size_t plain_size = le32(bytes + 0x24);
        if (offset >= 0x28 && offset <= size && plain_size >= 36 &&
            plain_size <= size - offset) {
          bytes += offset;
          size = plain_size;
        } else bytes = nullptr;
      }
      if (bytes && size >= 36) {
        static constexpr unsigned char magic[8] = {
            0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f};
        const auto le32 = [](const unsigned char *p) {
          return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
              (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
        };
        if (std::memcmp(bytes, magic, sizeof(magic)) == 0 &&
            le32(bytes + 32) == size) {
          self_update_sha256 state{};
          unsigned char digest[32]{};
          char digest_text[65]{};
          self_update_sha256_start(&state);
          self_update_sha256_add(&state, bytes, size);
          self_update_sha256_finish(&state, digest);
          self_update_sha256_hex(digest, digest_text);
          {
            std::lock_guard<std::mutex> lock(
                g_ten20_dynamic_bundle_digest_mutex);
            g_ten20_dynamic_bundle_digest.assign(digest_text);
          }
          confirmed = le32(bytes + 8) == 89 && size == 3002228
              ? self_update_sha256_matches(digest,
                  "ae12c01705fa59c50f08f88ffb70faf5afdab93d2f1e2a94c82112406ff6a59f")
              : le32(bytes + 8) == 89 && size == 3004868 &&
                  self_update_sha256_matches(digest,
                    "39e9176328eaae5daa04ced9ee54dea56340332f9afaf2f2da9f3b3b8aa41894");
        }
      }
    }
  }
  g_mono.gchandle_free(handle);
  return confirmed;
}
#endif
#endif

#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY && \
    defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
// Hash only a pinned, bounded managed byte array from the accepted Store
// RunScript call. An installed file never authorizes the system probe.
bool inspect_diagnostic_active_system_hbc(MonoObject *bundle) {
  if (!bundle || !g_store_run_arg.byte_array || !g_mono.object_class ||
      !g_mono.class_get_type || !g_mono.array_length ||
      !g_mono.array_addr_with_size || !g_mono.gchandle_new ||
      !g_mono.gchandle_get_target || !g_mono.gchandle_free)
    return false;
  const std::uint32_t handle = g_mono.gchandle_new(bundle, 1);
  if (!handle) return false;
  bool exact_system = false;
  MonoObject *pinned = g_mono.gchandle_get_target(handle);
  if (pinned) {
    MonoClass *klass = g_mono.object_class(pinned);
    if (klass && type_name(g_mono.class_get_type(klass)) == "System.Byte[]") {
      std::size_t size = g_mono.array_length(pinned);
      const auto *bytes = reinterpret_cast<const unsigned char *>(
          size >= 36 && size <= 16u * 1024u * 1024u
              ? g_mono.array_addr_with_size(pinned, 1, 0) : nullptr);
      if (bytes && size >= 0x28 && std::memcmp(bytes, "RNPSHEDR", 8) == 0) {
        const std::size_t offset =
            std::uint32_t(bytes[0x1c]) |
            (std::uint32_t(bytes[0x1d]) << 8) |
            (std::uint32_t(bytes[0x1e]) << 16) |
            (std::uint32_t(bytes[0x1f]) << 24);
        const std::size_t plain_size =
            std::uint32_t(bytes[0x24]) |
            (std::uint32_t(bytes[0x25]) << 8) |
            (std::uint32_t(bytes[0x26]) << 16) |
            (std::uint32_t(bytes[0x27]) << 24);
        if (offset >= 0x28 && offset <= size && plain_size >= 36 &&
            plain_size <= size - offset) {
          bytes += offset;
          size = plain_size;
        } else bytes = nullptr;
      }
      static constexpr unsigned char magic[8] = {
          0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f};
      if (bytes && size >= 36 &&
          std::memcmp(bytes, magic, sizeof(magic)) == 0 &&
          (std::uint32_t(bytes[8]) |
           (std::uint32_t(bytes[9]) << 8) |
           (std::uint32_t(bytes[10]) << 16) |
           (std::uint32_t(bytes[11]) << 24)) == 89 &&
          (std::uint32_t(bytes[32]) |
           (std::uint32_t(bytes[33]) << 8) |
           (std::uint32_t(bytes[34]) << 16) |
           (std::uint32_t(bytes[35]) << 24)) == size) {
        self_update_sha256 state{};
        unsigned char digest[32]{};
        char digest_text[65]{};
        self_update_sha256_start(&state);
        self_update_sha256_add(&state, bytes, size);
        self_update_sha256_finish(&state, digest);
        self_update_sha256_hex(digest, digest_text);
        {
          std::lock_guard<std::mutex> lock(
              g_ten20_dynamic_bundle_digest_mutex);
          g_ten20_dynamic_bundle_digest.assign(digest_text);
        }
        const auto candidate = store_hbc_identity::inspect(bytes, size);
        exact_system =
            candidate.variant == store_hbc_identity::Variant::system_13_0 &&
            store_hbc_identity::confirm(candidate, digest);
      }
    }
  }
  g_mono.gchandle_free(handle);
  return exact_system;
}
#endif

#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN && \
    defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
bool arm_ten20_native_search(MonoObject *executor, const std::string &app) {
  StoreSystemSwVersion sw{};
  if (!executor || sceKernelGetProsperoSystemSwVersion(&sw) != 0 ||
#if !defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) || !HBT_STORE_GENERIC_NATIVE_CANDIDATE
      !homebrew_tab::is_ten20_firmware_code(sw.version) ||
#endif
      !g_store_login_entropy_ready.load(std::memory_order_acquire) ||
      !g_console_original || !g_mono.gchandle_new) return false;
  char firmware_script[96]{};
#if defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE
  // The candidate never identifies a Store module by the PS5 version. The
  // version label is display-only; reject an unsafe/missing system string.
  std::size_t firmware_length = 0;
  for (; firmware_length < sizeof(sw.version_str) &&
         sw.version_str[firmware_length]; ++firmware_length) {
    const char ch = sw.version_str[firmware_length];
    if (!((ch >= '0' && ch <= '9') || ch == '.')) return false;
  }
  if (firmware_length == 0 || firmware_length > 15 ||
      firmware_length == sizeof(sw.version_str)) return false;
  const int firmware_script_length = std::snprintf(firmware_script,
      sizeof(firmware_script),
      "globalThis.__kfcTen20NativeFirmwareV1='%.*s';",
      static_cast<int>(firmware_length), sw.version_str);
#else
  const int firmware_script_length = std::snprintf(firmware_script,
      sizeof(firmware_script),
      "globalThis.__kfcTen20NativeFirmwareV1='10.20';");
#endif
  if (firmware_script_length <= 0 ||
      firmware_script_length >= static_cast<int>(sizeof(firmware_script)) ||
      eval_store_visual(executor, firmware_script,
          "kfc-native-firmware-display.js") != 1) return false;
  {
    std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
    if (g_store_search_executor_handle && g_mono.gchandle_free)
      g_mono.gchandle_free(g_store_search_executor_handle);
    g_store_search_executor_handle = g_mono.gchandle_new(executor, 1);
    g_store_search_executor_name = g_store_search_executor_handle ? app : "";
    g_store_search_executor_revision.fetch_add(1, std::memory_order_release);
  }
  if (!g_store_search_executor_handle) return false;
  g_store_search_mailbox_status.arm();
  g_store_search_mailbox_client_eval.store(eval_store_visual(executor,
      kStoreSearchMailboxClientScript, "kfc-store-search-mailbox-client.js"),
      std::memory_order_release);
  if (g_store_search_mailbox_client_eval.load(std::memory_order_acquire) != 1)
    return false;
  std::array<unsigned char, 16> random{};
  randombytes_buf(random.data(), random.size());
  char nonce[33]{};
  static constexpr char hex[] = "0123456789abcdef";
  for (std::size_t i = 0; i < random.size(); ++i) {
    nonce[2 * i] = hex[random[i] >> 4];
    nonce[2 * i + 1] = hex[random[i] & 15];
  }
  sodium_memzero(random.data(), random.size());
  char mailbox_arm[256]{};
  const int mailbox_count = std::snprintf(mailbox_arm, sizeof(mailbox_arm),
      "var m=globalThis.__kfcStoreSearchMailboxClientV1;"
      "if(!m||!m.arm({nonce:'%s'}))throw new Error('search-mailbox-arm');",
      nonce);
  const bool mailbox_ready = mailbox_count > 0 &&
      mailbox_count < static_cast<int>(sizeof(mailbox_arm)) &&
      eval_store_visual(executor, mailbox_arm,
                        "kfc-ten20-search-mailbox-arm.js") == 1;
  g_store_search_mailbox_client_arm_eval.store(mailbox_ready ? 1 : 0,
                                              std::memory_order_release);
  bool armed = false;
  if (mailbox_ready && g_store_search_press_channel.arm(nonce, app)) {
    char search_arm[256]{};
    const int count = std::snprintf(search_arm, sizeof(search_arm),
        "var s=globalThis.KfcTen20NativeSearch;"
        "if(!s||!s.arm({nonce:'%s'}))throw new Error('ten20-search-arm');",
        nonce);
    armed = count > 0 && count < static_cast<int>(sizeof(search_arm)) &&
        eval_store_visual(executor, search_arm,
                          "kfc-ten20-native-search-arm.js") == 1 &&
        eval_store_visual(executor,
            "globalThis.__kfcStoreNativeSearchArmedV1=true;",
            "kfc-ten20-native-search-enabled.js") == 1;
    if (!armed) g_store_search_press_channel.retire(nonce);
  }
  g_store_search_observer_arm_eval.store(armed ? 1 : 0,
                                        std::memory_order_release);
  sodium_memzero(nonce, sizeof(nonce));
  return armed;
}
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
// The legacy BGS family has no native Store owner/client. Reuse only the
// nonce-bound PS5 keyboard and one-shot mailbox; the discovered BGS companion
// owns Search navigation in the same Store JavaScript executor.
bool arm_legacy_runtime_search(MonoObject *executor, const std::string &app) {
  if (!executor || !homebrew_tab::is_store_executor(app) ||
      !g_store_login_entropy_ready.load(std::memory_order_acquire) ||
      !g_console_original || !g_mono.gchandle_new) return false;
  g_store_search_mailbox_status.arm();
  const int client_code = eval_store_visual(executor,
      kStoreSearchMailboxClientScript, "kfc-legacy-search-mailbox-client.js");
  g_store_search_mailbox_client_eval.store(client_code,
                                          std::memory_order_release);
  if (client_code != 1) return false;
  std::array<unsigned char, 16> random{};
  randombytes_buf(random.data(), random.size());
  char nonce[33]{};
  static constexpr char hex[] = "0123456789abcdef";
  for (std::size_t i = 0; i < random.size(); ++i) {
    nonce[2 * i] = hex[random[i] >> 4];
    nonce[2 * i + 1] = hex[random[i] & 15];
  }
  sodium_memzero(random.data(), random.size());
  char mailbox_arm[256]{};
  const int mailbox_length = std::snprintf(mailbox_arm, sizeof(mailbox_arm),
      "var m=globalThis.__kfcStoreSearchMailboxClientV1;"
      "if(!m||!m.arm({nonce:'%s'}))throw Error('legacy-mailbox-arm');",
      nonce);
  const bool mailbox_ready = mailbox_length > 0 &&
      mailbox_length < static_cast<int>(sizeof(mailbox_arm)) &&
      eval_store_visual(executor, mailbox_arm,
          "kfc-legacy-search-mailbox-arm.js") == 1;
  g_store_search_mailbox_client_arm_eval.store(mailbox_ready ? 1 : 0,
                                               std::memory_order_release);
  bool armed = false;
  if (mailbox_ready && g_store_search_press_channel.arm(nonce, app)) {
    char search_arm[256]{};
    const int search_length = std::snprintf(search_arm, sizeof(search_arm),
        "var s=globalThis.KfcLegacyRuntimeSearch;"
        "if(!s||!s.arm({nonce:'%s'}))throw Error('legacy-search-arm');",
        nonce);
    armed = search_length > 0 &&
        search_length < static_cast<int>(sizeof(search_arm)) &&
        eval_store_visual(executor, search_arm,
            "kfc-legacy-search-arm.js") == 1;
    if (!armed) g_store_search_press_channel.retire(nonce);
  }
  if (armed) {
    std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
    if (g_store_search_executor_handle && g_mono.gchandle_free)
      g_mono.gchandle_free(g_store_search_executor_handle);
    g_store_search_executor_handle = g_mono.gchandle_new(executor, 1);
    g_store_search_executor_name =
        g_store_search_executor_handle ? app : "";
    g_store_search_executor_revision.fetch_add(1,
                                               std::memory_order_release);
    armed = g_store_search_executor_handle != 0;
    if (!armed) g_store_search_press_channel.retire(nonce);
  }
  g_store_search_observer_arm_eval.store(armed ? 1 : 0,
                                        std::memory_order_release);
  if (!armed) (void)eval_store_visual(executor,
      "if(globalThis.KfcLegacyRuntimeSearch)"
      "KfcLegacyRuntimeSearch.disarm();",
      "kfc-legacy-search-disarm.js");
  sodium_memzero(nonce, sizeof(nonce));
  return armed;
}
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
// The legacy BGS action bridge binds only a native-issued nonce to exact
// synthetic account categories. The discovered BGS companion owns the press;
// credentials stay in the native PS5 IME and resident helper.
bool arm_legacy_runtime_account(MonoObject *executor) {
  if (!executor || !g_console_original ||
      !g_store_login_entropy_ready.load(std::memory_order_acquire) ||
      !g_store_login_origin_ready.load(std::memory_order_acquire) ||
      !g_store_search_executor_revision.load(std::memory_order_acquire) ||
      g_store_search_observer_arm_eval.load(
          std::memory_order_acquire) != 1) return false;
  char status_nonce[33]{};
  {
    std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
    std::memcpy(status_nonce, g_store_login_status_nonce,
                sizeof(status_nonce));
  }
  bool valid_status_nonce = status_nonce[32] == 0;
  for (unsigned i = 0; i < 32; ++i)
    valid_status_nonce = valid_status_nonce &&
        ((status_nonce[i] >= '0' && status_nonce[i] <= '9') ||
         (status_nonce[i] >= 'a' && status_nonce[i] <= 'f'));
  if (!valid_status_nonce) {
    sodium_memzero(status_nonce, sizeof(status_nonce));
    return false;
  }
  std::array<unsigned char, 16> random{};
  randombytes_buf(random.data(), random.size());
  char nonce[33]{};
  static constexpr char hex[] = "0123456789abcdef";
  for (std::size_t i = 0; i < random.size(); ++i) {
    nonce[2 * i] = hex[random[i] >> 4];
    nonce[2 * i + 1] = hex[random[i] & 15];
  }
  sodium_memzero(random.data(), random.size());
  g_store_login_press_channel.disarm();
  bool armed = g_store_login_press_channel.arm(nonce);
  if (armed) {
    char arm[320]{};
    const int count = std::snprintf(arm, sizeof(arm),
        "globalThis.__kfcStoreNativeLoginArmedV1=true;"
        "var a=globalThis.KfcLegacyRuntimeAccount;"
        "if(!a||!a.arm({nonce:'%s',statusNonce:'%s'}))"
        "throw Error('legacy-account-arm');",
        nonce, status_nonce);
    armed = count > 0 && count < static_cast<int>(sizeof(arm)) &&
        eval_store_visual(executor, arm,
                          "kfc-runtime-family-account-arm.js") == 1;
  }
  if (!armed) {
    g_store_login_press_channel.disarm();
    (void)eval_store_visual(executor,
        "globalThis.__kfcStoreNativeLoginArmedV1=false;"
        "if(globalThis.KfcLegacyRuntimeAccount)"
        "KfcLegacyRuntimeAccount.disarm();",
        "kfc-runtime-family-account-disarm.js");
  }
  g_store_login_observer_arm_eval.store(armed ? 1 : 0,
                                       std::memory_order_release);
  g_store_login_observer_arm_revision.store(armed ?
      g_store_search_executor_revision.load(std::memory_order_acquire) : 0,
      std::memory_order_release);
  g_store_login_revision.fetch_add(1, std::memory_order_release);
  sodium_memzero(nonce, sizeof(nonce));
  sodium_memzero(status_nonce, sizeof(status_nonce));
  return armed;
}
#endif
#if defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION
bool arm_ten20_native_login(MonoObject *executor) {
  if (!executor || !g_console_original ||
      !g_store_login_entropy_ready.load(std::memory_order_acquire) ||
      !g_store_login_origin_ready.load(std::memory_order_acquire) ||
      !g_store_search_executor_revision.load(std::memory_order_acquire))
    return false;
  char status_nonce[33]{};
  {
    std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
    std::memcpy(status_nonce, g_store_login_status_nonce,
                sizeof(status_nonce));
  }
  bool valid_status_nonce = status_nonce[32] == 0;
  for (unsigned i = 0; i < 32; ++i)
    valid_status_nonce = valid_status_nonce &&
        ((status_nonce[i] >= '0' && status_nonce[i] <= '9') ||
         (status_nonce[i] >= 'a' && status_nonce[i] <= 'f'));
  if (!valid_status_nonce) {
    sodium_memzero(status_nonce, sizeof(status_nonce));
    return false;
  }
  std::array<unsigned char, 16> random{};
  randombytes_buf(random.data(), random.size());
  char nonce[33]{};
  static constexpr char hex[] = "0123456789abcdef";
  for (std::size_t i = 0; i < random.size(); ++i) {
    nonce[2 * i] = hex[random[i] >> 4];
    nonce[2 * i + 1] = hex[random[i] & 15];
  }
  sodium_memzero(random.data(), random.size());
  g_store_login_press_channel.disarm();
  bool armed = g_store_login_press_channel.arm(nonce);
  if (armed) {
    char arm[320]{};
    const int count = std::snprintf(arm, sizeof(arm),
        "var a=globalThis.KfcTen20NativeAccount;"
        "if(!a||!a.arm({nonce:'%s',statusNonce:'%s'}))"
        "throw new Error('ten20-account-arm');",
        nonce, status_nonce);
    armed = count > 0 && count < static_cast<int>(sizeof(arm)) &&
        eval_store_visual(executor, arm,
                          "kfc-ten20-native-account-arm.js") == 1;
    if (armed)
      armed = eval_store_visual(executor,
          "globalThis.__kfcStoreNativeLoginArmedV1=true;",
          "kfc-ten20-native-login-enabled.js") == 1;
  }
  if (!armed) g_store_login_press_channel.disarm();
  g_store_login_observer_arm_eval.store(armed ? 1 : 0,
      std::memory_order_release);
  g_store_login_observer_arm_revision.store(armed ?
      g_store_search_executor_revision.load(std::memory_order_acquire) : 0,
      std::memory_order_release);
  g_store_login_revision.fetch_add(1, std::memory_order_release);
  sodium_memzero(nonce, sizeof(nonce));
  sodium_memzero(status_nonce, sizeof(status_nonce));
  return armed;
}
#endif
#endif

#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
// The worker's normal report can be lost when ShellUI exits during the first
// Store bundle. Keep a tiny, append-only startup trail for that case. A write
// syscall survives a ShellUI process restart without an fsync on the UI thread.
// Stage names and values below are constants; no script, URL, or credentials
// are written. Reset when the hook arms, then retain the first Store prelude
// in the same session so a crash cannot erase its preceding checkpoint.
void write_ten20_startup_breadcrumb(const char *stage, unsigned code = 0,
                                     unsigned count = 0, bool reset = false,
                                     bool failure = false) {
  static std::mutex file_mutex;
  static bool ordinary_saturated = false;
  static bool failure_saturated = false;
  std::lock_guard<std::mutex> lock(file_mutex);
  if (reset) {
    ordinary_saturated = false;
    failure_saturated = false;
  } else if (failure ? failure_saturated : ordinary_saturated) {
    return;
  }
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  constexpr const char *directory = "/user/data/KfcStoreFirmwareDiagnostic";
  constexpr const char *path =
      "/user/data/KfcStoreFirmwareDiagnostic/ten20-startup.txt";
#else
  constexpr const char *directory = "/user/data/KfcStoreProbe";
  constexpr const char *path =
      "/user/data/KfcStoreProbe/ten20-startup.txt";
#endif
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return;
  struct stat dir{};
  if (lstat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return;
  const int flags = O_WRONLY | O_CREAT | O_NOFOLLOW |
      (reset ? O_TRUNC : O_APPEND);
  const int fd = open(path, flags, 0644);
  if (fd < 0) return;
  struct stat file{};
  if (fstat(fd, &file) != 0 || !S_ISREG(file.st_mode)) {
    close(fd);
    return;
  }
  // Retain room for a later Store failure even if the first successful
  // prelude filled the ordinary startup trace.
  if (!reset && file.st_size >= (failure ? 16384 : 8192)) {
    if (file.st_size >= 8192) ordinary_saturated = true;
    if (file.st_size >= 16384) failure_saturated = true;
    close(fd);
    return;
  }
  char line[160]{};
  const int size = std::snprintf(line, sizeof(line),
      "pid=%d generation=%llu stage=%s code=%u count=%u\n", getpid(),
      static_cast<unsigned long long>(g_probe_generation), stage, code, count);
  std::size_t done = 0;
  if (size > 0 && size < static_cast<int>(sizeof(line))) {
    while (done < static_cast<std::size_t>(size)) {
      const ssize_t written = write(fd, line + done,
          static_cast<std::size_t>(size) - done);
      if (written > 0) done += static_cast<std::size_t>(written);
      else if (written < 0 && errno == EINTR) continue;
      else break;
    }
  }
  const auto final_size = file.st_size + static_cast<off_t>(done);
  if (final_size >= 8192) ordinary_saturated = true;
  if (final_size >= 16384) failure_saturated = true;
  (void)close(fd);
}
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE)
void populate_diagnostic_executor_counts(
    homebrew_tab::StoreBundleSupportReport &support) {
  const auto counts = g_diagnostic_executor_counts.snapshot();
  support.runscript_total = static_cast<int>(counts.total);
  support.runscript_exact_store = static_cast<int>(counts.exact_store);
  support.runscript_title_variant = static_cast<int>(counts.title_variant);
  support.runscript_other = static_cast<int>(counts.other);
  support.runscript_invalid = static_cast<int>(counts.invalid);
  // Diagnostic byte-array hashes are set only after a bounded RNPS/HBC
  // validation. An IJSBundle argument has no safe active-byte extractor.
  support.active_capture_status = homebrew_tab::classify_store_active_capture(
      g_store_native_prelude_seen.load(std::memory_order_acquire),
      g_store_run_arg.name.data(), support.active_hbc_sha256.size() == 64);
}

#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
bool write_diagnostic_observation_report(
    homebrew_tab::StoreObservationReason reason) {
  homebrew_tab::StoreBundleSupportReport support;
  support.observation_reason = reason;
  support.shellui_pid = getpid();
  support.shellui_generation = g_probe_generation;
  populate_diagnostic_executor_counts(support);
  StoreSystemSwVersion support_sw{};
  if (sceKernelGetProsperoSystemSwVersion(&support_sw) == 0) {
    std::size_t length = 0;
    while (length < sizeof(support_sw.version_str) &&
           support_sw.version_str[length]) ++length;
    if (length > 0 && length < sizeof(support_sw.version_str))
      support.firmware_version.assign(support_sw.version_str, length);
  }
  errno = 0;
  const bool ok = homebrew_tab::write_store_bundle_support_report(
      support, "/user/data/KfcStoreFirmwareDiagnostic");
  const int write_error = ok ? 0 : errno;
  g_diagnostic_support_write_result.store(ok ? 1 : 2,
                                           std::memory_order_release);
  g_diagnostic_support_errno_hint.store(write_error,
                                        std::memory_order_release);
  return ok;
}

// A separate, small report on the path already used by ShellUI's visual
// probe. It makes a missing support.txt distinguishable from no RunScript
// calls or a Store executor whose name no longer matches our prelude gate.
bool write_diagnostic_hook_report() {
  if (mkdir(kStoreProbeDir, 0755) != 0 && errno != EEXIST) return false;
  struct stat directory{};
  if (lstat(kStoreProbeDir, &directory) != 0 ||
      !S_ISDIR(directory.st_mode) || S_ISLNK(directory.st_mode)) return false;
  constexpr const char *support_path =
      "/user/data/KfcStoreFirmwareDiagnostic/support.txt";
  constexpr const char *breadcrumb_path =
      "/user/data/KfcStoreFirmwareDiagnostic/ten20-startup.txt";
  struct stat entry{};
  const int support_lookup = lstat(support_path, &entry);
  const int support_error = support_lookup == 0 ? 0 : errno;
  const int support_found = support_lookup == 0 && S_ISREG(entry.st_mode);
  const int support_lookup_errno = support_lookup != 0 ? support_error :
      support_found ? 0 : EINVAL;
  const int breadcrumb_lookup = lstat(breadcrumb_path, &entry);
  const int breadcrumb_error = breadcrumb_lookup == 0 ? 0 : errno;
  const int breadcrumb_found = breadcrumb_lookup == 0 && S_ISREG(entry.st_mode);
  const int breadcrumb_lookup_errno = breadcrumb_lookup != 0 ? breadcrumb_error :
      breadcrumb_found ? 0 : EINVAL;
  const auto counts = g_diagnostic_executor_counts.snapshot();
  char report[512]{};
  const int length = std::snprintf(report, sizeof(report),
      "pid=%d\ngeneration=%llu\nrunscript_total=%u\n"
      "runscript_exact_store=%u\nrunscript_title_variant=%u\n"
      "runscript_other=%u\nrunscript_invalid=%u\n"
      "exact_store_prelude_seen=%d\nsupport_write_result=%d\n"
      "support_errno_hint=%d\nsupport_present=%d\n"
      "support_lookup_errno=%d\nbreadcrumb_present=%d\n"
      "breadcrumb_lookup_errno=%d\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      counts.total, counts.exact_store, counts.title_variant,
      counts.other, counts.invalid,
      g_store_native_prelude_seen.load(std::memory_order_acquire) ? 1 : 0,
      g_diagnostic_support_write_result.load(std::memory_order_acquire),
      g_diagnostic_support_errno_hint.load(std::memory_order_acquire),
      support_found, support_lookup_errno,
      breadcrumb_found, breadcrumb_lookup_errno);
  if (length <= 0 || length >= static_cast<int>(sizeof(report))) return false;
  char temporary[] = "/user/data/KfcStoreProbe/diagnostic-hook.txt.XXXXXX";
  const int fd = mkstemp(temporary);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < static_cast<size_t>(length)) {
    const ssize_t written = write(fd, report + done,
                                  static_cast<size_t>(length) - done);
    if (written > 0) done += static_cast<size_t>(written);
    else if (written < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(temporary,
                       "/user/data/KfcStoreProbe/diagnostic-hook.txt") == 0;
  if (!ok) (void)unlink(temporary);
  return ok;
}

bool write_system_experience_report() {
  constexpr const char *directory = "/user/data/KfcStoreFirmwareDiagnostic";
  constexpr const char *path =
      "/user/data/KfcStoreFirmwareDiagnostic/system-experience.txt";
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr const char *keys[
      homebrew_tab::kSystemExperienceStatusFields] = {
      "state", "shape_failure", "calls", "resolved", "rejected",
      "errors", "path", "has_id", "has_nav_tree", "tabs",
      "first_tab_items", "first_tab_links", "views",
      "first_view_children", "first_child_strand"};
  char report[600]{};
  int used = std::snprintf(report, sizeof(report),
      "pid=%d\ngeneration=%llu\nprofile=system_13_0_exact\n"
      "observation=count_only\n", getpid(),
      static_cast<unsigned long long>(g_probe_generation));
  if (used <= 0 || used >= static_cast<int>(sizeof(report))) return false;
  for (std::size_t i = 0; i < homebrew_tab::kSystemExperienceStatusFields;
       ++i) {
    const int n = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%d\n", keys[i],
        g_system_experience_values[i].load(std::memory_order_acquire));
    if (n <= 0 || n >= static_cast<int>(sizeof(report) - used)) return false;
    used += n;
  }
  char tmp[] =
      "/user/data/KfcStoreFirmwareDiagnostic/system-experience.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(used)) {
    const ssize_t count = write(fd, report + done,
                                static_cast<std::size_t>(used) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, path) == 0;
  if (!ok) unlink(tmp);
  return ok;
}

bool write_store_bgs_timing_report() {
  constexpr const char *directory = "/user/data/KfcStoreFirmwareDiagnostic";
  constexpr const char *path =
      "/user/data/KfcStoreFirmwareDiagnostic/bgs-timing.txt";
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr const char *keys[
      homebrew_tab::kStoreBgsTimingStatusFields] = {
      "entry_captures", "nested_calls", "nested_bgs_exports",
      "cached_bgs_before", "bgs_candidates", "bgs_wrapped",
      "bgs_calls", "store_key_calls", "resolved", "rejected",
      "thrown", "cache_before", "cache_after",
      "experience_id_calls", "view_calls", "view_local_hits",
      "view_misses", "section_candidates", "section_match",
      "first_call_before_entry_return", "entry_returned",
      "call_restored", "direct_prototype", "writable_own_cache",
      "errors"};
  char report[800]{};
  int used = std::snprintf(report, sizeof(report),
      "pid=%d\ngeneration=%llu\nobservation=count_only\n", getpid(),
      static_cast<unsigned long long>(g_probe_generation));
  if (used <= 0 || used >= static_cast<int>(sizeof(report))) return false;
  for (std::size_t i = 0; i < homebrew_tab::kStoreBgsTimingStatusFields;
       ++i) {
    const int n = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n", keys[i],
        g_store_bgs_timing_values[i].load(std::memory_order_acquire));
    if (n <= 0 || n >= static_cast<int>(sizeof(report) - used)) return false;
    used += n;
  }
  char tmp[] =
      "/user/data/KfcStoreFirmwareDiagnostic/bgs-timing.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(used)) {
    const ssize_t count = write(fd, report + done,
                                static_cast<std::size_t>(used) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, path) == 0;
  if (!ok) unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
bool write_native_dynamic_candidate_observation_report(
    homebrew_tab::StoreObservationReason reason) {
  homebrew_tab::StoreBundleSupportReport support;
  support.observation_reason = reason;
  support.shellui_pid = getpid();
  support.shellui_generation = g_probe_generation;
  populate_diagnostic_executor_counts(support);
  StoreSystemSwVersion sw{};
  if (sceKernelGetProsperoSystemSwVersion(&sw) == 0) {
    std::size_t length = 0;
    while (length < sizeof(sw.version_str) && sw.version_str[length]) ++length;
    if (length > 0 && length < sizeof(sw.version_str))
      support.firmware_version.assign(sw.version_str, length);
  }
  return homebrew_tab::write_store_bundle_support_report(
      support, "/user/data/KfcStoreProbe");
}
#endif
#endif
#endif

#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
void observe_native_store_executor(MonoObject *executor) {
  std::lock_guard<std::mutex> lock(g_native_executor_identity_mutex);
  const unsigned previous = g_native_executor_last_ordinal;
  unsigned current = 0;
  unsigned status = 1;
  if (!executor || !g_mono.gchandle_new_weakref ||
      !g_mono.gchandle_get_target || !g_mono.gchandle_free) {
    status = 2;
  } else {
    for (std::size_t i = 0; i < g_native_executor_weak_handles.size(); ++i) {
      const auto handle = g_native_executor_weak_handles[i];
      if (!handle) continue;
      MonoObject *target = g_mono.gchandle_get_target(handle);
      if (!target) {
        g_mono.gchandle_free(handle);
        g_native_executor_weak_handles[i] = 0;
        g_native_executor_ordinals[i] = 0;
      } else if (target == executor) {
        current = g_native_executor_ordinals[i];
      }
    }
    if (!current) {
      if (g_native_executor_next_ordinal >= 9999) {
        status = 4;
      } else {
        const auto handle = g_mono.gchandle_new_weakref(executor, 0);
        if (!handle) {
          status = 3;
        } else {
          std::size_t slot = g_native_executor_weak_handles.size();
          for (std::size_t i = 0; i < g_native_executor_weak_handles.size(); ++i)
            if (!g_native_executor_weak_handles[i]) { slot = i; break; }
          if (slot == g_native_executor_weak_handles.size()) {
            slot = g_native_executor_next_slot++ %
                g_native_executor_weak_handles.size();
            g_mono.gchandle_free(g_native_executor_weak_handles[slot]);
          }
          current = ++g_native_executor_next_ordinal;
          g_native_executor_weak_handles[slot] = handle;
          g_native_executor_ordinals[slot] = current;
        }
      }
    }
  }
  if (current) g_native_executor_last_ordinal = current;
  g_native_executor_current_ordinal.store(current,
                                          std::memory_order_relaxed);
  g_native_executor_previous_ordinal.store(previous,
                                           std::memory_order_relaxed);
  g_native_executor_same_previous.store(
      current && current == previous ? 1u : 0u,
      std::memory_order_relaxed);
  g_native_executor_distinct_seen.store(g_native_executor_next_ordinal,
                                        std::memory_order_relaxed);
  g_native_executor_identity_status.store(status,
                                          std::memory_order_relaxed);
  g_native_executor_identity_revision.fetch_add(1,
      std::memory_order_release);
}
#endif

void run_script_hook(MonoObject *executor, MonoObject *bundle) {
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  // Persist the boundary before Mono name lookup: a first Store RunScript
  // fault can otherwise leave both the worker's name report and the visual
  // prelude report at zero. The ordinal correlates both bounded breadcrumbs.
  const unsigned ordinal =
      g_runtime_family_run_script_ordinal.fetch_add(
          1, std::memory_order_relaxed) + 1;
  if (!g_runtime_family_first_prelude_complete.load(
          std::memory_order_acquire))
    write_ten20_startup_breadcrumb("runscript_enter", 0, ordinal);
#endif
  MonoObject *exception = nullptr;
  MonoObject *name = g_mono.invoke(g_get_name, executor, nullptr, &exception);
  const std::string app =
      exception ? std::string() : utf8(reinterpret_cast<MonoString *>(name));
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (!g_runtime_family_first_prelude_complete.load(
          std::memory_order_acquire))
    write_ten20_startup_breadcrumb("runscript_name",
        homebrew_tab::is_store_executor(app) ? 1u : 0u, ordinal);
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
  const bool probe_search = homebrew_tab::is_search_executor(app);
  if (probe_search) {
    g_store_search_executor_seen.store(true, std::memory_order_release);
    const bool installed = eval(executor, kStoreSearchTransportProbeScript,
                                "kfc-search-transport-probe.js") &&
        eval(executor,
             "if(!globalThis.__kfcSearchTransportProbeV1)"
             "throw new Error('search-probe-unavailable');",
             "kfc-search-transport-probe-check.js");
    g_store_search_probe_installed.store(installed,
                                         std::memory_order_release);
  }
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE)
  const auto executor_observation = g_diagnostic_executor_counts.observe(app);
  if (executor_observation.first_in_class)
    write_ten20_startup_breadcrumb("runscript_class",
        static_cast<unsigned>(executor_observation.executor_class),
        g_diagnostic_executor_counts.snapshot().total);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  (void)g_executor_names.record(app);
#endif
#else
  (void)g_executor_names.record(app);
#endif
  homebrew_tab::StoreExecutorPreludeLease store_lease(g_store_prelude_gate, app);
  const bool probe_store = store_lease.active();
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (probe_store) {
    const std::uint64_t prelude_started_ms = monotonic_ms();
    const auto elapsed_ms = [](std::uint64_t start, std::uint64_t end) {
      return start && end >= start ? static_cast<unsigned>(end - start) : 0u;
    };
    g_runtime_family_prelude_count.fetch_add(1, std::memory_order_release);
    g_runtime_family_stages_expected.store(0, std::memory_order_release);
    g_runtime_family_stages_applied.store(0, std::memory_order_release);
    g_runtime_family_projection_eval_ms.store(0, std::memory_order_release);
    g_runtime_family_adapter_install_ms.store(0,
                                              std::memory_order_release);
    g_runtime_family_overlay_eval_ms.store(0,
                                           std::memory_order_release);
    g_runtime_family_draft_install_ms.store(0,
                                            std::memory_order_release);
    g_runtime_family_module_eval_ms.store(0, std::memory_order_release);
    g_runtime_family_pre_original_ms.store(0, std::memory_order_release);
    g_runtime_family_original_bundle_ms.store(0,
                                               std::memory_order_release);
    g_runtime_family_post_original_ms.store(0,
                                             std::memory_order_release);
    g_runtime_family_total_prelude_ms.store(0,
                                             std::memory_order_release);
    g_runtime_family_preflight_bundle.store(0, std::memory_order_relaxed);
    g_runtime_family_preflight_live.store(0, std::memory_order_relaxed);
    g_runtime_family_preflight_stages.store(0, std::memory_order_relaxed);
    g_runtime_family_preflight_category_length.store(0,
                                                      std::memory_order_relaxed);
    g_runtime_family_preflight_wait_ms.store(0, std::memory_order_relaxed);
    g_runtime_family_preflight_projection_age_ms.store(0,
                                                       std::memory_order_relaxed);
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
    g_runtime_family_search_module_eval.store(0, std::memory_order_release);
    g_runtime_family_search_arm_eval.store(0, std::memory_order_release);
    g_runtime_family_search_enable_eval.store(0, std::memory_order_release);
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
    g_runtime_family_install_module_eval.store(0, std::memory_order_release);
    g_runtime_family_install_nonce_eval.store(0, std::memory_order_release);
    g_store_login_observer_arm_eval.store(0, std::memory_order_release);
    g_store_login_observer_arm_revision.store(0,
                                             std::memory_order_release);
    g_store_login_press_channel.disarm();
#endif
    for (auto &value : g_runtime_family_status_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_action_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_route_latency_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_page_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_image_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_scan_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_family_install_values)
      value.store(0, std::memory_order_relaxed);
    for (auto &value : g_runtime_native_handoff_values)
      value.store(0, std::memory_order_relaxed);
    g_runtime_native_handoff_revision.store(0, std::memory_order_release);
    // These values describe only the current Store prelude. They do not
    // authorize Install, select a firmware, or identify a Webpack module.
    unsigned projection_checkpoints = 0;
    const auto note_runtime_stage = [&](unsigned stage, unsigned code) {
      g_runtime_family_stage.store(stage, std::memory_order_release);
      g_runtime_family_eval_code.store(code, std::memory_order_release);
      g_runtime_family_revision.fetch_add(1, std::memory_order_release);
      if (stage == 90u || stage == 92u)
        g_store_launch_failure_pending.store(true, std::memory_order_release);
      // Stage 4 runs once per projection chunk. Preserve every in-memory
      // observation, but checkpoint successful chunks sparsely so route
      // changes do not repeatedly open the diagnostics file on the JS thread.
      if (stage == 4u && code == 1u) {
        ++projection_checkpoints;
        const unsigned expected = g_runtime_family_stages_expected.load(
            std::memory_order_acquire);
        if (projection_checkpoints != 1u &&
            projection_checkpoints % 16u != 0u &&
            projection_checkpoints != expected)
          return;
      }
      const bool failure = stage == 90u || stage == 91u || stage == 92u;
      if (failure || !g_runtime_family_first_prelude_complete.load(
                         std::memory_order_acquire))
        write_ten20_startup_breadcrumb("runtime_family", stage, code,
                                      false, failure);
    };
    note_runtime_stage(1, bundle ? 1u : 0u);
    auto live = g_store_live_visual.startup_snapshot(monotonic_ms());
    const std::uint64_t started = monotonic_ms();
    while (!live && started) {
      const std::uint64_t now = monotonic_ms();
      if (!now || now < started || now - started >= 5000) break;
      usleep(100000);
      live = g_store_live_visual.startup_snapshot(monotonic_ms());
    }
    const std::uint64_t finished_wait = monotonic_ms();
    const unsigned waited_ms = started && finished_wait >= started ?
        static_cast<unsigned>(finished_wait - started) : 0u;
    g_runtime_family_preflight_bundle.store(bundle ? 1u : 0u,
                                            std::memory_order_release);
    g_runtime_family_preflight_live.store(live ? 1u : 0u,
                                          std::memory_order_release);
    g_runtime_family_preflight_stages.store(
        live ? static_cast<unsigned>(live->stage_scripts.size()) : 0u,
        std::memory_order_release);
    g_runtime_family_preflight_category_length.store(
        live ? static_cast<unsigned>(live->category_id.size()) : 0u,
        std::memory_order_release);
    g_runtime_family_preflight_wait_ms.store(waited_ms,
                                             std::memory_order_release);
    g_runtime_family_preflight_projection_age_ms.store(
        static_cast<unsigned>(g_store_live_visual.projection_age_ms(
            finished_wait)), std::memory_order_release);
    const bool preflight = homebrew_tab::runtime_family_visual_preflight(
        probe_store, bundle != nullptr, static_cast<bool>(live),
        live ? live->stage_scripts.size() : 0,
        live ? live->category_id.size() : 0);
    note_runtime_stage(2, preflight ? 1u : 0u);
    bool ready = preflight;
    unsigned failed_code = preflight ? 0u : 1u;
    const auto eval_runtime_stage = [&](unsigned stage, const char *script,
                                        const char *url) {
      if (!ready) return;
      const int code = eval_store_visual(executor, script, url);
      note_runtime_stage(stage, static_cast<unsigned>(code));
      ready = code == 1;
      if (!ready) failed_code = static_cast<unsigned>(code);
    };
    if (ready) {
      g_runtime_family_stages_expected.store(
          static_cast<unsigned>(live->stage_scripts.size()),
          std::memory_order_release);
      eval_runtime_stage(3, kStoreAdapterScript,
                         "kfc-runtime-family-adapter.js");
      const std::uint64_t projection_started_ms = monotonic_ms();
      unsigned applied = 0;
      for (const auto &stage : live->stage_scripts) {
        if (!ready) break;
        eval_runtime_stage(4, stage.c_str(),
                           "kfc-runtime-family-projection.js");
        if (ready) ++applied;
      }
      g_runtime_family_stages_applied.store(applied,
                                           std::memory_order_release);
      const std::uint64_t projection_finished_ms = monotonic_ms();
      if (projection_started_ms &&
          projection_finished_ms >= projection_started_ms)
        g_runtime_family_projection_eval_ms.store(
            static_cast<unsigned>(projection_finished_ms -
                                  projection_started_ms),
            std::memory_order_release);
      // Keep the validated JSON until the first naturally executed native
      // facade request. The existing visual install stage deletes it too
      // early for a runtime-family handoff.
      const std::uint64_t adapter_install_started_ms = monotonic_ms();
      eval_runtime_stage(5,
          "(function(){var a=globalThis.__kfcStoreFetchAdapterV1;"
          "var p=JSON.parse(globalThis.__kfcStoreVisualJsonV1);"
          "if(!a||!a.install(p,{fallback:false,forceSyntheticEms:false,"
          "allowNativeLayoutV2:true}))throw Error('adapter-install');"
          "var v=a.nativeStoreLayoutV2&&a.nativeStoreLayoutV2();"
          "var u=!v&&a.nativeStoreLayout&&a.nativeStoreLayout();"
          "globalThis.__kfcStoreUseCanonicalColdTemplateV1=!!"
          "(u&&u.version===1);"
          "globalThis.__kfcStoreEnableV2VisualTrialV1=!!"
          "((v&&v.version===2)||(u&&u.version===1));"
          "})()",
          "kfc-runtime-family-visual-install.js");
      g_runtime_family_adapter_install_ms.store(
          elapsed_ms(adapter_install_started_ms, monotonic_ms()),
          std::memory_order_release);
      // This verified Store executor receives only bounded, public helper
      // state. The worker tags each auxiliary projection with its account
      // epoch; a transition or an incomplete read leaves queue/saved empty.
      // No helper request or worker-thread EvalScript runs from this prelude.
      homebrew_tab::StoreRuntimeFamilyPublicState public_state{};
      public_state.epoch_before =
          g_store_account_epoch.load(std::memory_order_acquire);
      public_state.account_ready =
          g_store_account_fetch_ready_revision.load(
              std::memory_order_acquire) != 0 &&
          g_store_account_fetch_result.load(std::memory_order_acquire) ==
              static_cast<int>(homebrew_tab::StoreResidentResult::ready);
      {
        std::lock_guard<std::mutex> lock(g_store_account_mutex);
        public_state.account_script = g_store_account_public_js;
        public_state.account_epoch = g_store_account_public_epoch;
      }
      {
        std::lock_guard<std::mutex> lock(g_store_queue_mutex);
        public_state.queue_script = g_store_queue_js;
        public_state.queue_epoch = g_store_queue_public_epoch;
      }
      {
        std::lock_guard<std::mutex> lock(g_store_saved_mutex);
        public_state.saved_script = g_store_saved_js;
        public_state.saved_epoch = g_store_saved_public_epoch;
      }
      public_state.epoch_after =
          g_store_account_epoch.load(std::memory_order_acquire);
      const std::string public_state_script =
          homebrew_tab::runtime_family_public_state_script(public_state);
      eval_runtime_stage(5, public_state_script.c_str(),
                         "kfc-runtime-family-public-state.js");
      const std::uint64_t overlay_eval_started_ms = monotonic_ms();
      eval_runtime_stage(6, kStoreFullOverlayScript.c_str(),
                         "kfc-runtime-family-full-overlay.js");
      g_runtime_family_overlay_eval_ms.store(
          elapsed_ms(overlay_eval_started_ms, monotonic_ms()),
          std::memory_order_release);
      if (ready) {
        char install_full[256]{};
        const int n = std::snprintf(install_full, sizeof(install_full),
            "var f=globalThis.KfcFullOverlay;"
            "if(!f||!f.installDraftFromAdapter('%s'))"
            "throw Error('full-overlay-install');",
            live->category_id.c_str());
        if (n <= 0 || n >= static_cast<int>(sizeof(install_full))) {
          ready = false;
          failed_code = 3;
          note_runtime_stage(7, 3);
        } else {
          const std::uint64_t draft_install_started_ms = monotonic_ms();
          eval_runtime_stage(7, install_full,
                             "kfc-runtime-family-full-install.js");
          g_runtime_family_draft_install_ms.store(
              elapsed_ms(draft_install_started_ms, monotonic_ms()),
              std::memory_order_release);
        }
      }
      // The stock model is used only if a live native relationship is
      // discovered. Its Install candidate flag stays false, and the visual
      // trial never arms the native action bridge.
      eval_runtime_stage(8,
          "globalThis.__kfcNativeDynamicCandidateV1=true;"
          "globalThis.__kfcStoreRuntimeFamilyVisualOnlyV1=true;"
          "globalThis.__kfcTen20NativeInstallCandidateV1=false;"
          "globalThis.__kfcStoreNativeLoginArmedV1=false;"
          "globalThis.__kfcStoreNativeSearchArmedV1=false;"
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
          "if(globalThis.KfcLegacyRuntimeAccount)"
          "KfcLegacyRuntimeAccount.disarm();"
          "if(globalThis.KfcLegacyRuntimeInstall)"
          "KfcLegacyRuntimeInstall.uninstall();"
          "globalThis.__kfcStoreRuntimeFamilyActionCandidateV1=true;",
#else
          "globalThis.__kfcStoreRuntimeFamilyActionCandidateV1=false;",
#endif
          "kfc-runtime-family-visual-only.js");
      const std::uint64_t modules_started_ms = monotonic_ms();
      eval_runtime_stage(9, kTen20NativeStockTemplateScript.c_str(),
                         "kfc-runtime-family-stock-template1.js");
      eval_runtime_stage(9, kTen20NativeStockTemplatePart2Script.c_str(),
                         "kfc-runtime-family-stock-template2.js");
      eval_runtime_stage(9, kTen20NativeStockTemplatePart3Script.c_str(),
                         "kfc-runtime-family-stock-template3.js");
      eval_runtime_stage(9, kTen20NativeStockTemplatePart4Script.c_str(),
                         "kfc-runtime-family-stock-template4.js");
      eval_runtime_stage(9, kColdStockShapeTemplateScript,
                         "kfc-runtime-family-cold-stock-shape.js");
      eval_runtime_stage(9, kTen20NativeStockExperienceScript,
                         "kfc-runtime-family-stock-experience.js");
      eval_runtime_stage(9, kTen20NativeStockRefreshScript,
                         "kfc-runtime-family-stock-refresh.js");
      eval_runtime_stage(9, kTen20NativeStockCatalogScript,
                         "kfc-runtime-family-stock-catalog.js");
      eval_runtime_stage(9, kTen20NativeFullModelScript,
                         "kfc-runtime-family-full-model.js");
      eval_runtime_stage(9, kTen20NativeRoutesScript,
                         "kfc-runtime-family-routes.js");
      eval_runtime_stage(9, kTen20NativeSearchScript,
                         "kfc-runtime-family-search.js");
      eval_runtime_stage(9, kTen20NativeAccountScript,
                         "kfc-runtime-family-account.js");
      eval_runtime_stage(9, kTen20NativeCartScript,
                         "kfc-runtime-family-cart.js");
      eval_runtime_stage(9, kTen20NativeInstallScript,
                         "kfc-runtime-family-install-disabled.js");
      eval_runtime_stage(9, kTen20NativeFullBridgeScript,
                         "kfc-runtime-family-full-bridge.js");
      eval_runtime_stage(9, kTen20NativeLateFactoryScript,
                         "kfc-runtime-family-late-factory.js");
      eval_runtime_stage(10, kNativeCapabilityClassifierScript,
                         "kfc-runtime-family-native-classifier.js");
      eval_runtime_stage(10, kLegacyBgsCapabilityClassifierScript,
                         "kfc-runtime-family-bgs-classifier.js");
      eval_runtime_stage(10, kLegacyBgsRoleResolverScript,
                         "kfc-runtime-family-bgs-roles.js");
      eval_runtime_stage(10, kStoreRuntimeFamilySelectorScript,
                         "kfc-runtime-family-selector.js");
      eval_runtime_stage(10, kDynamicBgsExperienceScript,
                         "kfc-runtime-family-bgs-experience.js");
      eval_runtime_stage(10, kColdInlineFirstViewScript,
                         "kfc-runtime-family-inline-first-view.js");
      eval_runtime_stage(10, kColdBgsSeedScript,
                         "kfc-runtime-family-cold-seed.js");
      eval_runtime_stage(10, kNativeDeliveryCapturedScript,
                         "kfc-runtime-family-native-captured.js");
      eval_runtime_stage(10, kLegacyRuntimeCompanionsScript,
                         "kfc-runtime-family-companions.js");
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
      const int account_module_eval = ready ? eval_store_visual(executor,
          kLegacyRuntimeAccountScript,
          "kfc-runtime-family-account-observer.js") : 0;
      // Action discovery is independent of the visual Store graph. A missing
      // native bridge must leave the catalog usable and Install locked.
      const int install_module_eval = ready ? eval_store_visual(executor,
          kLegacyRuntimeInstallScript,
          "kfc-runtime-family-install-observer.js") : 0;
      g_runtime_family_install_module_eval.store(install_module_eval,
                                                 std::memory_order_release);
      if (install_module_eval == 1 &&
          g_runtime_public_nonce_ready.load(std::memory_order_acquire)) {
        char nonce[33]{};
        {
          std::lock_guard<std::mutex> lock(g_runtime_public_nonce_mutex);
          std::memcpy(nonce, g_runtime_public_nonce, sizeof(nonce));
        }
        char arm_nonce[192]{};
        const int n = std::snprintf(arm_nonce, sizeof(arm_nonce),
            "var o=globalThis.KfcLegacyRuntimeInstall;"
            "if(!o||!o.setStatusNonce('%s'))"
            "throw Error('install-status-nonce');", nonce);
        sodium_memzero(nonce, sizeof(nonce));
        if (n > 0 && n < static_cast<int>(sizeof(arm_nonce)))
          g_runtime_family_install_nonce_eval.store(eval_store_visual(
              executor, arm_nonce, "kfc-runtime-family-install-nonce.js"),
              std::memory_order_release);
      }
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
      // Search is an independent, fail-closed candidate. A missing keyboard
      // bridge must not suppress a valid visual Store graph.
      g_runtime_family_search_module_eval.store(ready ? eval_store_visual(
          executor, kLegacyRuntimeSearchScript,
          "kfc-runtime-family-typed-search.js") : 0,
          std::memory_order_release);
#endif
      eval_runtime_stage(10, kStoreFamilyBootstrapScript,
                         "kfc-runtime-family-bootstrap.js");
      eval_runtime_stage(10, kStoreRuntimeFamilyStatusScript,
                         "kfc-runtime-family-status.js");
      // The public feed is optional. It only refreshes rendered account,
      // queue, and saved views; failure must not invalidate a working Store.
      if (ready && g_runtime_public_nonce_ready.load(
              std::memory_order_acquire) &&
          eval_store_visual(executor, kLegacyRuntimeStatusFeedScript,
              "kfc-runtime-family-public-feed.js") == 1) {
        char nonce[33]{};
        {
          std::lock_guard<std::mutex> lock(g_runtime_public_nonce_mutex);
          std::memcpy(nonce, g_runtime_public_nonce, sizeof(nonce));
        }
        char arm_public[160]{};
        const int n = std::snprintf(arm_public, sizeof(arm_public),
            "var p=globalThis.__kfcStoreRuntimePublicFeedV1;"
            "if(!p||!p.arm({nonce:'%s'}))throw Error('public-feed-arm');",
            nonce);
        sodium_memzero(nonce, sizeof(nonce));
        if (n > 0 && n < static_cast<int>(sizeof(arm_public)))
          (void)eval_store_visual(executor, arm_public,
                                  "kfc-runtime-family-public-feed-arm.js");
      }
      g_runtime_family_module_eval_ms.store(
          elapsed_ms(modules_started_ms, monotonic_ms()),
          std::memory_order_release);
      eval_runtime_stage(11,
          "if(!globalThis.KfcColdBgsSeed||"
          "!KfcColdBgsSeed.arm({activeBundle:true,"
          "deferInitialView:true,allowDeferredFirstViewTrial:true}))"
          "throw Error('cold-arm');",
          "kfc-runtime-family-cold-arm.js");
      eval_runtime_stage(12,
          "if(!globalThis.KfcStoreFamilyBootstrap||"
          "!KfcStoreFamilyBootstrap.arm({activeStorePrelude:true}))"
          "throw Error('family-arm');",
          "kfc-runtime-family-arm.js");
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
      g_runtime_family_search_arm_eval.store(
          ready && g_runtime_family_search_module_eval.load(
              std::memory_order_acquire) == 1 &&
          arm_legacy_runtime_search(executor, app) ? 1 : 0,
          std::memory_order_release);
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
      if (ready && account_module_eval == 1 &&
          g_runtime_family_search_arm_eval.load(
              std::memory_order_acquire) == 1)
        (void)arm_legacy_runtime_account(executor);
#endif
      // Capture a numeric baseline while the original Store console method
      // is still present. The natural loader may replace that method before
      // the delayed status timers fire.
      eval_runtime_stage(12,
          "__kfcStoreRuntimeFamilyStatusV1.emit();",
          "kfc-runtime-family-before-status.js");
    }
    if (!ready) {
      const int cleanup = eval_store_visual(executor,
          kStoreRuntimeFamilyCleanupScript,
          "kfc-runtime-family-failed-cleanup.js");
      write_ten20_startup_breadcrumb("runtime_cleanup",
          static_cast<unsigned>(cleanup), failed_code, false, true);
      note_runtime_stage(90, failed_code);
    }
    const std::uint64_t original_started_ms = monotonic_ms();
    g_runtime_family_pre_original_ms.store(
        elapsed_ms(prelude_started_ms, original_started_ms),
        std::memory_order_release);
    g_script_original(executor, bundle);
    const std::uint64_t original_finished_ms = monotonic_ms();
    g_runtime_family_original_bundle_ms.store(
        elapsed_ms(original_started_ms, original_finished_ms),
        std::memory_order_release);
    note_runtime_stage(ready ? 13u : 91u, 1);
    if (ready) {
      const int finish = eval_store_visual(executor,
          "KfcStoreFamilyBootstrap.finishBundle();"
          "__kfcStoreRuntimeFamilyStatusV1.emit();",
          "kfc-runtime-family-finish.js");
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
      if (finish == 1 && g_runtime_family_search_arm_eval.load(
              std::memory_order_acquire) == 1) {
        const int enabled = eval_store_visual(executor,
            "globalThis.__kfcStoreNativeSearchArmedV1=true;",
            "kfc-runtime-family-search-enabled.js");
        g_runtime_family_search_enable_eval.store(enabled,
                                                   std::memory_order_release);
        if (enabled == 1) {
          g_store_executor_ready.store(true, std::memory_order_release);
          g_store_search_delivery_ready.store(true,
                                              std::memory_order_release);
        }
      }
      if (finish != 1 || g_runtime_family_search_enable_eval.load(
              std::memory_order_acquire) != 1) {
        g_store_search_press_channel.disarm();
        g_store_search_mailbox_status.disarm();
        (void)eval_store_visual(executor,
            "if(globalThis.KfcLegacyRuntimeSearch)"
            "KfcLegacyRuntimeSearch.disarm();"
            "globalThis.__kfcStoreNativeSearchArmedV1=false;",
            "kfc-runtime-family-search-disabled.js");
      }
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
      if (finish != 1 || g_runtime_family_search_enable_eval.load(
              std::memory_order_acquire) != 1) {
        g_store_login_press_channel.disarm();
        g_store_login_observer_arm_eval.store(0, std::memory_order_release);
        g_store_login_observer_arm_revision.store(0,
                                                std::memory_order_release);
        (void)eval_store_visual(executor,
            "globalThis.__kfcStoreNativeLoginArmedV1=false;"
            "if(globalThis.KfcLegacyRuntimeAccount)"
            "KfcLegacyRuntimeAccount.disarm();",
            "kfc-runtime-family-account-disabled.js");
      }
#endif
      note_runtime_stage(finish == 1 ? 14u : 92u,
                         static_cast<unsigned>(finish));
      if (finish == 1)
        g_runtime_family_first_prelude_complete.store(
            true, std::memory_order_release);
      if (finish != 1) {
        const int cleanup = eval_store_visual(executor,
            kStoreRuntimeFamilyCleanupScript,
            "kfc-runtime-family-finish-cleanup.js");
        write_ten20_startup_breadcrumb("runtime_cleanup",
            static_cast<unsigned>(cleanup),
            static_cast<unsigned>(finish), false, true);
      }
    }
    const std::uint64_t prelude_finished_ms = monotonic_ms();
    g_runtime_family_post_original_ms.store(
        elapsed_ms(original_finished_ms, prelude_finished_ms),
        std::memory_order_release);
    g_runtime_family_total_prelude_ms.store(
        elapsed_ms(prelude_started_ms, prelude_finished_ms),
        std::memory_order_release);
    // The report writer observes this revision. Publish the final timings
    // after the last stage marker, including when the original bundle fails.
    g_runtime_family_revision.fetch_add(1, std::memory_order_release);
    return;
  }
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
  StoreSystemSwVersion store_system_version{};
  const bool store_system_version_ok =
      sceKernelGetProsperoSystemSwVersion(&store_system_version) == 0;
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  const auto firmware_route = homebrew_tab::StoreFirmwareRoute::diagnostic;
#else
  const auto firmware_route = store_system_version_ok
      ? homebrew_tab::store_firmware_route(
            store_system_version.version,
#if defined(HBT_STORE_1360_NATIVE_CANDIDATE) && HBT_STORE_1360_NATIVE_CANDIDATE
            true,
#else
            false,
#endif
#if defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE
            true)
#else
            false)
#endif
      : homebrew_tab::StoreFirmwareRoute::diagnostic;
#endif
  if (probe_store &&
      firmware_route != homebrew_tab::StoreFirmwareRoute::legacy_1320) {
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
    observe_native_store_executor(executor);
#endif
    g_store_native_prelude_seen.store(true, std::memory_order_release);
    g_store_native_diagnostic_route.store(
        firmware_route == homebrew_tab::StoreFirmwareRoute::diagnostic,
        std::memory_order_release);
    write_ten20_startup_breadcrumb("prelude_entry");
    if (firmware_route ==
        homebrew_tab::StoreFirmwareRoute::native_dynamic_candidate)
      write_ten20_startup_breadcrumb("native_dynamic_candidate");
    if (firmware_route ==
        homebrew_tab::StoreFirmwareRoute::native_generic_candidate)
      write_ten20_startup_breadcrumb("native_generic_candidate");
    if (firmware_route == homebrew_tab::StoreFirmwareRoute::diagnostic) {
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
      write_ten20_startup_breadcrumb("diagnostic_only",
#else
      write_ten20_startup_breadcrumb("firmware_unrecognized",
#endif
          store_system_version_ok ? 1u : 0u, bundle ? 1u : 0u);
      write_ten20_startup_breadcrumb("original_start");
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
      const bool system_1360 =
          store_system_version_ok &&
          (store_system_version.version & 0xffffff00u) == 0x13600000u;
      const bool exact_system_hbc = system_1360 &&
          inspect_diagnostic_active_system_hbc(bundle);
      if (system_1360)
        write_ten20_startup_breadcrumb("system1360_identity",
            exact_system_hbc ? 1u : 0u);
      const int system_probe_code = exact_system_hbc
          ? eval_store_visual(executor,
                kStoreSystemExperienceShapeProbeScript,
                "kfc-system-experience-shape-probe.js") : 0;
      const int system_gate_code = system_probe_code == 1
          ? eval_store_visual(executor,
                "globalThis.__kfcStoreDiagnosticSystem1360ExactV1=1;",
                "kfc-system-1360-exact-gate.js") : 0;
      if (system_1360)
        write_ten20_startup_breadcrumb("system1360_probe",
            static_cast<unsigned>(system_probe_code),
            static_cast<unsigned>(system_gate_code));
      const int classifier_code = eval_store_visual(executor,
          kNativeCapabilityClassifierScript,
          "kfc-firmware-capability-classifier.js");
      write_ten20_startup_breadcrumb("classifier_eval",
          static_cast<unsigned>(classifier_code));
      const int observer_code = classifier_code == 1
          ? eval_store_visual(executor, kStoreFirmwareDiagnosticObserverScript,
                "kfc-firmware-diagnostic-observer.js") : 0;
      write_ten20_startup_breadcrumb("observer_eval",
          static_cast<unsigned>(observer_code));
#endif
      g_script_original(executor, bundle);
      write_ten20_startup_breadcrumb("original_returned");
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
      // RunScript schedules the Webpack entry after returning on some Store
      // versions. The observer restores itself on its bounded three-second
      // timer so that those native calls can still be classified.
      write_ten20_startup_breadcrumb("observer_wait",
          static_cast<unsigned>(observer_code));
#endif
      return;
    }
#if !defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY
    // The 10.20 path is deliberately isolated from the 13.20 BGS adapter.
    // All data was fetched and validated on the resident worker before this
    // Store JS thread runs; no network request or account action occurs here.
    // Only the established 10.20 route checks its two embedded HBC hashes.
    // The opt-in native trials use the interface shape and then validate the
    // naturally loaded Store relationships; they do not infer active bytes
    // from installed system or OTA files.
    const bool exact_bundle =
        firmware_route == homebrew_tab::StoreFirmwareRoute::native_1020 &&
        exact_ten20_store_bundle(bundle);
    const auto bundle_gate = homebrew_tab::ten20_visual_bundle_gate(
        g_store_run_arg.name.data(), bundle != nullptr, exact_bundle);
    const unsigned bundle_gate_code = static_cast<unsigned>(bundle_gate);
    g_ten20_dynamic_bundle_match.store(bundle_gate_code,
                                       std::memory_order_release);
    write_ten20_startup_breadcrumb("bundle_gate", bundle_gate_code);
    const bool visual_bundle_allowed =
        bundle_gate != homebrew_tab::Ten20VisualBundleGate::denied;
    g_ten20_dynamic_outcome.store(visual_bundle_allowed ? 2u : 1u,
                                   std::memory_order_release);
    if (visual_bundle_allowed) {
      auto live = g_store_live_visual.snapshot(monotonic_ms());
      const uint64_t started = monotonic_ms();
      while (!live && started) {
        const uint64_t now = monotonic_ms();
        if (!now || now < started || now - started >= 2000) break;
        usleep(100000);
        live = g_store_live_visual.snapshot(monotonic_ms());
      }
      g_ten20_dynamic_catalog_ready.store(live ? 1u : 0u,
                                          std::memory_order_release);
      write_ten20_startup_breadcrumb("catalog_snapshot", live ? 1u : 0u,
          live ? static_cast<unsigned>(live->ten20_stage_scripts.size()) : 0u);
      if (live) g_ten20_dynamic_outcome.store(3u,
                                             std::memory_order_release);
      if (live && !live->ten20_stage_scripts.empty() &&
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
          live->ten20_stage_scripts.size() <= 256) {
#else
          live->ten20_stage_scripts.size() <= 24) {
#endif
        g_ten20_dynamic_stages_expected.store(
            static_cast<unsigned>(live->ten20_stage_scripts.size()),
            std::memory_order_release);
        write_ten20_startup_breadcrumb("stage_eval_start", 0,
            static_cast<unsigned>(live->ten20_stage_scripts.size()));
        unsigned applied = 0;
        int stage_code = 1;
        for (const auto &stage : live->ten20_stage_scripts) {
          stage_code = eval_store_visual(executor, stage.c_str(),
                                         "kfc-ten20-catalog-stage.js");
          if (stage_code != 1) break;
          ++applied;
        }
        g_ten20_dynamic_stages_applied.store(applied,
                                             std::memory_order_release);
        g_ten20_dynamic_stage_eval.store(
            static_cast<unsigned>(stage_code), std::memory_order_release);
        write_ten20_startup_breadcrumb("stage_eval_done",
            static_cast<unsigned>(stage_code), applied);
        if (stage_code == 1) {
          g_ten20_dynamic_outcome.store(4u, std::memory_order_release);
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
          const int capability_code = eval_store_visual(
              executor, kNativeCapabilityClassifierScript,
              "kfc-native-capability-classifier.js");
          g_native_capability_eval.store(
              static_cast<unsigned>(capability_code),
              std::memory_order_release);
          write_ten20_startup_breadcrumb("capability_eval_done",
              static_cast<unsigned>(capability_code));
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
          int model_code = 1;
          if (firmware_route ==
                  homebrew_tab::StoreFirmwareRoute::native_dynamic_candidate ||
              firmware_route ==
                  homebrew_tab::StoreFirmwareRoute::native_generic_candidate) {
            model_code = eval_store_visual(executor,
                "globalThis.__kfcNativeDynamicCandidateV1=true;",
                "kfc-native-dynamic-candidate.js");
            write_ten20_startup_breadcrumb("native_dynamic_gate",
                static_cast<unsigned>(model_code));
          }
          const auto eval_model_stage = [&](const char *script,
                                            const char *url,
                                            const char *stage) {
            if (model_code != 1) return;
            model_code = eval_store_visual(executor, script, url);
            write_ten20_startup_breadcrumb(stage,
                static_cast<unsigned>(model_code));
          };
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
          // 10.20 constructs all native detail views during this first model
          // evaluation. Reuse the already validated public account result
          // before that construction, as the 13.20 path does below. Otherwise
          // every initially cached detail is built with the permanent
          // "Checking account access" placeholder. The public projection
          // contains only state and validated console ID, never pairing data.
          // Do not wait on the Store UI thread for a backend response.
          std::string ten20_account_js;
          const unsigned account_epoch_before =
              g_store_account_epoch.load(std::memory_order_acquire);
          const unsigned ten20_account_ready_revision =
              g_store_account_fetch_ready_revision.load(
                  std::memory_order_acquire);
          const bool ten20_account_ready =
              ten20_account_ready_revision != 0 &&
              g_store_account_fetch_result.load(
                  std::memory_order_acquire) ==
                  static_cast<int>(homebrew_tab::StoreResidentResult::ready);
          if (ten20_account_ready) {
            std::lock_guard<std::mutex> lock(g_store_account_mutex);
            ten20_account_js = g_store_account_public_js;
          }
          const unsigned account_epoch_after =
              g_store_account_epoch.load(std::memory_order_acquire);
          const bool public_snapshot_consistent =
              account_epoch_before == account_epoch_after;
          const bool ten20_public_script =
              ten20_account_js.size() <= 256 &&
              ten20_account_js.rfind(
                  "globalThis.__kfcStoreAccountStateV1={\"state\":\"", 0) == 0;
          int ten20_account_prime = 0;
#if defined(HBT_STORE_TEN20_ACCOUNT_PRIME) && HBT_STORE_TEN20_ACCOUNT_PRIME
          if (ten20_public_script && public_snapshot_consistent) {
            ten20_account_prime = eval_store_visual(executor,
                ten20_account_js.c_str(), "kfc-ten20-account-prime.js");
          }
#else
          (void)ten20_public_script;
          (void)public_snapshot_consistent;
#endif
          write_ten20_startup_breadcrumb("account_prime",
              static_cast<unsigned>(ten20_account_prime),
              ten20_account_ready_revision != 0 ? 1u : 0u);
          // The initial model never receives a queue copied across threads:
          // an account change can occur between any check and EvalScript.
          // Clear this verified Store executor, then let its nonce-bound
          // status poll publish only the current worker's validated queue.
          const int native_queue_prime = eval_store_visual(executor,
              "globalThis.__kfcStoreQueueStateV1=null;",
              "kfc-native-public-queue-prime.js");
          g_native_queue_prime_eval.store(
              static_cast<unsigned>(native_queue_prime),
              std::memory_order_release);
          g_native_queue_prime_ready.store(0, std::memory_order_release);
          g_native_queue_prime_revision.store(
              g_store_queue_revision.load(std::memory_order_acquire),
              std::memory_order_release);
          g_native_queue_prime_epoch.store(
              g_store_account_epoch.load(std::memory_order_acquire),
              std::memory_order_release);
          write_ten20_startup_breadcrumb("queue_prime",
              static_cast<unsigned>(native_queue_prime), 0u);
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
          const int lifecycle_trace_code = eval_store_visual(executor,
              kTen20NativeLifecycleTraceScript,
              "kfc-ten20-native-lifecycle-trace.js");
          write_ten20_startup_breadcrumb("lifecycle_trace",
              static_cast<unsigned>(lifecycle_trace_code));
#endif
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
          eval_model_stage(
              "globalThis.__kfcTen20NativeInstallCandidateV1=true;",
              "kfc-ten20-native-install-candidate.js", "model_install_optin");
#endif
          eval_model_stage(kStoreFullOverlayScript.c_str(),
              "kfc-ten20-full-overlay.js", "model_full_overlay");
          eval_model_stage(kTen20NativeStockTemplateScript.c_str(),
              "kfc-ten20-native-stock-template.js", "model_stock_template1");
          eval_model_stage(kTen20NativeStockTemplatePart2Script.c_str(),
              "kfc-ten20-native-stock-template-part2.js", "model_stock_template2");
          eval_model_stage(kTen20NativeStockTemplatePart3Script.c_str(),
              "kfc-ten20-native-stock-template-part3.js", "model_stock_template3");
          eval_model_stage(kTen20NativeStockTemplatePart4Script.c_str(),
              "kfc-ten20-native-stock-template-part4.js", "model_stock_template4");
          eval_model_stage(kTen20NativeStockExperienceScript,
              "kfc-ten20-native-stock-experience.js", "model_stock_experience");
          eval_model_stage(kTen20NativeStockRefreshScript,
              "kfc-ten20-native-stock-refresh.js", "model_stock_refresh");
          eval_model_stage(kTen20NativeStockCatalogScript,
              "kfc-ten20-native-stock-catalog.js", "model_stock_catalog");
#endif
          eval_model_stage(kTen20NativeFullModelScript,
              "kfc-ten20-native-full-model.js", "model_full_model");
          eval_model_stage(kTen20NativeRoutesScript,
              "kfc-ten20-native-routes.js", "model_routes");
          eval_model_stage(kTen20NativeSearchScript,
              "kfc-ten20-native-search.js", "model_search");
          eval_model_stage(kTen20NativeAccountScript,
              "kfc-ten20-native-account.js", "model_account");
          eval_model_stage(kTen20NativeCartScript,
              "kfc-ten20-native-cart.js", "model_cart");
          eval_model_stage(kTen20NativeInstallScript,
              "kfc-ten20-native-install.js", "model_install");
          eval_model_stage(kTen20NativeFullBridgeScript,
              "kfc-ten20-native-full-bridge.js", "model_full_bridge");
          eval_model_stage(kTen20NativeLateFactoryScript,
              "kfc-ten20-native-late-factory.js", "model_late_factory");
#else
          const int model_code = eval_store_visual(
              executor, kTen20NativeSeedModelScript,
              "kfc-ten20-native-seed-model.js");
#endif
          g_ten20_smoke_model_eval.store(
              static_cast<unsigned>(model_code), std::memory_order_release);
          write_ten20_startup_breadcrumb("model_eval_done",
              static_cast<unsigned>(model_code));
          const int hook_code = model_code == 1
              ? eval_store_visual(executor, kTen20NativeSeedHookScript,
                                  "kfc-ten20-native-seed-hook.js") : 0;
          if (model_code == 1)
            g_ten20_dynamic_outcome.store(5u, std::memory_order_release);
          g_ten20_smoke_hook_eval.store(
              static_cast<unsigned>(hook_code), std::memory_order_release);
          write_ten20_startup_breadcrumb("hook_eval_done",
              static_cast<unsigned>(hook_code));
          if (hook_code != 1)
            (void)eval(executor,
                "delete globalThis.KfcTen20NativeSeed;",
                "kfc-ten20-native-seed-cleanup.js");
          g_ten20_smoke_eval.store(hook_code == 1 ? 1u : 2u,
                                   std::memory_order_release);
          if (hook_code == 1) {
            g_ten20_dynamic_outcome.store(6u, std::memory_order_release);
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN && \
    defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
            write_ten20_startup_breadcrumb("search_arm_start");
            const bool search_armed = arm_ten20_native_search(executor, app);
            write_ten20_startup_breadcrumb("search_arm_done",
                search_armed ? 1u : 0u);
            g_store_executor_ready.store(true, std::memory_order_release);
#if defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION
            write_ten20_startup_breadcrumb("login_arm_start");
            const bool login_armed = arm_ten20_native_login(executor);
            write_ten20_startup_breadcrumb("login_arm_done",
                login_armed ? 1u : 0u);
#endif
#endif
          }
#else
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
          const bool focus_ready =
              eval_store_visual(executor, kTen20FocusDetailPlanScript,
                  "kfc-ten20-focus-plan.js") == 1 &&
              eval_store_visual(executor, kTen20LocalDetailRouteScript,
                  "kfc-ten20-local-detail-route.js") == 1 &&
              eval_store_visual(executor, kTen20LocalClientRouteScript,
                  "kfc-ten20-local-client-route.js") == 1;
#else
          const bool focus_ready = true;
#endif
          const int model_code = focus_ready ? eval_store_visual(
              executor, kTen20DynamicSceneScript,
              "kfc-ten20-dynamic-scene.js") : 0;
          g_ten20_smoke_model_eval.store(
              static_cast<unsigned>(model_code), std::memory_order_release);
          const int hook_code = model_code == 1
              ? eval_store_visual(executor, kTen20VisualSmokeHookScript,
                                  "kfc-ten20-visual-hook.js") : 0;
          if (model_code == 1)
            g_ten20_dynamic_outcome.store(5u, std::memory_order_release);
          g_ten20_smoke_hook_eval.store(
              static_cast<unsigned>(hook_code), std::memory_order_release);
          if (hook_code != 1)
            (void)eval(executor,
                "delete globalThis.__kfcTen20VisualModelV1;",
                "kfc-ten20-dynamic-cleanup.js");
          g_ten20_smoke_eval.store(hook_code == 1 ? 1u : 2u,
                                   std::memory_order_release);
          if (hook_code == 1)
            g_ten20_dynamic_outcome.store(6u, std::memory_order_release);
#endif
        }
        if (stage_code != 1)
          (void)eval(executor,
              "delete globalThis.__kfcStoreVisualJsonV1;",
              "kfc-ten20-stage-cleanup.js");
      }
    }
    if (g_ten20_smoke_eval.load(std::memory_order_acquire) == 0)
      g_ten20_smoke_eval.store(2u, std::memory_order_release);
    write_ten20_startup_breadcrumb("original_start",
        g_ten20_dynamic_outcome.load(std::memory_order_acquire));
    g_script_original(executor, bundle);
    write_ten20_startup_breadcrumb("original_returned",
        g_ten20_dynamic_outcome.load(std::memory_order_acquire));
    return;
#endif
  }
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  auto live_visual = probe_store ?
      g_store_live_visual.snapshot(monotonic_ms()) : nullptr;
  if (probe_store && !live_visual) {
    // The Store can start just as the resident reader is publishing a new
    // projection. Give that in-flight read a small, bounded chance to finish
    // on its own worker. Never do network I/O or EvalScript from this thread,
    // and never hold the Store startup for the helper's initial launch delay.
    const uint64_t started = monotonic_ms();
    while (!live_visual && started) {
      const uint64_t now = monotonic_ms();
      if (!now || now < started || now - started >= 2000) break;
      usleep(100000);
      live_visual = g_store_live_visual.snapshot(monotonic_ms());
    }
  }
  const bool visual_ready = static_cast<bool>(live_visual);
  const std::string store_category_id =
      live_visual ? live_visual->category_id : std::string();
#else
  const bool visual_ready = g_store_visual_ready;
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
  const std::string &store_category_id = g_store_resident_category_id;
#endif
#endif
#endif
  if (probe_store) {
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
    g_store_install_observer_eval.store(0, std::memory_order_relaxed);
    g_store_install_observer_arm_eval.store(0, std::memory_order_relaxed);
    g_store_install_observer_replay_eval.store(0, std::memory_order_relaxed);
    g_store_install_observer_replay_outcome.store(9,
                                                std::memory_order_relaxed);
    g_store_install_display_status_eval.store(0, std::memory_order_relaxed);
    g_store_install_observer_status_eval.store(0, std::memory_order_relaxed);
    g_store_install_observer_ready_eval.store(0, std::memory_order_relaxed);
    g_store_install_ui_pre_bgs_scene.store(0, std::memory_order_relaxed);
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    {
      std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
      if (g_store_search_executor_handle && g_mono.gchandle_free)
        g_mono.gchandle_free(g_store_search_executor_handle);
      g_store_search_executor_handle =
          g_mono.gchandle_new ? g_mono.gchandle_new(executor, 1) : 0;
      g_store_search_executor_name = g_store_search_executor_handle ? app : "";
      g_store_search_worker_probe_marker.store(false,
                                                std::memory_order_release);
      g_store_search_delivery_ready.store(false,
                                          std::memory_order_release);
      g_store_search_probe_eligible_revision.store(
          0, std::memory_order_release);
      g_store_search_ready_revision.store(0, std::memory_order_release);
      g_store_search_probe_attempts.store(0, std::memory_order_release);
      g_store_search_worker_probe_status.store(0,
                                               std::memory_order_release);
      g_store_search_probe_in_flight.store(false,
                                           std::memory_order_release);
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
      g_store_search_mailbox_status.disarm();
#endif
      g_store_search_executor_revision.fetch_add(1,
                                                 std::memory_order_release);
    }
#endif
    // These gates belong to this RunScript invocation. A later Elysion
    // instance must not inherit a successful result from the previous one.
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
    g_store_pre_install_code.store(0, std::memory_order_relaxed);
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
    g_store_bgs_arm_eval.store(0, std::memory_order_relaxed);
    g_store_bgs_adapter_eval.store(0, std::memory_order_relaxed);
    g_store_catalog_arm_eval.store(0, std::memory_order_relaxed);
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
    g_store_full_install_eval.store(0, std::memory_order_relaxed);
    g_store_full_active_eval.store(0, std::memory_order_relaxed);
    g_store_navigation_arm_eval.store(0, std::memory_order_relaxed);
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
    g_store_search_back_eval.store(0, std::memory_order_relaxed);
    g_store_search_back_arm_eval.store(0, std::memory_order_relaxed);
    g_store_search_back_state.store(0, std::memory_order_relaxed);
    g_store_search_back_eligible.store(0, std::memory_order_relaxed);
    g_store_search_back_handled.store(0, std::memory_order_relaxed);
    g_store_search_back_delegated.store(0, std::memory_order_relaxed);
    g_store_search_back_errors.store(0, std::memory_order_relaxed);
    g_store_search_back_accepted.store(0, std::memory_order_relaxed);
    g_store_search_back_rejected.store(0, std::memory_order_relaxed);
#endif
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
    g_store_live_client_eval.store(0, std::memory_order_relaxed);
    g_store_live_wiring_eval.store(0, std::memory_order_relaxed);
    g_store_live_client_arm_eval.store(0, std::memory_order_relaxed);
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    g_store_login_observer_arm_eval.store(0, std::memory_order_relaxed);
    g_store_login_observer_arm_revision.store(0,
                                              std::memory_order_relaxed);
    g_store_search_observer_arm_eval.store(0, std::memory_order_relaxed);
    g_store_search_observer_arm_revision.store(0,
                                               std::memory_order_relaxed);
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
    g_store_search_mailbox_client_eval.store(0,
                                            std::memory_order_relaxed);
    g_store_search_mailbox_client_arm_eval.store(0,
                                                std::memory_order_relaxed);
#endif
    g_store_install_navigation_probe_arm_eval.store(0,
                                                    std::memory_order_relaxed);
    g_store_install_navigation_telemetry_eval.store(0,
                                                   std::memory_order_relaxed);
#endif
#endif
#if !defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
    (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL)
    g_store_hbc_variant.store(0, std::memory_order_relaxed);
#endif
#endif
#endif
    // The one-shot report reads this buffer after the first Store run. Later
    // Store instances must not write it while the worker may be reporting.
    if (!g_store_executor_ready.load(std::memory_order_acquire)) {
      const size_t name_length = std::min(app.size(),
          sizeof(g_store_executor_name) - 1);
      for (size_t i = 0; i < name_length; ++i) {
        const unsigned char c = static_cast<unsigned char>(app[i]);
        g_store_executor_name[i] = c >= 32 && c <= 126 ? c : '?';
      }
      g_store_executor_name[name_length] = '\0';
    }
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
    inspect_store_hbc(bundle);
#endif
    const bool pre_fetch = eval(
        executor,
        "if (typeof globalThis.fetch !== 'function') "
        "throw new Error('kfc-fetch-unavailable');",
        "kfc-store-pre-fetch-check.js");
    g_store_pre_fetch_check.store(pre_fetch, std::memory_order_relaxed);
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
    g_store_pre_promise_check.store(eval(
        executor,
        "if(typeof globalThis.Promise!=='function')throw new Error('missing');",
        "kfc-store-pre-promise-check.js"), std::memory_order_relaxed);
    g_store_pre_response_check.store(eval(
        executor,
        "if(typeof globalThis.Response!=='function')throw new Error('missing');",
        "kfc-store-pre-response-check.js"), std::memory_order_relaxed);
    if (pre_fetch && visual_ready) {
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
      const StoreVisualAttempt attempt = apply_store_visual(
          executor, live_visual->stage_scripts, live_visual->install_script);
#else
      const StoreVisualAttempt attempt = apply_store_visual(
          executor, g_store_stage_scripts, g_store_install_script);
#endif
      g_store_pre_adapter_code.store(attempt.adapter, std::memory_order_relaxed);
      g_store_pre_stage_code.store(attempt.stage, std::memory_order_relaxed);
      g_store_pre_install_code.store(attempt.install, std::memory_order_relaxed);
      g_store_pre_stages_applied.store(attempt.applied, std::memory_order_relaxed);
      g_store_adapter_eval.store(attempt.adapter == 1, std::memory_order_relaxed);
      g_store_install_eval.store(attempt.install == 1, std::memory_order_relaxed);
    }
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
    const bool visual_installed = visual_ready &&
        g_store_pre_install_code.load(std::memory_order_relaxed) == 1;
#if defined(HBT_STORE_VISUAL_ONLY_BGS) && HBT_STORE_VISUAL_ONLY_BGS
    const bool bgs_gate = visual_installed;
#else
    const bool bgs_gate = visual_installed &&
        g_store_hbc_variant.load(std::memory_order_acquire) == 2;
#endif
    if (bgs_gate) {
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
      if (store_category_id.size() == 36) {
        std::string account_js;
        {
          std::lock_guard<std::mutex> lock(g_store_account_mutex);
          account_js = g_store_account_js;
        }
        (void)eval_store_visual(executor, account_js.c_str(),
                                "kfc-store-account-state.js");
        std::string queue_js;
        {
          std::lock_guard<std::mutex> lock(g_store_queue_mutex);
          queue_js = g_store_queue_js;
        }
        (void)eval_store_visual(executor, queue_js.c_str(),
                                "kfc-store-queue-state.js");
        std::string saved_js;
        {
          std::lock_guard<std::mutex> lock(g_store_saved_mutex);
          saved_js = g_store_saved_js;
        }
        (void)eval_store_visual(executor, saved_js.c_str(),
                                "kfc-store-saved-state.js");
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
        // The login marker is a fixed synthetic Store action. Its one-time
        // nonce is generated natively and its ConsoleLog channel is armed
        // before the overlay creates the focusable Sign in component.
        (void)eval_store_visual(executor,
            "globalThis.__kfcStoreNativeLoginArmedV1=false;",
            "kfc-store-login-disabled.js");
        g_store_login_press_channel.disarm();
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
        if (g_store_login_entropy_ready.load(std::memory_order_acquire) &&
            g_store_login_origin_ready.load(std::memory_order_acquire) &&
            g_console_original) {
          std::array<unsigned char, 16> random{};
          randombytes_buf(random.data(), random.size());
          char nonce[33]{};
          static constexpr char hex[] = "0123456789abcdef";
          for (std::size_t i = 0; i < random.size(); ++i) {
            nonce[2 * i] = hex[random[i] >> 4];
            nonce[2 * i + 1] = hex[random[i] & 15];
          }
          volatile unsigned char *secret = random.data();
          for (std::size_t i = 0; i < random.size(); ++i) secret[i] = 0;
          g_store_login_observer_eval.store(eval_store_visual(
              executor, kStoreLoginActionObserverScript.c_str(),
              "kfc-store-login-action-observer.js"),
              std::memory_order_relaxed);
          if (g_store_login_observer_eval.load(std::memory_order_relaxed) == 1 &&
              g_store_login_press_channel.arm(nonce)) {
            char status_nonce[33]{};
            {
              std::lock_guard<std::mutex> lock(
                  g_store_login_status_nonce_mutex);
              std::memcpy(status_nonce, g_store_login_status_nonce,
                          sizeof(status_nonce));
            }
            char arm[320]{};
            const int count = std::snprintf(arm, sizeof(arm),
                "var o=globalThis.__kfcStoreLoginActionObserverV1;"
                "if(!o||!o.arm({nonce:'%s',statusNonce:'%s'}))"
                "throw new Error('login-arm');",
                nonce, status_nonce);
            if (count > 0 && count < static_cast<int>(sizeof(arm)))
              g_store_login_observer_arm_eval.store(eval_store_visual(
                  executor, arm, "kfc-store-login-action-arm.js"),
                  std::memory_order_relaxed);
            if (g_store_login_observer_arm_eval.load(
                    std::memory_order_relaxed) == 1) {
              g_store_login_observer_arm_revision.store(
                  g_store_search_executor_revision.load(
                      std::memory_order_acquire),
                  std::memory_order_release);
#if (defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE) || \
    (defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION)
              const int enabled = eval_store_visual(executor,
                  "globalThis.__kfcStoreNativeLoginArmedV1=true;",
                  "kfc-store-login-enabled.js");
              if (enabled != 1) g_store_login_press_channel.disarm();
#else
              // Store-thread delivery is not yet proven on console. Keep the
              // read-only observer but hide the input action in this build.
              g_store_login_press_channel.disarm();
#endif
            } else g_store_login_press_channel.disarm();
          }
          volatile char *nonce_bytes = nonce;
          for (std::size_t i = 0; i < sizeof(nonce); ++i)
            nonce_bytes[i] = 0;
          g_store_login_revision.fetch_add(1, std::memory_order_release);
        }
#endif
        (void)eval_store_visual(executor,
            "globalThis.__kfcStoreNativeSearchArmedV1=false;",
            "kfc-store-search-disabled.js");
        g_store_search_diagnostic.disarm();
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
        g_store_search_mailbox_status.arm();
#endif
        if (g_store_login_entropy_ready.load(std::memory_order_acquire) &&
            g_store_search_executor_handle &&
            g_console_original) {
          std::array<unsigned char, 16> random{};
          randombytes_buf(random.data(), random.size());
          char nonce[33]{};
          static constexpr char hex[] = "0123456789abcdef";
          for (std::size_t i = 0; i < random.size(); ++i) {
            nonce[2 * i] = hex[random[i] >> 4];
            nonce[2 * i + 1] = hex[random[i] & 15];
          }
          volatile unsigned char *secret = random.data();
          for (std::size_t i = 0; i < random.size(); ++i) secret[i] = 0;
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
          g_store_search_mailbox_client_eval.store(eval_store_visual(
              executor, kStoreSearchMailboxClientScript,
              "kfc-store-search-mailbox-client.js"),
              std::memory_order_relaxed);
          if (g_store_search_mailbox_client_eval.load(
                  std::memory_order_relaxed) == 1) {
            char mailbox_arm[256]{};
            const int mailbox_count = std::snprintf(
                mailbox_arm, sizeof(mailbox_arm),
                "var m=globalThis.__kfcStoreSearchMailboxClientV1;"
                "if(!m||!m.arm({nonce:'%s'}))"
                "throw new Error('search-mailbox-arm');",
                nonce);
            if (mailbox_count > 0 &&
                mailbox_count < static_cast<int>(sizeof(mailbox_arm)))
              g_store_search_mailbox_client_arm_eval.store(eval_store_visual(
                  executor, mailbox_arm,
                  "kfc-store-search-mailbox-client-arm.js"),
                  std::memory_order_relaxed);
          }
          const bool mailbox_client_ready =
              g_store_search_mailbox_client_arm_eval.load(
                  std::memory_order_relaxed) == 1;
#else
          const bool mailbox_client_ready = true;
#endif
          g_store_search_observer_eval.store(eval_store_visual(
              executor, kStoreSearchActionObserverScript,
              "kfc-store-search-action-observer.js"),
              std::memory_order_relaxed);
          const bool search_press_armed = mailbox_client_ready &&
              g_store_search_observer_eval.load(std::memory_order_relaxed) == 1 &&
              g_store_search_press_channel.arm(nonce, app);
          if (search_press_armed && g_store_search_diagnostic.arm(nonce)) {
            char arm[240]{};
            const int count = std::snprintf(arm, sizeof(arm),
                "var o=globalThis.__kfcStoreSearchActionObserverV1;"
                "if(!o||!o.arm({nonce:'%s'}))throw new Error('search-arm');",
                nonce);
            if (count > 0 && count < static_cast<int>(sizeof(arm)))
              g_store_search_observer_arm_eval.store(eval_store_visual(
                  executor, arm, "kfc-store-search-action-arm.js"),
                  std::memory_order_relaxed);
            if (g_store_search_observer_arm_eval.load(
                    std::memory_order_relaxed) == 1) {
              g_store_search_observer_arm_revision.store(
                  g_store_search_executor_revision.load(
                      std::memory_order_acquire),
                  std::memory_order_release);
#if (defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE) || \
    (defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX)
              const int enabled = eval_store_visual(executor,
                  "globalThis.__kfcStoreNativeSearchArmedV1=true;",
                  "kfc-store-search-enabled.js");
              if (enabled != 1) {
                g_store_search_press_channel.retire(nonce);
                g_store_search_diagnostic.disarm();
              }
#else
              g_store_search_press_channel.retire(nonce);
              g_store_search_diagnostic.disarm();
#endif
            } else {
              g_store_search_press_channel.retire(nonce);
              g_store_search_diagnostic.disarm();
            }
          } else {
            if (search_press_armed) g_store_search_press_channel.retire(nonce);
            g_store_search_diagnostic.disarm();
          }
          volatile char *nonce_bytes = nonce;
          for (std::size_t i = 0; i < sizeof(nonce); ++i)
            nonce_bytes[i] = 0;
          g_store_search_revision.fetch_add(1, std::memory_order_release);
        }
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
        g_store_install_navigation_probe_eval.store(eval_store_visual(
            executor, kStoreInstallNavigationProbeScript,
            "kfc-store-install-navigation-probe.js"),
            std::memory_order_relaxed);
        if (g_store_install_navigation_probe_eval.load(
                std::memory_order_relaxed) == 1)
          g_store_install_navigation_probe_arm_eval.store(eval_store_visual(
              executor,
              "var p=globalThis.__kfcStoreInstallNavigationProbeV1;"
              "if(!p||!p.armVisualOnly())throw new Error('install-nav-arm');",
              "kfc-store-install-navigation-arm.js"),
              std::memory_order_relaxed);
        if (g_store_install_navigation_probe_arm_eval.load(
                std::memory_order_relaxed) == 1)
          g_store_install_navigation_telemetry_eval.store(
              eval_store_visual(executor,
                  kStoreInstallNavigationTelemetryScript,
                  "kfc-store-install-navigation-telemetry.js"),
              std::memory_order_relaxed);
#endif
#endif
        g_store_full_overlay_eval.store(eval_store_visual(
            executor, kStoreFullOverlayScript.c_str(),
            "kfc-store-full-overlay.js"),
            std::memory_order_relaxed);
        if (g_store_full_overlay_eval.load(std::memory_order_relaxed) == 1) {
          char install_full[256];
          const int n = std::snprintf(
              install_full, sizeof(install_full),
              "var f=globalThis.KfcFullOverlay;"
              "if(!f||!f.installDraftFromAdapter('%s'))"
              "throw new Error('full-overlay-install');",
              store_category_id.c_str());
          if (n > 0 && n < static_cast<int>(sizeof(install_full)))
            g_store_full_install_eval.store(eval_store_visual(
                executor, install_full, "kfc-store-full-overlay-install.js"),
                std::memory_order_relaxed);
        }
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
        g_store_system_nav_shape_post_eval.store(0,
            std::memory_order_release);
        g_store_system_nav_shape_eval.store(eval_store_visual(
            executor, kStoreSystemNavigationShapeProbeScript,
            "kfc-store-system-navigation-shape-probe.js"),
            std::memory_order_release);
        if (g_store_system_nav_shape_eval.load(std::memory_order_acquire) == 1)
          g_store_system_nav_shape_arm_eval.store(eval_store_visual(
              executor,
              "var p=globalThis.__kfcStoreSystemNavigationShapeProbeV1;"
              "if(!p)throw new Error('system-navigation-shape-missing');"
              "p.probe();",
              "kfc-store-system-navigation-shape-read.js"),
              std::memory_order_release);
        g_store_system_nav_shape_revision.fetch_add(1,
            std::memory_order_release);
#endif
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
        if (g_store_full_install_eval.load(std::memory_order_relaxed) == 1) {
          g_store_system_openurl_eval.store(eval_store_visual(
              executor, kStoreSystemOpenUrlProbeScript,
              "kfc-store-system-openurl-probe.js"),
              std::memory_order_relaxed);
          if (g_store_system_openurl_eval.load(std::memory_order_relaxed) == 1) {
            char arm_openurl[320]{};
            const int count = std::snprintf(arm_openurl,
                sizeof(arm_openurl),
                "var p=globalThis.__kfcStoreSystemOpenUrlProbeV1;"
                "if(!p)throw new Error('openurl-missing');"
                "if(!p.install('%s')){"
                "if(globalThis.console&&typeof console.warn==='function')"
                "console.warn(p.report());"
                "throw new Error('openurl-arm');}",
                store_category_id.c_str());
            if (count > 0 && count < static_cast<int>(sizeof(arm_openurl)))
              g_store_system_openurl_arm_eval.store(eval_store_visual(
                  executor, arm_openurl,
                  "kfc-store-system-openurl-arm.js"),
                  std::memory_order_relaxed);
          }
          g_store_system_openurl_revision.fetch_add(1,
              std::memory_order_release);
        }
#endif
      }
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL && \
    (!defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD)
      g_store_cta_probe_eval.store(eval_store_visual(
          executor, kStoreInstallCtaProbeScript,
          "kfc-store-install-cta-probe.js"), std::memory_order_relaxed);
      if (g_store_cta_probe_eval.load(std::memory_order_relaxed) == 1)
        g_store_cta_probe_arm_eval.store(eval_store_visual(
            executor,
            "var p=globalThis.__kfcStoreInstallCtaProbeV1;"
            "if(!p||!p.armVisualOnly())throw new Error('cta-probe-arm');",
            "kfc-store-install-cta-probe-arm.js"),
            std::memory_order_relaxed);
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      // Load an inert observer in the first Store realm before BGS #606.
      // The native helper may activate only after that first bundle has run;
      // its nonce-bound status callback arms this same realm later.
      g_store_install_observer_eval.store(eval_store_visual(
          executor, kStoreInstallPressObserverScript,
          "kfc-store-install-press-observer.js"),
          std::memory_order_release);
      StoreInstallUiScripts install_ui;
      {
        std::lock_guard<std::mutex> lock(g_store_install_ui_scripts_mutex);
        install_ui = g_store_install_ui_scripts;
      }
      const auto install_epoch_matches = [&install_ui]() {
        return install_ui.epoch != 0 &&
            g_store_install_ui_epoch.load(std::memory_order_acquire) ==
                install_ui.epoch;
      };
      // FocusActiveScene may still be Home while this exact Store Elysion
      // bundle starts. Record that timing, but native dispatch must perform
      // a new Store scene check before any installation or consent.
      g_store_install_ui_pre_bgs_scene.store(current_install_scene_code(),
          std::memory_order_release);
      if (install_epoch_matches()) {
        if (g_store_install_observer_eval.load(std::memory_order_acquire) == 1 &&
            !install_ui.observer_arm_js.empty() &&
            install_ui.observer_arm_js.size() <= 65536 &&
            install_epoch_matches() &&
            g_store_press_channel.armed_for_epoch(install_ui.epoch) &&
            install_epoch_matches()) {
          g_store_install_observer_arm_eval.store(eval_store_visual(
              executor, install_ui.observer_arm_js.c_str(),
              "kfc-store-install-observer-arm.js"),
              std::memory_order_release);
          // A worker disarm can race the EvalScript call. In that case remove
          // the JS shim before BGS #606 can capture its loader.
          if (!install_epoch_matches() ||
              !g_store_press_channel.armed_for_epoch(install_ui.epoch)) {
            (void)eval_store_visual(
                executor,
                "var o=globalThis.__kfcStoreInstallPressObserverV1;"
                "if(o&&typeof o.uninstall==='function')o.uninstall();",
                "kfc-store-install-observer-race-cleanup.js");
            g_store_install_observer_arm_eval.store(0,
                std::memory_order_release);
          }
        }
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
        if (g_store_install_observer_arm_eval.load(
                std::memory_order_acquire) == 1) {
          char status_nonce[33]{};
          {
            std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
            std::memcpy(status_nonce, g_store_login_status_nonce,
                        sizeof(status_nonce));
          }
          bool valid_nonce = true;
          for (std::size_t i = 0; i < 32; ++i)
            valid_nonce = valid_nonce &&
                ((status_nonce[i] >= '0' && status_nonce[i] <= '9') ||
                 (status_nonce[i] >= 'a' && status_nonce[i] <= 'f'));
          if (valid_nonce && status_nonce[32] == 0) {
            char status_arm[192]{};
            const int count = std::snprintf(status_arm, sizeof(status_arm),
                "var o=globalThis.__kfcStoreInstallPressObserverV1;"
                "if(o)o.setStatusNonce('%s');", status_nonce);
            if (count > 0 && count < static_cast<int>(sizeof(status_arm)))
              (void)eval_store_visual(executor, status_arm,
                  "kfc-store-install-status-arm.js");
          }
          sodium_memzero(status_nonce, sizeof(status_nonce));
        }
#endif
        // A completed or failed install may disarm the press channel while
        // still having an epoch-bound status to show on the next Store open.
        if (!install_ui.display_status_js.empty() &&
            install_ui.display_status_js.size() <= 65536 &&
            install_epoch_matches()) {
          g_store_install_display_status_eval.store(eval_store_visual(
              executor, install_ui.display_status_js.c_str(),
              "kfc-store-install-display-status.js"),
              std::memory_order_release);
        }
      }
#else
      // The non-live experiment defines an idle observer only.
      (void)eval_store_visual(executor, kStoreInstallPressObserverScript,
                              "kfc-store-install-press-observer.js");
#endif
#endif
      g_store_bgs_adapter_eval.store(eval_store_visual(
          executor, kStoreBgsAdapterScript, "kfc-store-bgs-adapter.js"),
          std::memory_order_relaxed);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      // BGS may have captured the exact #606 loader before this helper epoch
      // became ready. Reuse it only on this Store executor's JS thread.
      if (g_store_install_observer_arm_eval.load(
              std::memory_order_acquire) == 1 &&
          g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1 &&
          install_epoch_matches() &&
          g_store_press_channel.armed_for_epoch(install_ui.epoch)) {
        g_store_install_observer_replay_eval.store(eval_store_visual(
            executor,
            "var b=globalThis.__kfcStoreBgsAdapterV1;"
            "var r=b&&typeof b.replayInstallObserver==='function'?"
            "b.replayInstallObserver():0;"
            "if(typeof r!=='number'||Math.floor(r)!==r||r<0||r>4)"
            "throw new Error('install-replay-outcome');"
            "if(globalThis.console&&typeof console.warn==='function')"
            "console.warn('kfcrp1|'+r);",
            "kfc-store-install-observer-replay.js"),
            std::memory_order_release);
      }
#endif
      if (g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1 &&
          store_category_id.size() == 36) {
        g_store_catalog_adapter_eval.store(eval_store_visual(
            executor, kStoreCatalogAdapterScript,
            "kfc-store-catalog-adapter.js"), std::memory_order_relaxed);
        if (g_store_catalog_adapter_eval.load(std::memory_order_relaxed) == 1) {
          char arm[320];
          const int n = std::snprintf(
              arm, sizeof(arm),
#if defined(HBT_STORE_VISUAL_ONLY_BGS) && HBT_STORE_VISUAL_ONLY_BGS
              "var c=globalThis.__kfcStoreCatalogAdapterV1;"
              "if(!c||!c.armVisualOnly({categoryId:'%s'}))"
              "throw new Error('catalog-arm');",
#else
              "var c=globalThis.__kfcStoreCatalogAdapterV1;"
              "if(!c||!c.arm({verifiedHbcSha256:"
              "'88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb',"
              "categoryId:'%s'}))throw new Error('catalog-arm');",
#endif
              store_category_id.c_str());
          if (n > 0 && n < static_cast<int>(sizeof(arm)))
            g_store_catalog_arm_eval.store(eval_store_visual(
                executor, arm, "kfc-store-catalog-arm.js"),
                std::memory_order_relaxed);
        }
      }
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
      if (g_store_full_install_eval.load(std::memory_order_relaxed) == 1 &&
          g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1) {
        g_store_navigation_eval.store(eval_store_visual(
            executor, kStoreNavigationAdapterScript,
            "kfc-store-navigation-adapter.js"), std::memory_order_relaxed);
        if (g_store_navigation_eval.load(std::memory_order_relaxed) == 1)
          g_store_navigation_arm_eval.store(eval_store_visual(
              executor,
              "var n=globalThis.__kfcStoreNavigationAdapterV1;"
              "if(!n||!n.armVisualOnly())throw new Error('navigation-arm');",
              "kfc-store-navigation-arm.js"), std::memory_order_relaxed);
        if (g_store_navigation_arm_eval.load(std::memory_order_relaxed) == 1) {
          g_store_image_eval.store(eval_store_visual(
              executor, kStoreImageAdapterScript,
              "kfc-store-image-adapter.js"), std::memory_order_relaxed);
          if (g_store_image_eval.load(std::memory_order_relaxed) == 1) {
            char arm_image[768];
            const int n = std::snprintf(
                arm_image, sizeof(arm_image),
                "var i=globalThis.__kfcStoreImageAdapterV1;"
                "if(!i||!i.armVisualOnly({categoryId:'%s',origin:'%s'}))"
                "throw new Error('image-arm');",
                store_category_id.c_str(), g_store_origin.c_str());
            if (n > 0 && n < static_cast<int>(sizeof(arm_image)))
              g_store_image_arm_eval.store(eval_store_visual(
                  executor, arm_image, "kfc-store-image-arm.js"),
                  std::memory_order_relaxed);
          }
          g_store_utility_eval.store(eval_store_visual(
              executor, kStoreUtilityAdapterScript,
              "kfc-store-utility-adapter.js"), std::memory_order_relaxed);
          if (g_store_utility_eval.load(std::memory_order_relaxed) == 1)
            g_store_utility_arm_eval.store(eval_store_visual(
                executor,
                "var u=globalThis.__kfcStoreUtilityAdapterV1;"
                "if(!u||!u.armVisualOnly())throw new Error('utility-arm');",
                "kfc-store-utility-arm.js"), std::memory_order_relaxed);
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
          g_store_search_back_eval.store(eval_store_visual(
              executor, kStoreSearchBackAdapterScript,
              "kfc-store-search-back-adapter.js"),
              std::memory_order_relaxed);
          if (g_store_search_back_eval.load(
                  std::memory_order_relaxed) == 1)
            g_store_search_back_arm_eval.store(eval_store_visual(
                executor,
                "var a=globalThis.__kfcStoreSearchBackAdapterV1;"
                "if(!a||!a.armVisualOnly())"
                "throw new Error('search-back-arm');",
                "kfc-store-search-back-arm.js"),
                std::memory_order_relaxed);
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
          if (g_store_utility_arm_eval.load(std::memory_order_relaxed) == 1)
            (void)eval_store_visual(
                executor,
                "var u=globalThis.__kfcStoreUtilityAdapterV1;"
                "if(!u||!u.enableNativeSearchProbe())"
                "throw new Error('search-probe-route');",
                "kfc-store-native-search-probe-route.js");
#endif
        } else {
          // A full set of synthetic detail pages without a safe card route
          // would recreate the stock GameHub error. Keep the proven shelf.
          (void)eval_store_visual(
              executor,
              "var f=globalThis.KfcFullOverlay;"
              "if(f&&typeof f.uninstall==='function')f.uninstall();",
              "kfc-store-full-overlay-fallback.js");
        }
      }
#endif
      if (g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1)
        g_store_bgs_arm_eval.store(eval_store_visual(
            executor,
#if defined(HBT_STORE_VISUAL_ONLY_BGS) && HBT_STORE_VISUAL_ONLY_BGS
            "var b=globalThis.__kfcStoreBgsAdapterV1;"
            "if(!b||!b.armVisualOnly())throw new Error('bgs-arm');",
#else
            "var b=globalThis.__kfcStoreBgsAdapterV1;"
            "if(!b||!b.arm({verifiedHbcSha256:"
            "'88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb'"
            "}))throw new Error('bgs-arm');",
#endif
            "kfc-store-bgs-arm.js"), std::memory_order_relaxed);
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
      // The read-only feed starts on this Store JS thread. Its callback may
      // run only after BGS has mounted; a rejected early replacement is
      // retried by the client, without worker-thread EvalScript or routing.
      if (g_store_bgs_arm_eval.load(std::memory_order_relaxed) == 1 &&
          g_store_full_install_eval.load(std::memory_order_relaxed) == 1 &&
          g_store_navigation_arm_eval.load(std::memory_order_relaxed) == 1 &&
          g_store_live_listener_started.load(std::memory_order_acquire)) {
        char live_nonce[33]{};
        {
          std::lock_guard<std::mutex> lock(g_store_live_listener_nonce_mutex);
          std::memcpy(live_nonce, g_store_live_listener_nonce,
                      sizeof(live_nonce));
        }
        bool nonce_ready = live_nonce[32] == '\0';
        for (unsigned i = 0; i < 32 && nonce_ready; ++i)
          nonce_ready = (live_nonce[i] >= '0' && live_nonce[i] <= '9') ||
              (live_nonce[i] >= 'a' && live_nonce[i] <= 'f');
        if (nonce_ready) {
          g_store_live_client_eval.store(eval_store_visual(
              executor, kStoreLiveVisualClientScript,
              "kfc-store-live-visual-client.js"),
              std::memory_order_relaxed);
          if (g_store_live_client_eval.load(std::memory_order_relaxed) == 1)
            g_store_live_wiring_eval.store(eval_store_visual(
                executor, kStoreLiveVisualWiringScript,
                "kfc-store-live-visual-wiring.js"),
                std::memory_order_relaxed);
          if (g_store_live_wiring_eval.load(std::memory_order_relaxed) == 1) {
            char arm_live[224]{};
            const int n = std::snprintf(arm_live, sizeof(arm_live),
                "(function(){var v=globalThis.__kfcStoreLiveVisualWiringV1;"
                "if(!v||!v.arm('%s'))throw new Error('live-visual-arm');})()",
                live_nonce);
            if (n > 0 && n < static_cast<int>(sizeof(arm_live)))
              g_store_live_client_arm_eval.store(eval_store_visual(
                  executor, arm_live, "kfc-store-live-visual-arm.js"),
                  std::memory_order_relaxed);
          }
        }
        sodium_memzero(live_nonce, sizeof(live_nonce));
      }
#endif
    }
    if (g_store_bgs_arm_eval.load(std::memory_order_relaxed) != 1) {
      // Remove either shim before installing a separate Function.call owner.
      // On cleanup failure leave the Store untouched by any further hook.
      const bool shim_evaluated =
          g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1 ||
          g_store_catalog_adapter_eval.load(std::memory_order_relaxed) == 1;
      const int cleanup = shim_evaluated
          ? eval_store_visual(
                executor,
                "(function(){var b=globalThis.__kfcStoreBgsAdapterV1;"
                "var c=globalThis.__kfcStoreCatalogAdapterV1;"
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
                "var n=globalThis.__kfcStoreNavigationAdapterV1;"
                "var i=globalThis.__kfcStoreImageAdapterV1;"
                "var u=globalThis.__kfcStoreUtilityAdapterV1;"
                "var f=globalThis.KfcFullOverlay;"
                "if(n&&typeof n.uninstall==='function')n.uninstall();"
                "if(i&&typeof i.uninstall==='function')i.uninstall();"
                "if(u&&typeof u.uninstall==='function')u.uninstall();"
                "if(f&&typeof f.uninstall==='function')f.uninstall();"
#endif
                "if(b&&typeof b.uninstall==='function')b.uninstall();"
                "if(c&&typeof c.uninstall==='function')c.uninstall();})()",
                "kfc-store-bgs-cleanup.js")
          : 1;
      g_store_bgs_cleanup_eval.store(cleanup, std::memory_order_relaxed);
      if (cleanup == 1)
        g_store_bgs_observer_eval.store(eval_store_visual(
            executor, kStoreBgsObserverScript,
            "kfc-store-bgs-observer.js"), std::memory_order_relaxed);
    }
#endif
#endif
  }
#endif
  if (!g_store_only_hook.load(std::memory_order_acquire) &&
      app.size() <= 256 && app.find("rnps-home") != std::string::npos) {
    g_query_probe.start(homebrew_tab::QueryProbe::Kind::Home,
                        monotonic_ms(), 45000);
    g_home_started_ms.store(monotonic_ms(), std::memory_order_release);
  } else if (app.size() <= 256 &&
             app.find("rnps-library") != std::string::npos) {
    g_query_probe.start(homebrew_tab::QueryProbe::Kind::Library,
                        monotonic_ms(), 20000);
  } else if (app.size() <= 256 &&
             app.find("monte-carlo") != std::string::npos) {
    g_query_probe.start(homebrew_tab::QueryProbe::Kind::MediaHub,
                        monotonic_ms(), 20000);
  }
#if defined(HBT_SHAPE_PROBE) && HBT_SHAPE_PROBE
  const uint64_t shape_now = monotonic_ms();
  if (g_shape_bridge_armed.load(std::memory_order_acquire) &&
      homebrew_tab::shape_injection_window(
          g_shape_install_ms.load(std::memory_order_acquire),
          g_shape_library_ms.load(std::memory_order_acquire), shape_now) &&
      !disabled() &&
      app.size() <= 256) {
    const char *label = app.find("rnps-home") != std::string::npos
                            ? "home"
                            : app.find("rnps-library") != std::string::npos
                                  ? "library"
                                  : nullptr;
    if (label) {
      if (std::strcmp(label, "library") == 0) {
        uint64_t unseen = 0;
        (void)g_shape_library_ms.compare_exchange_strong(
            unseen, shape_now, std::memory_order_release,
            std::memory_order_relaxed);
      }
      const char *config = std::strcmp(label, "home") == 0
          ? "globalThis.__homebrewShapeProbeApp='home';"
          : "globalThis.__homebrewShapeProbeApp='library';";
      if (!eval(executor, config, "homebrew-shape-config.js") ||
          !eval(executor, kShapeProbeScript, "homebrew-shape-probe.js"))
        LOG_WARN("Shape probe prelude failed for %s", label);
    }
  }
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
  if (!g_store_only_hook.load(std::memory_order_acquire) &&
      !disabled() && app.size() <= 256 &&
      app.find("rnps-home") != std::string::npos) {
    // EvalScript must run on this executor's JS thread, before its bundle.
    std::string config_js;
    {
      std::lock_guard<std::mutex> lock(g_catalog_mutex);
      config_js = g_config_js;
    }
    if (config_js.empty()) {
      g_script_original(executor, bundle);
      return;
    }
    const bool config = eval(executor, config_js.c_str(),
                             "homebrew-tab-config.js");
    const bool script = config && eval(executor, kHomeScript,
                                        "homebrew-tab.js");
    g_home_evaluated.store(script, std::memory_order_release);
    status(script ? "home_script_evaluated; tab_shape_unverified"
                  : "home_script_eval_failed; stock rows unchanged");
  }
#endif
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
  if (probe_store) {
    const bool installed = eval(executor, kTen20ExperienceProbeScript,
                                "kfc-ten20-experience-probe.js");
    g_ten20_experience_eval.store(installed ? 1u : 2u,
                           std::memory_order_release);
  }
#endif
#if defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE
  if (probe_store) {
    // The hook must run before this Store bundle's first RunScript. Keep the
    // data and hook evaluations separate so an early failure has a bounded
    // stage code, with no managed exception text or script body in the report.
    const int model_code = eval_store_visual(
        executor, kTen20VisualSmokeModelScript,
        "kfc-ten20-visual-smoke-model.js");
    g_ten20_smoke_model_eval.store(static_cast<unsigned>(model_code),
                                  std::memory_order_release);
    const int hook_code = model_code == 1
        ? eval_store_visual(executor, kTen20VisualSmokeHookScript,
                            "kfc-ten20-visual-smoke-hook.js")
        : 0;
    g_ten20_smoke_hook_eval.store(static_cast<unsigned>(hook_code),
                                 std::memory_order_release);
    g_ten20_smoke_eval.store(hook_code == 1 ? 1u : 2u,
                            std::memory_order_release);
    if (hook_code != 1)
      (void)eval(executor, "delete globalThis.__kfcTen20VisualModelV1;",
                 "kfc-ten20-visual-smoke-cleanup.js");
  }
#endif
  g_script_original(executor, bundle);
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
  if (probe_search &&
      !g_store_search_probe_installed.load(std::memory_order_acquire)) {
    const bool installed =
        eval(executor, kStoreSearchTransportProbeScript,
             "kfc-search-transport-probe-post.js") &&
        eval(executor,
             "if(!globalThis.__kfcSearchTransportProbeV1)"
             "throw new Error('search-probe-unavailable');",
             "kfc-search-transport-probe-post-check.js");
    g_store_search_probe_installed.store(installed,
        std::memory_order_release);
  }
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  if (probe_store) {
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
    if (g_store_system_nav_shape_eval.load(std::memory_order_acquire) == 1 &&
        g_store_system_nav_shape_arm_eval.load(std::memory_order_acquire) == 1) {
      g_store_system_nav_shape_post_eval.store(eval_store_visual(
          executor,
          "var p=globalThis.__kfcStoreSystemNavigationShapeProbeV1;"
          "if(!p)throw new Error('system-navigation-shape-missing');"
          "p.retryAfterBundle();",
          "kfc-store-system-navigation-shape-post.js"),
          std::memory_order_release);
      g_store_system_nav_shape_revision.fetch_add(1,
          std::memory_order_release);
    }
#endif
    // One Store-only capability check, after stock bundle execution. No fetch
    // wrapper, native bridge, response substitution, or Home script is involved.
    const bool success = eval(executor,
                              "globalThis.__kfcStoreEvalProbeV1=1;",
                              "kfc-store-eval-probe.js");
    g_store_eval_succeeded.store(success, std::memory_order_relaxed);
    g_store_post_fetch_check.store(eval(
        executor,
        "if (typeof globalThis.fetch !== 'function') "
        "throw new Error('kfc-fetch-unavailable');",
        "kfc-store-post-fetch-check.js"), std::memory_order_relaxed);
    g_store_post_promise_check.store(eval(
        executor,
        "if (typeof globalThis.Promise !== 'function') "
        "throw new Error('kfc-promise-unavailable');",
        "kfc-store-post-promise-check.js"), std::memory_order_relaxed);
    g_store_post_response_check.store(eval(
        executor,
        "if (typeof globalThis.Response !== 'function') "
        "throw new Error('kfc-response-unavailable');",
        "kfc-store-post-response-check.js"), std::memory_order_relaxed);
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
    if (g_store_bgs_arm_eval.load(std::memory_order_relaxed) == 1) {
      g_store_bgs_finish_bundle_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b)throw new Error('missing');b.finishBundle();",
          "kfc-store-bgs-finish.js"), std::memory_order_relaxed);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      if (g_store_install_observer_arm_eval.load(
              std::memory_order_acquire) == 1) {
        g_store_install_observer_status_eval.store(eval_store_visual(
            executor,
            "var o=globalThis.__kfcStoreInstallPressObserverV1;"
            "if(!o||typeof o.status!=='function'||"
            "typeof o.status().state!=='string')"
            "throw new Error('install-observer-status');",
            "kfc-store-install-observer-status-check.js"),
            std::memory_order_release);
        // This is a read-only immediate sample, not an authorization gate.
        // The ready marker can still arrive after the bundle returns.
        g_store_install_observer_ready_eval.store(eval_store_visual(
            executor,
            "var o=globalThis.__kfcStoreInstallPressObserverV1;"
            "var s=o&&o.status();"
            "if(!s||s.state!=='ready')"
            "throw new Error('install-observer-not-ready');",
            "kfc-store-install-observer-ready-check.js"),
            std::memory_order_release);
      }
#endif
      g_store_bgs_capture_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b||b.status().captures<1)throw new Error('zero');",
          "kfc-store-bgs-immediate-capture-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_calls_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b||b.status().bgsCalls<1)throw new Error('zero');",
          "kfc-store-bgs-immediate-call-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_shim_system_entry_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b||b.status().systemEntry!==1)throw new Error('zero');",
          "kfc-store-bgs-system-entry-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_shim_system_table_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b||b.status().systemTable!==1)throw new Error('zero');",
          "kfc-store-bgs-system-table-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_overlay_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsAdapterV1;"
          "if(!b||b.status().overlayApplied<1)throw new Error('zero');",
          "kfc-store-bgs-immediate-overlay-check.js"),
          std::memory_order_relaxed);
      if (g_store_catalog_arm_eval.load(std::memory_order_relaxed) == 1)
        g_store_catalog_synthetic_eval.store(eval_store_visual(
            executor,
            "var c=globalThis.__kfcStoreCatalogAdapterV1;"
            "if(!c||c.status().syntheticCalls<1)throw new Error('zero');",
            "kfc-store-catalog-immediate-synthetic-check.js"),
            std::memory_order_relaxed);
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
      if (g_store_full_install_eval.load(std::memory_order_relaxed) == 1) {
        g_store_full_active_eval.store(eval_store_visual(
            executor,
            "var f=globalThis.KfcFullOverlay;"
            "if(!f||!f.status().active)throw new Error('full-inactive');",
            "kfc-store-full-active-check.js"), std::memory_order_relaxed);
        g_store_detail_views_eval.store(eval_store_visual(
            executor,
            "var a=globalThis.__kfcStoreFetchAdapterV1;"
            "if(!a||!a.status().detailViewsEnabled)"
            "throw new Error('detail-views-inactive');",
            "kfc-store-detail-views-check.js"), std::memory_order_relaxed);
        if (g_store_navigation_arm_eval.load(std::memory_order_relaxed) == 1)
          g_store_navigation_ready_eval.store(eval_store_visual(
              executor,
              "var n=globalThis.__kfcStoreNavigationAdapterV1;"
              "if(!n||n.status().captures<1)throw new Error('nav-miss');",
              "kfc-store-navigation-capture-check.js"),
              std::memory_order_relaxed);
        if (g_store_image_arm_eval.load(std::memory_order_relaxed) == 1)
          g_store_image_ready_eval.store(eval_store_visual(
              executor,
              "var i=globalThis.__kfcStoreImageAdapterV1;"
              "if(!i||i.status().captures<1)throw new Error('image-miss');",
              "kfc-store-image-capture-check.js"),
              std::memory_order_relaxed);
        if (g_store_utility_arm_eval.load(std::memory_order_relaxed) == 1)
          g_store_utility_ready_eval.store(eval_store_visual(
              executor,
              "var u=globalThis.__kfcStoreUtilityAdapterV1;"
              "if(!u||u.status().captures<1)throw new Error('utility-miss');",
              "kfc-store-utility-capture-check.js"),
              std::memory_order_relaxed);
      }
#endif
    } else if (g_store_bgs_observer_eval.load(std::memory_order_relaxed) == 1) {
      g_store_bgs_capture_armed.store(true, std::memory_order_release);
      g_store_bgs_finish_eval.store(eval_store_visual(
          executor,
          "var b=globalThis.__kfcStoreBgsObserverV1;"
          "if(!b)throw new Error('missing');b.finish();"
          "var s=b.status();if(globalThis.console&&"
          "typeof globalThis.console.log==='function')"
          "globalThis.console.log('kfcb1|'+[s.state,s.entry,s.table,"
          "s.factory,s.restored].join('|'));",
          "kfc-store-bgs-observer-finish.js"), std::memory_order_relaxed);
      g_store_bgs_capture_armed.store(false, std::memory_order_release);
      g_store_bgs_entry_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().entry!==1)"
          "throw new Error('entry');", "kfc-store-bgs-entry-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_table_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().table!==1)"
          "throw new Error('table');", "kfc-store-bgs-table-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_factory_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().factory!==1)"
          "throw new Error('factory');", "kfc-store-bgs-factory-check.js"),
          std::memory_order_relaxed);
      g_store_bgs_system_entry_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().systemEntry!==1)"
          "throw new Error('system-entry');",
          "kfc-store-system-entry-check.js"), std::memory_order_relaxed);
      g_store_bgs_system_table_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().systemTable!==1)"
          "throw new Error('system-table');",
          "kfc-store-system-table-check.js"), std::memory_order_relaxed);
      g_store_bgs_system_factory_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().systemFactory!==1)"
          "throw new Error('system-factory');",
          "kfc-store-system-factory-check.js"), std::memory_order_relaxed);
      g_store_bgs_restored_eval.store(eval_store_visual(
          executor,
          "if(!globalThis.__kfcStoreBgsObserverV1||"
          "globalThis.__kfcStoreBgsObserverV1.status().restored!==1)"
          "throw new Error('restore');", "kfc-store-bgs-restore-check.js"),
          std::memory_order_relaxed);
    }
#endif
    if (visual_ready &&
        g_store_pre_install_code.load(std::memory_order_relaxed) != 1 &&
        g_store_post_fetch_check.load(std::memory_order_relaxed)) {
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
      const StoreVisualAttempt retry = apply_store_visual(
          executor, live_visual->stage_scripts, live_visual->install_script);
#else
      const StoreVisualAttempt retry = apply_store_visual(
          executor, g_store_stage_scripts, g_store_install_script);
#endif
      g_store_post_adapter_code.store(retry.adapter, std::memory_order_relaxed);
      g_store_post_stage_code.store(retry.stage, std::memory_order_relaxed);
      g_store_post_install_code.store(retry.install, std::memory_order_relaxed);
      g_store_post_stages_applied.store(retry.applied, std::memory_order_relaxed);
      if (retry.adapter == 1)
        g_store_adapter_eval.store(true, std::memory_order_relaxed);
      if (retry.install == 1)
        g_store_install_eval.store(true, std::memory_order_relaxed);
    }
    g_store_post_owns_fetch_check.store(eval(
        executor,
        "if(!globalThis.__kfcStoreVisualFetchV1||"
        "globalThis.fetch!==globalThis.__kfcStoreVisualFetchV1)"
        "throw new Error('kfc-store-fetch-owner-changed');",
        "kfc-store-post-fetch-owner.js"), std::memory_order_relaxed);
    g_store_post_timeout_available.store(eval(
        executor,
        "if(typeof globalThis.setTimeout!=='function')throw new Error('missing');",
        "kfc-store-post-timeout-check.js"), std::memory_order_relaxed);
    g_store_post_console_available.store(eval(
        executor,
        "if(!globalThis.console||typeof globalThis.console.log!=='function')"
        "throw new Error('missing');",
        "kfc-store-post-console-check.js"), std::memory_order_relaxed);
    g_store_pre_canary_fetch_calls.store(eval(
        executor,
        "var a=globalThis.__kfcStoreFetchAdapterV1;"
        "if(!a||a.status().fetchCalls<=0)throw new Error('zero');",
        "kfc-store-fetch-count-check.js"), std::memory_order_relaxed);
    g_store_pre_canary_ems_requests.store(eval(
        executor,
        "var a=globalThis.__kfcStoreFetchAdapterV1;"
        "if(!a||a.status().emsRequests<=0)throw new Error('zero');",
        "kfc-store-ems-count-check.js"), std::memory_order_relaxed);
    g_store_pre_canary_synthetic_ems.store(eval(
        executor,
        "var a=globalThis.__kfcStoreFetchAdapterV1;"
        "if(!a||a.status().syntheticEmsReplies<=0)throw new Error('zero');",
        "kfc-store-synthetic-count-check.js"), std::memory_order_relaxed);
    if (g_store_status_bridge_available.load(std::memory_order_acquire)) {
      const uint64_t started = monotonic_ms();
      if (started) {
        g_store_status_started_ms.store(started, std::memory_order_release);
        g_store_status_capture_armed.store(true, std::memory_order_release);
      }
    }
    if (visual_ready &&
        g_store_post_owns_fetch_check.load(std::memory_order_relaxed)) {
      g_store_canary_eval_code.store(eval_store_visual(
          executor, kStoreCanaryScript, "kfc-store-synthetic-canary.js"),
          std::memory_order_relaxed);
    }
    if (g_store_status_bridge_available.load(std::memory_order_acquire)) {
      if (g_store_status_started_ms.load(std::memory_order_acquire)) {
        const bool scheduled = eval(executor, kStoreStatusTimerScript,
                                    "kfc-store-status-timer.js");
        g_store_status_timer_eval.store(scheduled, std::memory_order_release);
      }
    }
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    // Store's detail and utility views are committed asynchronously. The
    // fixed worker probe below records readiness after that commit, rather
    // than trusting this immediate post-RunScript snapshot.
    if (g_store_full_install_eval.load(std::memory_order_relaxed) == 1)
      g_store_search_probe_eligible_revision.store(
          g_store_search_executor_revision.load(std::memory_order_acquire),
          std::memory_order_release);
#endif
    g_store_executor_ready.store(true, std::memory_order_release);
  }
#endif
}

void kfchen_run_next_adapter(MonoObject *executor, MonoObject *bundle) {
  homebrew_tab::KFCHenRunAroundScope::call_next(executor, bundle);
}

void kfchen_console_next_adapter(MonoString *message, int level, void *error,
                                 void *userarg) {
  homebrew_tab::KFCHenConsoleAroundScope::call_next(message, level, error,
                                                    userarg);
}

void kfchen_run_around(void *, void *executor, void *bundle,
                       KFCHenRunNextV1 next, void *next_context) {
  homebrew_tab::kfchen_broker_run_when_ready(
      g_kfchen_client_ready.load(std::memory_order_acquire), executor, bundle,
      next, next_context, [&] {
        homebrew_tab::KFCHenRunAroundScope scope(next, next_context);
        run_script_hook(static_cast<MonoObject *>(executor),
                        static_cast<MonoObject *>(bundle));
      });
}

int kfchen_console_around(void *, void *message, int level, void *error,
                          void *userarg, KFCHenConsoleNextV2 next,
                          void *next_context) {
  return homebrew_tab::kfchen_broker_console_when_ready(
      g_kfchen_client_ready.load(std::memory_order_acquire), message, level,
      error, userarg, next, next_context, [&] {
        homebrew_tab::KFCHenConsoleAroundScope scope(next, next_context);
        console_log_hook(static_cast<MonoString *>(message), level, error,
                         userarg);
        return scope.next_called() ? 0 : 1;
      });
}

#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
void kfchen_update_after(void *, void *application) {
  // KFCHen has already called the real PUI.Update on this UI thread.
  homebrew_tab::kfchen_broker_update_when_ready(
      g_kfchen_client_ready.load(std::memory_order_acquire), [&] {
        store_ui_update_probe_after_original(
            static_cast<MonoObject *>(application));
      });
}

bool kfchen_broker_target_matches(pid_t pid, uint64_t method,
                                   uint64_t detour) {
  uint8_t code[16]{};
  const int protection = kernel_get_vmem_protection(pid, detour, 1);
  return method && detour &&
      onion_proc_copyout(pid, method, code, sizeof(code)) == 0 &&
      homebrew_tab::kfchen_jump_points_to(code, sizeof(code), detour) &&
      protection >= 0 && (protection & PROT_EXEC) != 0;
}

bool kfchen_broker_function_is_executable(pid_t pid, uint64_t address) {
  const int protection = kernel_get_vmem_protection(pid, address, 1);
  return address && protection >= 0 && (protection & PROT_EXEC) != 0;
}

bool connect_kfchen_broker(pid_t pid, uint64_t run_method) {
  // An absent rendezvous leaves the proven standalone detour path unchanged.
  const int fd = open(KFCHEN_HOOK_BROKER_PATH, O_RDWR);
  if (fd < 0) return false;
  struct stat file{};
  const bool file_ok = fstat(fd, &file) == 0 && S_ISREG(file.st_mode) &&
      file.st_size == KFCHEN_HOOK_BROKER_PAGE_SIZE;
  void *mapped = file_ok ? mmap(nullptr, KFCHEN_HOOK_BROKER_PAGE_SIZE,
                                PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)
                         : MAP_FAILED;
  close(fd);
  if (mapped == MAP_FAILED) return false;
  auto *broker = static_cast<KFCHenHookBrokerV1 *>(mapped);
  bool registered = false;
  uint64_t token = 0;
  uint64_t generation = 0;
  uint64_t update_method = 0;
  uint64_t console_method_address = 0;
  {
    homebrew_tab::KFCHenBrokerLease lease(
        broker, __atomic_load_n(&broker->generation, __ATOMIC_ACQUIRE));
    if (lease.held()) {
      if (g_kfchen_run_method)
        g_store_ui_update_probe.reset_for_new_hook_owner();
      update_method = resolve_store_ui_update_probe_target();
      MonoMethod *console_method = g_mono.method(g_executor, "ConsoleLog", 4);
      if (console_method_shape(console_method))
        console_method_address = g_mono.compile(console_method);
      const bool shape = homebrew_tab::kfchen_broker_shape(
          *broker, static_cast<uint64_t>(pid), run_method, update_method,
          console_method_address);
      if (shape) {
        const uint64_t heartbeat = __atomic_load_n(&broker->heartbeat,
                                                    __ATOMIC_ACQUIRE);
        bool live = false;
        for (unsigned i = 0; i < 6 && !live; ++i) {
          usleep(50000);
          live = homebrew_tab::kfchen_heartbeat_advanced(heartbeat,
              __atomic_load_n(&broker->heartbeat, __ATOMIC_ACQUIRE));
        }
        const uint64_t register_address =
            reinterpret_cast<uint64_t>(broker->register_hooks);
        const uint64_t unregister_address =
            reinterpret_cast<uint64_t>(broker->unregister_hooks);
        if (live &&
            kfchen_broker_target_matches(pid, run_method,
                                         broker->run_script_detour) &&
            kfchen_broker_target_matches(pid, update_method,
                                         broker->application_update_detour) &&
            kfchen_broker_target_matches(pid, console_method_address,
                                         broker->console_log_detour) &&
            kfchen_broker_function_is_executable(pid, register_address) &&
            kfchen_broker_function_is_executable(pid, unregister_address)) {
          g_script_original = &kfchen_run_next_adapter;
          KFCHenHookSubscriptionV1 hooks{};
          hooks.abi_version = KFCHEN_HOOK_BROKER_ABI;
          hooks.struct_size = sizeof(hooks);
          hooks.around_run_script = &kfchen_run_around;
          hooks.after_application_update = &kfchen_update_after;
          hooks.around_console_log = &kfchen_console_around;
          registered = broker->register_hooks(&hooks, &token) == 0 &&
              token != 0;
          generation = broker->generation;
        }
      }
    }
  }
  if (!registered) {
    munmap(mapped, KFCHEN_HOOK_BROKER_PAGE_SIZE);
    return false;
  }
  g_kfchen_broker = {broker, generation, token, run_method, update_method,
                     console_method_address};
  g_kfchen_run_method = run_method;
  g_console_original = &kfchen_console_next_adapter;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  g_store_status_bridge_available.store(true, std::memory_order_release);
#endif
  g_kfchen_broker_connected.store(true, std::memory_order_release);
  if (g_kfchen_client_startup_complete.load(std::memory_order_acquire)) {
    mark_store_ui_update_probe_armed();
    g_kfchen_client_ready.store(true, std::memory_order_release);
  }
  LOG_INFO("KFCHen hook broker connected: generation=%llu",
           static_cast<unsigned long long>(generation));
  return true;
}

void poll_kfchen_broker(pid_t pid) {
  auto *page = g_kfchen_broker.page;
  if (!page) {
    if (g_kfchen_run_method)
      (void)connect_kfchen_broker(pid, g_kfchen_run_method);
    return;
  }
  const uint64_t state = __atomic_load_n(&page->lease_state, __ATOMIC_ACQUIRE);
  const bool same_generation = homebrew_tab::kfchen_broker_same_generation(
      *page, static_cast<uint64_t>(pid), g_kfchen_broker.generation,
      g_kfchen_broker.run_method, g_kfchen_broker.update_method,
      g_kfchen_broker.console_method);
  if (!homebrew_tab::kfchen_broker_detach_ready(state, same_generation))
    return;
  g_kfchen_client_ready.store(false, std::memory_order_release);
  g_kfchen_broker_connected.store(false, std::memory_order_release);
  g_console_original = nullptr;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  g_store_status_bridge_available.store(false, std::memory_order_release);
#endif
  g_store_ui_update_probe.set_hook_status(
      homebrew_tab::StoreUiUpdateHookStatus::target_unsafe);
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  g_store_ui_scene_foreground.invalidate();
  g_store_ui_install_latch_status.store(0, std::memory_order_release);
#endif
  munmap(page, KFCHEN_HOOK_BROKER_PAGE_SIZE);
  g_kfchen_broker = {};
  (void)connect_kfchen_broker(pid, g_kfchen_run_method);
}
#endif

#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
std::string config_script(const std::vector<std::string> &ids) {
  std::string out = "globalThis.__homebrewTabConfig={ids:[";
  for (size_t i = 0; i < ids.size(); ++i) {
    if (i) out += ',';
    out += '"';
    out += ids[i]; // Catalog admits only strict ASCII title IDs.
    out += '"';
  }
  out += "]};";
  return out;
}
#endif

bool write_probe_report(const std::string &report) {
  if (report.empty() || report.size() > 32 * 1024 || !state_dir()) return false;
  char tmp[] = "/user/data/HomebrewTabRuntime/query-probe.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < report.size()) {
    const ssize_t n = write(fd, report.data() + done, report.size() - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kProbeReport) == 0;
  if (!ok) unlink(tmp);
  return ok;
}

#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
bool write_ten20_experience_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr const char *keys[55] = {
      "phase", "loader", "original_log_valid",
      "second_entry_seen", "cached_targets", "client_factory",
      "client_profile_wrapped", "client_profile_calls", "client_profile_resolved",
      "client_profile_rejected", "client_experience_wrapped", "client_experience_calls",
      "client_experience_resolved", "client_experience_rejected", "client_raw_truthy",
      "client_raw_id", "client_raw_nav_tree", "client_raw_views",
      "client_raw_tabs", "delivery_factory", "delivery_profile_wrapped",
      "delivery_profile_calls", "delivery_profile_resolved", "delivery_profile_rejected",
      "delivery_experience_wrapped", "delivery_experience_calls", "delivery_experience_resolved",
      "delivery_experience_rejected", "delivery_raw_truthy", "delivery_raw_nav_tree",
      "delivery_raw_views", "delivery_raw_tabs", "experience_factory",
      "fetch_wrapped", "fetch_calls", "fetch_resolved",
      "fetch_rejected", "fetch_result_truthy", "fetch_result_object",
      "fetch_menu_items_array", "fetch_menu_items_count", "fetch_prefetched_true",
      "transform_wrapped", "transform_calls", "transform_resolved",
      "transform_rejected", "transform_result_truthy", "transform_menu_items_array",
      "transform_menu_items_count", "store_component_factory", "store_component_wrapped",
      "store_component_calls", "store_connected_yes", "store_signed_in_yes",
      "observation_errors"};
  char report[2048]{};
  int used = std::snprintf(report, sizeof(report),
                           "pid=%d\ngeneration=%llu\neval=%u\n"
                           "messages=%u\ninstall_enabled=0\n",
                           getpid(),
                           static_cast<unsigned long long>(g_probe_generation),
                           g_ten20_experience_eval.load(std::memory_order_acquire),
                           g_ten20_experience_revision.load(std::memory_order_acquire));
  if (used <= 0 || used >= static_cast<int>(sizeof(report))) return false;
  for (unsigned i = 0; i < 55; ++i) {
    const int count = std::snprintf(
        report + used, sizeof(report) - static_cast<std::size_t>(used),
        "%s=%u\n", keys[i],
        g_ten20_experience_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  char tmp[] = "/user/data/KfcStoreProbe/ten20-experience.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(used)) {
    const ssize_t count = write(fd, report + done,
                                static_cast<std::size_t>(used) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, "/user/data/KfcStoreProbe/ten20-experience.txt") == 0;
  if (!ok) unlink(tmp);
  return ok;
}
#endif
#if ((defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)) && \
    (!defined(HBT_STORE_TEN20_NATIVE_SEED) || !HBT_STORE_TEN20_NATIVE_SEED)
bool write_ten20_visual_smoke_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr const char *keys[14] = {
      "phase", "original_log_valid", "entry_seen", "exact_module_match",
      "experience_factory_seen", "fetch_export_wrapped", "fetch_calls",
      "synthetic_returns", "model_tabs", "store_component_factory_seen",
      "store_component_calls", "store_feature_yes", "store_feature_no",
      "errors"};
  char report[1024]{};
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
  std::string bundle_digest;
  {
    std::lock_guard<std::mutex> lock(g_ten20_dynamic_bundle_digest_mutex);
    bundle_digest = g_ten20_dynamic_bundle_digest;
  }
  const unsigned bundle_match =
      g_ten20_dynamic_bundle_match.load(std::memory_order_acquire);
  const char *bundle_identity = bundle_match == 0
      ? "unobserved"
      : homebrew_tab::ten20_visual_bundle_identity_label(
            static_cast<homebrew_tab::Ten20VisualBundleGate>(bundle_match));
#endif
  int used = std::snprintf(report, sizeof(report),
                           "pid=%d\ngeneration=%llu\neval=%u\n"
                           "model_eval=%u\nhook_eval=%u\n"
                            "messages=%u\nconsole_bridge_installed=%u\n"
                            "install_enabled=0\n"
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
                            "focus_detail_enabled=1\n"
#else
                            "focus_detail_enabled=0\n"
#endif
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
                           "mode=dynamic\nbundle_match=%u\n"
                           "bundle_identity=%s\n"
                           "catalog_ready=%u\nstages_expected=%u\n"
                           "stages_applied=%u\nstage_eval=%u\n"
                           "outcome=%u\nbundle_sha256=%s\n"
#else
                           "mode=static\n"
#endif
                           ,
                           getpid(),
                           static_cast<unsigned long long>(g_probe_generation),
                           g_ten20_smoke_eval.load(std::memory_order_acquire),
                           g_ten20_smoke_model_eval.load(std::memory_order_acquire),
                           g_ten20_smoke_hook_eval.load(std::memory_order_acquire),
                            g_ten20_smoke_revision.load(std::memory_order_acquire),
                            g_console_original ? 1u : 0u
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE
                           , bundle_match, bundle_identity,
                           g_ten20_dynamic_catalog_ready.load(std::memory_order_acquire),
                           g_ten20_dynamic_stages_expected.load(std::memory_order_acquire),
                           g_ten20_dynamic_stages_applied.load(std::memory_order_acquire),
                           g_ten20_dynamic_stage_eval.load(std::memory_order_acquire),
                           g_ten20_dynamic_outcome.load(std::memory_order_acquire),
                           bundle_digest.empty() ? "unavailable" :
                               bundle_digest.c_str()
#endif
                           );
  if (used <= 0 || used >= static_cast<int>(sizeof(report))) return false;
  for (unsigned i = 0; i < 14; ++i) {
    const int count = std::snprintf(
        report + used, sizeof(report) - static_cast<std::size_t>(used),
        "%s=%u\n", keys[i],
        g_ten20_smoke_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#if defined(HBT_STORE_TEN20_FOCUS_DETAIL) && HBT_STORE_TEN20_FOCUS_DETAIL
  static constexpr const char *route_keys[9] = {
      "route_armed", "route_clients", "route_active_client",
      "route_hits", "route_landing_hits", "route_detail_hits",
      "route_delegated", "route_errors", "route_failure_stage"};
  for (unsigned i = 0; i < 9; ++i) {
    const int count = std::snprintf(
        report + used, sizeof(report) - static_cast<std::size_t>(used),
        "%s=%u\n", route_keys[i],
        g_ten20_route_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#endif
  char tmp[] = "/user/data/KfcStoreProbe/ten20-visual-smoke.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(used)) {
    const ssize_t count = write(fd, report + done,
                                static_cast<std::size_t>(used) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp,
                      "/user/data/KfcStoreProbe/ten20-visual-smoke.txt") == 0;
  if (!ok) unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
bool write_ten20_native_seed_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr const char *keys[21] = {
      "phase", "entry_seen", "module_shape_ok", "owner_module_seen",
      "client_assigned_at_fetch", "delivery_armed", "arm_failure_stage",
      "profile_hits", "experience_hits", "delegated_calls",
      "profile_factory_calls", "experience_factory_calls",
      "native_cache_ready", "fetch_experience_calls", "transformed_scene_ok",
      "fetch_experience_errors", "landing_fetch_calls", "landing_fetch_ok",
      "landing_fetch_errors", "errors", "diagnostic_age_supplied"};
  static constexpr const char *cached_route_keys[
      homebrew_tab::kNativeCachedRouteStatusFields] = {
      "cached_route_configured", "cached_route_attached",
      "cached_route_cache_ready", "cached_route_known_calls",
      "cached_route_returns", "cached_route_delegated",
      "cached_route_misses", "cached_route_search_registered",
      "cached_route_product_attached", "cached_route_product_calls",
      "cached_route_product_redirects", "cached_route_product_misses"};
  static constexpr const char *category_keys[
      homebrew_tab::kNativeCategoryStatusFields] = {
      "stock_category_armed", "stock_category_hits",
      "stock_category_delegated", "stock_category_rejected"};
  static constexpr const char *cart_keys[
      homebrew_tab::kNativeCartStatusFields] = {
      "stock_cart_attached", "stock_cart_cache_ready",
      "stock_cart_presses", "stock_cart_routed",
      "stock_cart_delegated", "stock_cart_rejected"};
  static constexpr const char *stock_catalog_keys[
      homebrew_tab::kNativeStockCatalogStatusFields] = {
      "stock_catalog_version", "stock_catalog_attached",
      "stock_catalog_hits", "stock_catalog_delegated",
      "stock_catalog_rejected", "stock_catalog_errors"};
  static constexpr const char *native_account_stage_keys[
      homebrew_tab::kNativeAccountStageStatusFields] = {
      "native_account_stage_version", "native_account_stage",
      "native_account_attach_fail", "native_account_cache_fail",
      "native_account_poll_attempts", "native_account_poll_errors"};
  static constexpr const char *native_select_detail_keys[
      homebrew_tab::kNativeDiagnosticDetailStatusFields] = {
      "native_select_detail_version", "native_select_calls",
      "native_select_receiver_match", "native_select_product_type",
      "native_select_mapped_id", "native_select_cache_ready",
      "native_select_redirected", "native_select_foreign_link"};
  static constexpr const char *native_account_detail_keys[
      homebrew_tab::kNativeDiagnosticDetailStatusFields] = {
      "native_account_detail_version", "native_account_status_accepted",
      "native_account_status_rejected", "native_account_status_state",
      "native_detail_refresh_stage", "native_detail_refresh_failure",
      "native_detail_cache_commits", "native_detail_refresh_rejects"};
  static constexpr const char *native_install_detail_keys[
      homebrew_tab::kNativeDiagnosticDetailStatusFields] = {
      "native_install_detail_version", "native_install_status_accepted",
      "native_install_status_rejected", "native_install_status_state",
      "native_install_cache_failures", "native_install_stock_prepared",
      "native_install_replace_attempts", "native_install_replace_success"};
  static constexpr const char *native_install_poll_keys[
      homebrew_tab::kNativeDiagnosticDetailStatusFields] = {
      "native_install_poll_version", "native_install_poll_attempts",
      "native_install_poll_http_ok", "native_install_poll_accepted",
      "native_install_poll_rejected", "native_install_poll_failures",
      "native_install_poll_skip", "native_install_poll_nonce_ready"};
  static constexpr const char *native_install_press_keys[
      homebrew_tab::kNativeDiagnosticDetailStatusFields] = {
      "native_install_press_version", "native_install_press_calls",
      "native_install_press_candidates", "native_install_press_exact",
      "native_install_press_rejected", "native_install_press_reason",
      "native_install_press_emitted", "native_install_press_pending"};
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
  static constexpr const char *native_detail_wait_keys[
      homebrew_tab::kNativeDetailWaitStatusFields] = {
      "native_detail_wait_version", "native_detail_wait_started",
      "native_detail_wait_resolved", "native_detail_wait_timeout",
      "native_detail_wait_aborted", "native_detail_wait_account_state"};
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
  static constexpr const char *native_lifecycle_trace_keys[
      homebrew_tab::kNativeLifecycleTraceFields] = {
      "trace_version", "trace_poll_enter", "trace_poll_done",
      "trace_apply_enter", "trace_apply_done",
      "trace_stock_enter", "trace_stock_done",
      "trace_detail_getview_enter", "trace_detail_getview_return",
      "trace_route_seen", "trace_route_class", "trace_last_stage"};
#endif
  static constexpr const char *capability_keys[
      homebrew_tab::kNativeCapabilityStatusFields] = {
      "capability_state", "loader_entry_id", "loader_module_count",
      "cached_module_count", "owner_candidate_count", "owner_module_id",
      "client_candidate_count", "client_module_id",
      "delivery_candidate_count", "delivery_module_id",
      "facade_candidate_count", "facade_module_id",
      "legacy_candidate_count", "legacy_module_id",
      "capability_flags", "capability_errors"};
  std::string bundle_digest;
  {
    std::lock_guard<std::mutex> lock(g_ten20_dynamic_bundle_digest_mutex);
    bundle_digest = g_ten20_dynamic_bundle_digest;
  }
  std::string firmware_version = "unknown";
  char firmware_code[9] = "unknown";
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
  StoreSystemSwVersion sw{};
  [[maybe_unused]] bool worker_scene_walk_allowed = false;
  if (sceKernelGetProsperoSystemSwVersion(&sw) == 0) {
    worker_scene_walk_allowed =
        homebrew_tab::allow_worker_managed_store_scene_walk(sw.version);
    (void)std::snprintf(firmware_code, sizeof(firmware_code), "%08x",
                        sw.version);
    std::size_t length = 0;
    bool valid = true;
    while (length < sizeof(sw.version_str) && sw.version_str[length]) {
      const char ch = sw.version_str[length];
      if (!((ch >= '0' && ch <= '9') || ch == '.')) valid = false;
      ++length;
    }
    if (valid && length > 0 && length < sizeof(sw.version_str) &&
        length <= 15)
      firmware_version.assign(sw.version_str, length);
  }
#else
  [[maybe_unused]] const bool worker_scene_walk_allowed = true;
#endif
  const unsigned bundle_match = g_ten20_dynamic_bundle_match.load(
      std::memory_order_acquire);
  const char *mapping_identity = bundle_match == 1 ? "active_hbc_exact" :
      bundle_match == 3 ? "interface_shape_unverified" :
      bundle_match == 2 ? "denied" : "unobserved";
  const unsigned mapping_match = g_ten20_native_seed_values[2].load(
      std::memory_order_acquire);
#if defined(HBT_STORE_GENERIC_NATIVE_CANDIDATE) && HBT_STORE_GENERIC_NATIVE_CANDIDATE
  constexpr const char *mapping_source =
      "runtime_relation_guarded_generic_native_candidate";
#elif defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  constexpr const char *mapping_source =
      "runtime_core_guarded_1360_catalog_candidate";
#else
  constexpr const char *mapping_source = "compiled_10_20";
#endif
  unsigned login_enabled = 0;
  unsigned search_enabled = 0;
  unsigned install_enabled = 0;
  unsigned focusable_cards = 0;
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
  login_enabled = g_store_login_observer_arm_eval.load(
      std::memory_order_acquire) == 1 ? 1u : 0u;
  search_enabled = g_store_search_observer_arm_eval.load(
      std::memory_order_acquire) == 1 ? 1u : 0u;
#endif
  focusable_cards = g_ten20_smoke_hook_eval.load(
      std::memory_order_acquire) == 1 ? 1u : 0u;
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  install_enabled = g_store_install_ui_epoch.load(
      std::memory_order_acquire) ? 1u : 0u;
#endif
#endif
  char report[8192]{};
  int used = std::snprintf(report, sizeof(report),
      "pid=%d\ngeneration=%llu\nmode=native_seed\n"
      "model_eval=%u\nhook_eval=%u\n"
      "capability_eval=%u\ncapability_messages=%u\n"
      "firmware_version=%s\nfirmware_code=%s\n"
      "mapping_source=%s\nmapping_match=%u\n"
      "mapping_identity=%s\n"
      "bundle_match=%u\nbundle_sha256=%s\n"
      "catalog_ready=%u\nstages_expected=%u\nstages_applied=%u\n"
      "stage_eval=%u\nmessages=%u\n"
      "profile_kind=synthetic_adult_en_us\n"
      "install_enabled=%u\nlogin_enabled=%u\nsearch_enabled=%u\n"
      "direct_install_enabled=%u\nfocusable_cards=%u\n"
      "queue_prime_policy=listener_only\n"
      "queue_prime_eval=%u\nqueue_prime_ready=%u\n"
      "queue_prime_revision=%u\nqueue_worker_revision=%u\n"
      "queue_prime_account_epoch=%u\naccount_epoch=%u\n"
      "executor_identity_status=%u\nexecutor_ordinal=%u\n"
      "executor_previous_ordinal=%u\nexecutor_same_previous=%u\n"
      "executor_distinct_seen=%u\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_ten20_smoke_model_eval.load(std::memory_order_acquire),
      g_ten20_smoke_hook_eval.load(std::memory_order_acquire),
      g_native_capability_eval.load(std::memory_order_acquire),
      g_native_capability_revision.load(std::memory_order_acquire),
      firmware_version.c_str(), firmware_code, mapping_source, mapping_match,
      mapping_identity, bundle_match,
      bundle_digest.empty() ? "unavailable" : bundle_digest.c_str(),
      g_ten20_dynamic_catalog_ready.load(std::memory_order_acquire),
      g_ten20_dynamic_stages_expected.load(std::memory_order_acquire),
      g_ten20_dynamic_stages_applied.load(std::memory_order_acquire),
      g_ten20_dynamic_stage_eval.load(std::memory_order_acquire),
      g_ten20_native_seed_revision.load(std::memory_order_acquire),
      install_enabled, login_enabled, search_enabled,
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      worker_scene_walk_allowed ? 1u : 0u,
#else
      0u,
#endif
      focusable_cards,
      g_native_queue_prime_eval.load(std::memory_order_acquire),
      g_native_queue_prime_ready.load(std::memory_order_acquire),
      g_native_queue_prime_revision.load(std::memory_order_acquire),
      g_store_queue_revision.load(std::memory_order_acquire),
      g_native_queue_prime_epoch.load(std::memory_order_acquire),
      g_store_account_epoch.load(std::memory_order_acquire),
      g_native_executor_identity_status.load(std::memory_order_acquire),
      g_native_executor_current_ordinal.load(std::memory_order_acquire),
      g_native_executor_previous_ordinal.load(std::memory_order_acquire),
      g_native_executor_same_previous.load(std::memory_order_acquire),
      g_native_executor_distinct_seen.load(std::memory_order_acquire));
  if (used <= 0 || used >= static_cast<int>(sizeof(report))) return false;
  for (unsigned i = 0; i < 21; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n", keys[i],
        g_ten20_native_seed_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  static constexpr const char *search_flow_keys[9] = {
      "search_attach_state", "search_attach_reason",
      "search_submit_state", "search_submit_reason",
      "search_navigation_mode", "search_navigation_reason",
      "search_presses", "search_results", "search_errors"};
  for (unsigned i = 0; i < 9; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "%s=%u\n", search_flow_keys[i],
        g_native_search_flow_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeCachedRouteStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        cached_route_keys[i],
        g_native_cached_route_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeCategoryStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        category_keys[i],
        g_native_category_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeCartStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        cart_keys[i],
        g_native_cart_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeStockCatalogStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        stock_catalog_keys[i],
        g_native_stock_catalog_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeAccountStageStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_account_stage_keys[i],
        g_native_account_stage_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiagnosticDetailStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_select_detail_keys[i],
        g_native_select_detail_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiagnosticDetailStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_account_detail_keys[i],
        g_native_account_detail_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiagnosticDetailStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_install_detail_keys[i],
        g_native_install_detail_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiagnosticDetailStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_install_poll_keys[i],
        g_native_install_poll_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiagnosticDetailStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_install_press_keys[i],
        g_native_install_press_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDetailWaitStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_detail_wait_keys[i],
        g_native_detail_wait_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeLifecycleTraceFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%u\n",
        native_lifecycle_trace_keys[i],
        g_native_lifecycle_trace_values[i].load(std::memory_order_acquire));
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#endif
  const bool observed = g_native_capability_revision.load(
      std::memory_order_acquire) != 0;
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeCapabilityStatusFields; ++i) {
    const std::uint32_t value = observed ?
        g_native_capability_values[i].load(std::memory_order_acquire) :
        homebrew_tab::kNativeCapabilityUnknown;
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used), "%s=%s\n",
        capability_keys[i], value == homebrew_tab::kNativeCapabilityUnknown ?
            "unknown" : std::to_string(value).c_str());
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  const bool discovery_observed = g_native_discovery_revision.load(
      std::memory_order_acquire) != 0;
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeDiscoveryStatusFields; ++i) {
    const std::uint32_t value = discovery_observed ?
        g_native_discovery_values[i].load(std::memory_order_acquire) :
        homebrew_tab::kNativeDiscoveryUnknown;
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "discovery_%s=%s\n", homebrew_tab::kNativeDiscoveryFieldNames[i],
        value == homebrew_tab::kNativeDiscoveryUnknown ? "unknown" :
        std::to_string(value).c_str());
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  const bool relation_observed = g_native_relation_revision.load(
      std::memory_order_acquire) != 0;
  for (std::size_t i = 0; i <
       homebrew_tab::kNativeRelationStatusFields; ++i) {
    const std::uint32_t value = relation_observed ?
        g_native_relation_values[i].load(std::memory_order_acquire) :
        homebrew_tab::kNativeRelationUnknown;
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "relation_%s=%s\n", homebrew_tab::kNativeRelationFieldNames[i],
        value == homebrew_tab::kNativeRelationUnknown ? "unknown" :
        std::to_string(value).c_str());
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  static constexpr const char *dynamic_keys[
      homebrew_tab::kNativeDynamicActionStatusFields] = {
      "candidate", "categories", "search", "account", "cart",
      "refresh", "install", "optional_ready"};
  const bool dynamic_status_observed =
      g_native_dynamic_action_revision.load(std::memory_order_acquire) != 0;
  for (std::size_t i = 0;
       i < homebrew_tab::kNativeDynamicActionStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "dynamic_%s=%s\n", dynamic_keys[i],
        dynamic_status_observed ?
            std::to_string(g_native_dynamic_action_values[i].load(
                std::memory_order_acquire)).c_str() : "unknown");
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  static constexpr const char *dynamic_catalog_keys[
      homebrew_tab::kNativeDynamicCatalogStatusFields] = {
      "state", "reason", "mode"};
  const bool dynamic_catalog_observed =
      g_native_dynamic_catalog_revision.load(std::memory_order_acquire) != 0;
  for (std::size_t i = 0;
       i < homebrew_tab::kNativeDynamicCatalogStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "dynamic_catalog_%s=%s\n", dynamic_catalog_keys[i],
        dynamic_catalog_observed ?
            std::to_string(g_native_dynamic_catalog_values[i].load(
                std::memory_order_acquire)).c_str() : "unknown");
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  static constexpr const char *dynamic_request_keys[
      homebrew_tab::kNativeDynamicRequestStatusFields] = {
      "state", "reason", "request_candidates", "request_module",
      "catalog_candidates", "catalog_module"};
  const bool dynamic_request_observed =
      g_native_dynamic_request_revision.load(std::memory_order_acquire) != 0;
  for (std::size_t i = 0;
       i < homebrew_tab::kNativeDynamicRequestStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "dynamic_request_%s=%s\n", dynamic_request_keys[i],
        dynamic_request_observed ?
            std::to_string(g_native_dynamic_request_values[i].load(
                std::memory_order_acquire)).c_str() : "unknown");
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  static constexpr const char *dynamic_optional_role_keys[
      homebrew_tab::kNativeDynamicOptionalRoleStatusFields] = {
      "stage", "reason", "utility_count", "navigation_count",
      "route_count", "factory_count", "cart_count", "factory_module"};
  const bool dynamic_optional_roles_observed =
      g_native_dynamic_optional_role_revision.load(
          std::memory_order_acquire) != 0;
  for (std::size_t i = 0;
       i < homebrew_tab::kNativeDynamicOptionalRoleStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "dynamic_optional_%s=%s\n", dynamic_optional_role_keys[i],
        dynamic_optional_roles_observed ?
            std::to_string(g_native_dynamic_optional_role_values[i].load(
                std::memory_order_acquire)).c_str() : "unknown");
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
  static constexpr const char *dynamic_late_factory_keys[
      homebrew_tab::kNativeDynamicLateFactoryStatusFields] = {
      "installed", "observed", "notified", "rejected", "errors",
      "active"};
  const bool dynamic_late_factory_observed =
      g_native_dynamic_late_factory_revision.load(
          std::memory_order_acquire) != 0;
  for (std::size_t i = 0;
       i < homebrew_tab::kNativeDynamicLateFactoryStatusFields; ++i) {
    const int count = std::snprintf(report + used,
        sizeof(report) - static_cast<std::size_t>(used),
        "dynamic_late_factory_%s=%s\n", dynamic_late_factory_keys[i],
        dynamic_late_factory_observed ?
            std::to_string(g_native_dynamic_late_factory_values[i].load(
                std::memory_order_acquire)).c_str() : "unknown");
    if (count <= 0 || count >= static_cast<int>(sizeof(report) - used))
      return false;
    used += count;
  }
#endif
  const unsigned state = observed ?
      g_native_capability_values[0].load(std::memory_order_acquire) : 0;
  const char *reason = !observed ? "loader_not_observed" :
      state == 1 ? "cached_capabilities_incomplete" :
      state == 2 && !mapping_match ?
          "native_client_observed_mapping_unsupported" :
      state == 2 ? "native_relationship_observed_actions_unverified" :
      state == 3 ? "legacy_bgs_path_observed" :
      state == 4 ? "ambiguous_capabilities" :
      state == 5 ? "capability_scan_failed" : "loader_shape_unknown";
  const char *mapping_status = !observed ? "unobserved" :
      mapping_match && (bundle_match == 1 || bundle_match == 3) ?
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
          "runtime_core_match" :
#else
          "known_family_match" :
#endif
      state == 2 || state == 4 || bundle_match == 2 ?
          "unsupported_mapping" : "unresolved";
  const int extra = std::snprintf(report + used,
      sizeof(report) - static_cast<std::size_t>(used),
      "mapping_status=%s\ncompatibility_reason=%s\n"
      "optional_bundle_capture=%s\n",
      mapping_status, reason,
#if defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT
      "installed_candidates_on_unsupported");
#else
      "disabled");
#endif
  if (extra <= 0 || extra >= static_cast<int>(sizeof(report) - used))
    return false;
  used += extra;
  char tmp[] = "/user/data/KfcStoreProbe/ten20-native-seed.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(used)) {
    const ssize_t count = write(fd, report + done,
                                static_cast<std::size_t>(used) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp,
      "/user/data/KfcStoreProbe/ten20-native-seed.txt") == 0;
  if (!ok) unlink(tmp);
  return ok;
}
#endif
bool write_store_executor_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir {};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode))
    return false;

  char report[768];
  int length = std::snprintf(
      report, sizeof(report),
      "pid=%d\ngeneration=%llu\nexecutor=%s\nrun_script_seen=1\n"
      "run_arg=%s\nrun_arg_byte_array=%d\n"
      "eval_script_method_resolved=1\neval_script_invoked=1\n"
      "eval_script_result=%s\npre_fetch_check=%d\n"
      "post_fetch_check=%d\npost_promise_check=%d\n"
      "post_response_check=%d\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_store_executor_name,
      g_store_run_arg.name.data(), g_store_run_arg.byte_array ? 1 : 0,
      g_store_eval_succeeded.load(std::memory_order_acquire)
          ? "success" : "failure",
      g_store_pre_fetch_check.load(std::memory_order_acquire),
      g_store_post_fetch_check.load(std::memory_order_acquire),
      g_store_post_promise_check.load(std::memory_order_acquire),
      g_store_post_response_check.load(std::memory_order_acquire));
  if (length <= 0 || length >= static_cast<int>(sizeof(report))) return false;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  const int extra = std::snprintf(
      report + length, sizeof(report) - static_cast<std::size_t>(length),
      "visual_snapshot_ready=%d\nvisual_snapshot_bytes=%u\n"
      "visual_adapter_eval=%d\nvisual_install_eval=%d\ninstall_enabled=0\n",
      g_store_visual_ready, static_cast<unsigned>(g_store_visual_bytes),
      g_store_adapter_eval.load(std::memory_order_acquire),
      g_store_install_eval.load(std::memory_order_acquire));
  if (extra <= 0 || extra >= static_cast<int>(sizeof(report) - length)) return false;
  length += extra;
#endif

  char tmp[] = "/user/data/KfcStoreProbe/executor.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < static_cast<size_t>(length)) {
    const ssize_t n = write(fd, report + done,
                            static_cast<size_t>(length) - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreExecutorReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}

bool write_executor_names_report(
    const homebrew_tab::ExecutorNameProbe::Snapshot &snapshot) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir {};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode))
    return false;

  std::string report = "pid=" + std::to_string(getpid()) + "\n" +
      "generation=" + std::to_string(g_probe_generation) + "\n" +
      "run_script_names=" + std::to_string(snapshot.count) + "\n";
  for (size_t i = 0; i < snapshot.count; ++i)
    report += "name[" + std::to_string(i) + "]=" +
              snapshot.entries[i].display.data() + "\n";

  char tmp[] = "/user/data/KfcStoreProbe/executor-names.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < report.size()) {
    const ssize_t n = write(fd, report.data() + done, report.size() - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kExecutorNamesReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}

#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
bool write_runtime_family_report(bool durable = false) {
  constexpr const char *directory = "/user/data/KfcStoreProbe";
  constexpr const char *path =
      "/user/data/KfcStoreProbe/runtime-family-visual.txt";
  if (mkdir(directory, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyStatusFields> names = {
      "bootstrap_state", "bootstrap_reason", "family", "entry_id",
      "module_count", "loader_calls", "handoffs", "bgs_state",
      "bgs_calls", "bgs_cold_seeds", "first_view_handoffs",
      "first_view_declines", "bgs_errors", "cold_stage",
      "cold_attempts", "cold_seeds", "cold_declines",
      "cold_first_view_pending", "native_state", "native_delivery_armed",
      "companion_state", "companion_reason", "companion_roles_mask",
      "bgs_reason", "bgs_seed_gate_reason", "cold_reason",
      "cold_errors", "adapter_installed", "adapter_owns_fetch",
      "full_overlay_installed", "full_overlay_active",
      "bgs_nav_calls", "bgs_nav_items", "bgs_nav_errors",
      "bgs_view_calls", "bgs_view_children", "bgs_view_errors",
      "manager_found", "manager_nav_calls", "manager_nav_roots",
      "manager_nav_errors", "manager_scene_calls",
      "manager_scene_children", "manager_scene_errors",
      "category_calls", "category_products", "category_errors",
      "full_overlay_mode", "install_navigation_mask",
      "install_arm_polls"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyActionFields> action_names = {
      "search_handler_calls", "search_bridge_calls",
      "search_bridge_accepted", "search_bridge_rejected",
      "search_utility_attempts", "search_utility_opened",
      "search_delegated", "cart_handler_calls",
      "cart_utility_attempts", "cart_utility_opened",
      "cart_delegated", "utility_navigation_attempts",
      "utility_navigation_returned", "utility_navigation_rejected",
      "search_ready", "search_js_presses", "search_js_rejected",
      "search_js_errors", "search_js_submissions",
      "late_ambiguous_roles_mask", "late_lazy_factories",
      "late_lazy_factory_calls", "search_back_handled",
      "search_back_refused"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyRouteLatencyFields> route_latency_names = {
      "route_back_count", "route_back_kind",
      "route_back_callback_ms", "route_back_first_view_ms",
      "route_back_first_scene_ms", "route_max_view_ms",
      "route_max_scene_ms", "route_timing_samples"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyPageFields> page_names = {
      "category_page_source_mask", "category_page_requests",
      "category_page_landings", "category_page_nonzero_offsets",
      "category_page_last_offset", "category_page_last_limit",
      "category_page_last_products", "category_page_last_total",
      "category_page_max_ms", "category_page_failures",
      "category_page_reports"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyImageFields> image_names = {
      "image_cached_both", "image_network_only", "image_box_only",
      "image_role_attached", "image_art_count", "image_role_reports"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyScanFields> scan_names = {
      "cached_module_scans", "cached_module_refresh_max_ms",
      "cached_module_scan_reports"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeFamilyInstallFields> install_names = {
      "install_js_navigation_mask", "install_js_arm_polls",
      "install_js_arm_accepted", "install_js_arm_rejected",
      "install_js_status_polls", "install_js_status_accepted",
      "install_js_status_rejected", "install_js_status_errors",
      "install_js_status_timeouts", "install_js_native_state",
      "install_js_native_fresh", "install_js_mounted_detail",
      "install_js_refreshes", "install_js_remounts",
      "install_js_intents_emitted"};
  static constexpr std::array<const char *,
      homebrew_tab::kRuntimeNativeHandoffFields> native_handoff_names = {
      "native_action_attempt", "native_action_stage",
      "native_action_reason", "native_action_ready",
      "native_optional_attach_attempts", "native_optional_attach_ready",
      "native_cache_notify_attempts", "native_cache_notify_ready",
      "native_install_attached"};
  std::string report = "pid=" + std::to_string(getpid()) +
      "\ngeneration=" + std::to_string(g_probe_generation) +
      "\nroute=runtime_family_visual_candidate\nprelude_stage=" +
      std::to_string(g_runtime_family_stage.load(std::memory_order_acquire)) +
      "\nstore_preludes=" +
      std::to_string(g_runtime_family_prelude_count.load(
          std::memory_order_acquire)) +
      "\nlast_eval_code=" +
      std::to_string(g_runtime_family_eval_code.load(
          std::memory_order_acquire)) + "\nprojection_stages_expected=" +
      std::to_string(g_runtime_family_stages_expected.load(
          std::memory_order_acquire)) + "\nprojection_stages_applied=" +
      std::to_string(g_runtime_family_stages_applied.load(
          std::memory_order_acquire)) +
      "\nprojection_eval_ms=" +
      std::to_string(g_runtime_family_projection_eval_ms.load(
          std::memory_order_acquire)) +
       "\nadapter_install_ms=" +
       std::to_string(g_runtime_family_adapter_install_ms.load(
           std::memory_order_acquire)) +
       "\noverlay_eval_ms=" +
       std::to_string(g_runtime_family_overlay_eval_ms.load(
           std::memory_order_acquire)) +
       "\ndraft_install_ms=" +
       std::to_string(g_runtime_family_draft_install_ms.load(
           std::memory_order_acquire)) +
       "\nmodule_eval_ms=" +
       std::to_string(g_runtime_family_module_eval_ms.load(
           std::memory_order_acquire)) +
       "\npre_original_ms=" +
       std::to_string(g_runtime_family_pre_original_ms.load(
           std::memory_order_acquire)) +
       "\noriginal_bundle_ms=" +
       std::to_string(g_runtime_family_original_bundle_ms.load(
           std::memory_order_acquire)) +
       "\npost_original_ms=" +
       std::to_string(g_runtime_family_post_original_ms.load(
           std::memory_order_acquire)) +
       "\ntotal_prelude_ms=" +
       std::to_string(g_runtime_family_total_prelude_ms.load(
           std::memory_order_acquire)) +
      "\npreflight_bundle_present=" +
      std::to_string(g_runtime_family_preflight_bundle.load(
          std::memory_order_acquire)) +
      "\npreflight_projection_present=" +
      std::to_string(g_runtime_family_preflight_live.load(
          std::memory_order_acquire)) +
      "\npreflight_projection_stages=" +
      std::to_string(g_runtime_family_preflight_stages.load(
          std::memory_order_acquire)) +
      "\npreflight_category_length=" +
      std::to_string(g_runtime_family_preflight_category_length.load(
          std::memory_order_acquire)) +
      "\npreflight_wait_ms=" +
      std::to_string(g_runtime_family_preflight_wait_ms.load(
          std::memory_order_acquire)) +
      "\npreflight_projection_age_ms=" +
      std::to_string(g_runtime_family_preflight_projection_age_ms.load(
          std::memory_order_acquire)) +
      "\nstage_legend=1_prelude,2_projection,3_adapter,4_chunks,5_fetch,"
      "6_overlay,7_overlay_draft,8_visual_gate,9_native_model,"
      "10_discovery,11_cold_arm,12_family_arm,13_original,14_finished,"
      "90_prep_failed,91_original_after_failure,92_finish_failed,"
      "93_origin_unconfigured\n"
      "eval_legend=0_none,1_ok,2_domain,3_string,4_other,5_js,"
      "6_argument,7_invoke,8_state\nconsole_bridge_available=" +
      std::to_string(g_store_status_bridge_available.load(
          std::memory_order_acquire) ? 1 : 0) +
      "\nstatus_samples=" +
      std::to_string(g_runtime_family_status_revision.load(
          std::memory_order_acquire)) +
      "\naction_status_samples=" +
      std::to_string(g_runtime_family_action_revision.load(
          std::memory_order_acquire)) +
      "\ninstall_js_status_samples=" +
      std::to_string(g_runtime_family_install_revision.load(
          std::memory_order_acquire)) +
      "\ncategory_page_status_samples=" +
      std::to_string(g_runtime_family_page_revision.load(
          std::memory_order_acquire)) +
       "\nimage_role_status_samples=" +
       std::to_string(g_runtime_family_image_revision.load(
           std::memory_order_acquire)) +
      "\ncached_module_scan_samples=" +
      std::to_string(g_runtime_family_scan_revision.load(
          std::memory_order_acquire)) +
      "\nnative_handoff_samples=" +
      std::to_string(g_runtime_native_handoff_revision.load(
          std::memory_order_acquire)) +
      "\npublic_listener_active=" +
      std::to_string(g_runtime_public_listener_active.load(
          std::memory_order_acquire) ? 1 : 0) +
      "\npublic_account_signed_in=" +
      std::to_string(g_runtime_public_account_signed_in.load(
          std::memory_order_acquire) ? 1 : 0) +
      "\npublic_listener_served=" +
      std::to_string(g_runtime_public_poll_served.load(
          std::memory_order_acquire)) +
      "\npublic_listener_rejected=" +
      std::to_string(g_runtime_public_poll_rejected.load(
          std::memory_order_acquire)) +
      "\npublic_js_polls=" +
      std::to_string(g_runtime_public_js_polls.load(
          std::memory_order_acquire)) +
      "\npublic_js_accepted=" +
      std::to_string(g_runtime_public_js_accepted.load(
          std::memory_order_acquire)) +
      "\npublic_js_rejected=" +
      std::to_string(g_runtime_public_js_rejected.load(
          std::memory_order_acquire)) +
      "\npublic_js_refresh=" +
      std::to_string(g_runtime_public_js_refresh.load(
          std::memory_order_acquire)) +
      "\npublic_js_errors=" +
      std::to_string(g_runtime_public_js_errors.load(
          std::memory_order_acquire)) + "\n";
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
  const auto install_epoch = g_store_install_ui_epoch.load(
      std::memory_order_acquire);
  const bool install_ready = install_epoch &&
      g_store_ui_install_latch_status.load(std::memory_order_acquire) == 1 &&
      g_runtime_public_account_signed_in.load(std::memory_order_acquire) &&
      g_store_press_channel.armed_for_epoch(install_epoch);
  report += "install_enabled=" + std::to_string(install_ready ? 1 : 0) +
      "\nnative_actions_enabled=" + std::to_string(
          install_ready || g_runtime_family_search_enable_eval.load(
              std::memory_order_acquire) == 1 ? 1 : 0) +
      "\ninstall_module_eval=" + std::to_string(
          g_runtime_family_install_module_eval.load(
              std::memory_order_acquire)) +
      "\ninstall_nonce_eval=" + std::to_string(
          g_runtime_family_install_nonce_eval.load(
              std::memory_order_acquire)) +
      "\ninstall_scene_latch=" + std::to_string(
          g_store_ui_install_latch_status.load(
              std::memory_order_acquire)) +
      "\ninstall_helper_key_ready=" + std::to_string(
          g_store_install_private_key_ready.load(
              std::memory_order_acquire) ? 1 : 0) +
      "\ninstall_activation_attempts=" + std::to_string(
          g_store_install_activation_attempts.load(
              std::memory_order_acquire)) +
      "\ninstall_activation_outcome=" + std::to_string(
          g_store_install_activation_outcome.load(
              std::memory_order_acquire)) +
      "\ninstall_bridge_epoch_present=" + std::to_string(
          install_epoch ? 1 : 0) + "\n";
#else
  report += "install_enabled=0\nnative_actions_enabled=0\n";
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
  report += "search_module_eval=" + std::to_string(
      g_runtime_family_search_module_eval.load(std::memory_order_acquire)) +
      "\nsearch_arm_eval=" + std::to_string(
      g_runtime_family_search_arm_eval.load(std::memory_order_acquire)) +
      "\nsearch_enable_eval=" + std::to_string(
      g_runtime_family_search_enable_eval.load(std::memory_order_acquire)) +
      "\nsearch_press_markers=" + std::to_string(
      g_store_search_marker_queued.load(std::memory_order_acquire)) +
      "\nsearch_ime_open=" + std::to_string(
      g_store_search_ime_open.load(std::memory_order_acquire)) +
      "\nsearch_mailbox_published=" + std::to_string(
      g_store_search_mailbox_published.load(std::memory_order_acquire)) +
      "\nsearch_mailbox_served=" + std::to_string(
      g_store_search_mailbox_served.load(std::memory_order_acquire)) +
      "\nsearch_query_submitted=" + std::to_string(
      g_store_search_mailbox_status_submitted.load(
          std::memory_order_acquire)) +
      "\nsearch_mailbox_errors=" + std::to_string(
      g_store_search_mailbox_errors.load(std::memory_order_acquire)) + "\n";
#endif
  for (std::size_t i = 0; i < names.size(); ++i) {
    report += names[i];
    report += '=';
    report += std::to_string(g_runtime_family_status_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < action_names.size(); ++i) {
    report += action_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_action_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < route_latency_names.size(); ++i) {
    report += route_latency_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_route_latency_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < page_names.size(); ++i) {
    report += page_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_page_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < image_names.size(); ++i) {
    report += image_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_image_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < scan_names.size(); ++i) {
    report += scan_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_scan_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < install_names.size(); ++i) {
    report += install_names[i];
    report += '=';
    report += std::to_string(g_runtime_family_install_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  for (std::size_t i = 0; i < native_handoff_names.size(); ++i) {
    report += native_handoff_names[i];
    report += '=';
    report += std::to_string(g_runtime_native_handoff_values[i].load(
        std::memory_order_acquire));
    report += '\n';
  }
  char tmp[] =
      "/user/data/KfcStoreProbe/runtime-family-visual.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t offset = 0;
  while (ok && offset < report.size()) {
    const ssize_t n = write(fd, report.data() + offset,
                            report.size() - offset);
    if (n > 0) offset += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  // The worker writes revisions during navigation and install progress.
  // Keep startup reports durable without flushing every periodic snapshot.
  if (ok && durable) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, path) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
bool write_store_visual_report(homebrew_tab::StoreVisualLoad result,
                               std::size_t bytes) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode)) return false;
  char report[4096];
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  const auto reported_live = g_store_live_visual.snapshot(monotonic_ms());
  const unsigned reported_stage_count = reported_live ?
      static_cast<unsigned>(reported_live->stage_scripts.size()) : 0;
#else
  const unsigned reported_stage_count =
      static_cast<unsigned>(g_store_stage_scripts.size());
#endif
  bool reported_store_seen =
      g_store_executor_ready.load(std::memory_order_acquire) != 0;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  // This candidate handles Store in its native prelude, before the legacy
  // executor-ready flag is set. This value is report-only; it must not arm
  // any of the legacy visual hooks.
  reported_store_seen = reported_store_seen ||
      g_store_native_prelude_seen.load(std::memory_order_acquire);
#endif
  int length = std::snprintf(
      report, sizeof(report), "pid=%d\ngeneration=%llu\nsnapshot=%s\n"
      "snapshot_bytes=%u\nrun_arg=%s\nrun_arg_byte_array=%d\n"
      "store_seen=%d\npre_fetch_check=%d\n"
      "pre_promise_check=%d\npre_response_check=%d\n"
      "post_owns_fetch=%d\npost_timeout=%d\npost_console=%d\n"
      "pre_canary_fetch_calls=%d\npre_canary_ems_requests=%d\n"
      "pre_canary_synthetic_ems=%d\ncanary_eval_code=%d\n"
      "stage_count=%u\npre_stages_applied=%u\n"
      "pre_adapter_code=%d\npre_stage_code=%d\npre_install_code=%d\n"
      "post_stages_applied=%u\npost_adapter_code=%d\n"
      "post_stage_code=%d\npost_install_code=%d\n"
      "status_bridge=%d\nstatus_timer_eval=%d\nstatus_received=%d\n"
      "status_samples=%u\ncanary_response_received=%d\n"
      "canary_status_200=%u\ncanary_headers_json=%u\n"
      "canary_clone=%u\ncanary_body_shape=%u\n"
      "status_owns_fetch=%u\nstatus_fetch_calls=%u\n"
      "status_ems_requests=%u\nstatus_synthetic_ems=%u\n"
      "status_overlay_attempts=%u\nstatus_overlay_hooks=%u\n"
      "status_fallbacks=%u\nstatus_synthetic_replies=%u\n"
      "eval_codes=0_none,1_ok,2_domain,3_string,4_other,5_js,6_arg,7_invoke,8_state\n"
      "adapter_eval=%d\ninstall_eval=%d\ninstall_enabled=0\n", getpid(),
      static_cast<unsigned long long>(g_probe_generation),
      homebrew_tab::store_visual_load_name(result),
      static_cast<unsigned>(bytes),
      g_store_run_arg.name.data(), g_store_run_arg.byte_array ? 1 : 0,
      reported_store_seen ? 1 : 0,
      g_store_pre_fetch_check.load(std::memory_order_acquire),
      g_store_pre_promise_check.load(std::memory_order_acquire),
      g_store_pre_response_check.load(std::memory_order_acquire),
      g_store_post_owns_fetch_check.load(std::memory_order_acquire),
      g_store_post_timeout_available.load(std::memory_order_acquire),
      g_store_post_console_available.load(std::memory_order_acquire),
      g_store_pre_canary_fetch_calls.load(std::memory_order_acquire),
      g_store_pre_canary_ems_requests.load(std::memory_order_acquire),
      g_store_pre_canary_synthetic_ems.load(std::memory_order_acquire),
      g_store_canary_eval_code.load(std::memory_order_acquire),
      reported_stage_count,
      g_store_pre_stages_applied.load(std::memory_order_acquire),
      g_store_pre_adapter_code.load(std::memory_order_acquire),
      g_store_pre_stage_code.load(std::memory_order_acquire),
      g_store_pre_install_code.load(std::memory_order_acquire),
      g_store_post_stages_applied.load(std::memory_order_acquire),
      g_store_post_adapter_code.load(std::memory_order_acquire),
      g_store_post_stage_code.load(std::memory_order_acquire),
      g_store_post_install_code.load(std::memory_order_acquire),
      g_store_status_bridge_available.load(std::memory_order_acquire),
      g_store_status_timer_eval.load(std::memory_order_acquire),
      g_store_status_received.load(std::memory_order_acquire),
      g_store_status_samples.load(std::memory_order_acquire),
      g_store_canary_response_received.load(std::memory_order_acquire),
      g_store_canary_flags[0].load(std::memory_order_acquire),
      g_store_canary_flags[1].load(std::memory_order_acquire),
      g_store_canary_flags[2].load(std::memory_order_acquire),
      g_store_canary_flags[3].load(std::memory_order_acquire),
      g_store_status_values[0].load(std::memory_order_acquire),
      g_store_status_values[1].load(std::memory_order_acquire),
      g_store_status_values[2].load(std::memory_order_acquire),
      g_store_status_values[3].load(std::memory_order_acquire),
      g_store_status_values[4].load(std::memory_order_acquire),
      g_store_status_values[5].load(std::memory_order_acquire),
      g_store_status_values[6].load(std::memory_order_acquire),
      g_store_status_values[7].load(std::memory_order_acquire),
      g_store_adapter_eval.load(std::memory_order_acquire),
      g_store_install_eval.load(std::memory_order_acquire));
  if (length <= 0 || length >= static_cast<int>(sizeof(report))) return false;
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
  const int extra = std::snprintf(
      report + length, sizeof(report) - static_cast<std::size_t>(length),
      "source=resident\nprojection_valid=%d\nprojection_products=%u\n"
      "stage_generated=%d\nhbc_api_ready=%d\nhbc_export_mask=%u\nhbc_type_match=%d\n"
      "hbc_array_bytes=%u\nhbc_candidate=%d\nhbc_payload_bytes=%u\n"
      "hbc_full_sha256_match=%d\nhbc_variant=%d\n"
      "bgs_adapter_eval=%d\nbgs_arm_eval=%d\n"
      "bgs_cleanup_eval=%d\n"
      "catalog_category_valid=%d\ncatalog_adapter_eval=%d\n"
      "catalog_arm_eval=%d\n"
      "bgs_finish_eval=%d\nbgs_immediate_capture_eval=%d\n"
      "bgs_immediate_calls_eval=%d\nbgs_immediate_overlay_eval=%d\n"
      "bgs_shim_system_entry_eval=%d\nbgs_shim_system_table_eval=%d\n"
      "catalog_immediate_synthetic_eval=%d\n"
      "bgs_observer_eval=%d\nbgs_observer_finish_eval=%d\n"
      "bgs_entry_eval=%d\nbgs_table_eval=%d\n"
      "bgs_factory_eval=%d\nbgs_system_entry_eval=%d\n"
      "bgs_system_table_eval=%d\nbgs_system_factory_eval=%d\n"
      "bgs_restored_eval=%d\n"
      "bgs_observer_report_received=%d\n"
      "bgs_observer_state=%u\nbgs_observer_entry=%u\n"
      "bgs_observer_table=%u\nbgs_observer_factory=%u\n"
      "bgs_observer_restored=%u\n"
      "bgs_shim_status_received=%d\nbgs_shim_state=%u\n"
      "bgs_shim_captures=%u\nbgs_shim_calls=%u\n"
      "bgs_shim_cache_seen=%u\nbgs_shim_overlay_applied=%u\n"
      "bgs_shim_overlay_missed=%u\nbgs_shim_errors=%u\n",
      g_store_resident_projection_valid ? 1 : 0,
      g_store_resident_product_count, g_store_visual_ready ? 1 : 0,
      g_store_hbc_api_ready.load(std::memory_order_acquire),
      g_store_hbc_export_mask.load(std::memory_order_acquire),
      g_store_hbc_type_match.load(std::memory_order_acquire),
      g_store_hbc_array_bytes.load(std::memory_order_acquire),
      g_store_hbc_candidate.load(std::memory_order_acquire),
      g_store_hbc_payload_bytes.load(std::memory_order_acquire),
      g_store_hbc_confirmed.load(std::memory_order_acquire),
      g_store_hbc_variant.load(std::memory_order_acquire),
      g_store_bgs_adapter_eval.load(std::memory_order_acquire),
      g_store_bgs_arm_eval.load(std::memory_order_acquire),
      g_store_bgs_cleanup_eval.load(std::memory_order_acquire),
      g_store_resident_category_id.size() == 36 ? 1 : 0,
      g_store_catalog_adapter_eval.load(std::memory_order_acquire),
      g_store_catalog_arm_eval.load(std::memory_order_acquire),
      g_store_bgs_finish_bundle_eval.load(std::memory_order_acquire),
      g_store_bgs_capture_eval.load(std::memory_order_acquire),
      g_store_bgs_calls_eval.load(std::memory_order_acquire),
      g_store_bgs_overlay_eval.load(std::memory_order_acquire),
      g_store_bgs_shim_system_entry_eval.load(std::memory_order_acquire),
      g_store_bgs_shim_system_table_eval.load(std::memory_order_acquire),
      g_store_catalog_synthetic_eval.load(std::memory_order_acquire),
      g_store_bgs_observer_eval.load(std::memory_order_acquire),
      g_store_bgs_finish_eval.load(std::memory_order_acquire),
      g_store_bgs_entry_eval.load(std::memory_order_acquire),
      g_store_bgs_table_eval.load(std::memory_order_acquire),
      g_store_bgs_factory_eval.load(std::memory_order_acquire),
      g_store_bgs_system_entry_eval.load(std::memory_order_acquire),
      g_store_bgs_system_table_eval.load(std::memory_order_acquire),
      g_store_bgs_system_factory_eval.load(std::memory_order_acquire),
      g_store_bgs_restored_eval.load(std::memory_order_acquire),
      g_store_bgs_report_received.load(std::memory_order_acquire),
      g_store_bgs_values[0].load(std::memory_order_acquire),
      g_store_bgs_values[1].load(std::memory_order_acquire),
      g_store_bgs_values[2].load(std::memory_order_acquire),
      g_store_bgs_values[3].load(std::memory_order_acquire),
      g_store_bgs_values[4].load(std::memory_order_acquire),
      g_store_bgs_shim_status_received.load(std::memory_order_acquire),
      g_store_bgs_shim_values[0].load(std::memory_order_acquire),
      g_store_bgs_shim_values[1].load(std::memory_order_acquire),
      g_store_bgs_shim_values[2].load(std::memory_order_acquire),
      g_store_bgs_shim_values[3].load(std::memory_order_acquire),
      g_store_bgs_shim_values[4].load(std::memory_order_acquire),
      g_store_bgs_shim_values[5].load(std::memory_order_acquire),
      g_store_bgs_shim_values[6].load(std::memory_order_acquire));
  if (extra <= 0 || extra >= static_cast<int>(sizeof(report) - length))
    return false;
  length += extra;
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  const int full = std::snprintf(
      report + length, sizeof(report) - static_cast<std::size_t>(length),
      "full_overlay_eval=%d\nfull_install_eval=%d\n"
      "navigation_eval=%d\nnavigation_arm_eval=%d\n"
      "image_eval=%d\nimage_arm_eval=%d\n"
      "utility_eval=%d\nutility_arm_eval=%d\n"
      "full_active_immediate=%d\ndetail_views_immediate=%d\n"
      "navigation_capture_immediate=%d\nimage_capture_immediate=%d\n"
      "utility_capture_immediate=%d\n"
      "helper_launch_attempted=%d\nhelper_control_ready=%d\n"
      "live_fetch_result=%d\nlive_load_result=%d\n"
      "live_refresh_revision=%u\nlive_lease_valid=%d\n",
      g_store_full_overlay_eval.load(std::memory_order_acquire),
      g_store_full_install_eval.load(std::memory_order_acquire),
      g_store_navigation_eval.load(std::memory_order_acquire),
      g_store_navigation_arm_eval.load(std::memory_order_acquire),
      g_store_image_eval.load(std::memory_order_acquire),
      g_store_image_arm_eval.load(std::memory_order_acquire),
      g_store_utility_eval.load(std::memory_order_acquire),
      g_store_utility_arm_eval.load(std::memory_order_acquire),
      g_store_full_active_eval.load(std::memory_order_acquire),
      g_store_detail_views_eval.load(std::memory_order_acquire),
      g_store_navigation_ready_eval.load(std::memory_order_acquire),
      g_store_image_ready_eval.load(std::memory_order_acquire),
      g_store_utility_ready_eval.load(std::memory_order_acquire),
      g_store_helper_launch_attempted.load(std::memory_order_acquire),
      g_store_helper_control_ready.load(std::memory_order_acquire),
      g_store_live_fetch_result, g_store_live_load_result,
      g_store_live_refresh_revision, reported_live ? 1 : 0);
  if (full <= 0 || full >= static_cast<int>(sizeof(report) - length))
    return false;
  length += full;
#endif
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
  const int live_feed = std::snprintf(
      report + length, sizeof(report) - static_cast<std::size_t>(length),
      "live_client_eval=%d\nlive_wiring_eval=%d\n"
      "live_client_arm_eval=%d\n"
      "live_listener_started=%d\nlive_listener_served=%u\n"
      "live_listener_unchanged=%u\nlive_listener_preflight=%u\n"
      "live_listener_unavailable=%u\nlive_listener_rejected=%u\n"
      "live_listener_errors=%u\nlive_listener_last_reject=%u\n",
      g_store_live_client_eval.load(std::memory_order_acquire),
      g_store_live_wiring_eval.load(std::memory_order_acquire),
      g_store_live_client_arm_eval.load(std::memory_order_acquire),
      g_store_live_listener_started.load(std::memory_order_acquire),
      g_store_live_listener_served.load(std::memory_order_acquire),
      g_store_live_listener_unchanged.load(std::memory_order_acquire),
      g_store_live_listener_preflight.load(std::memory_order_acquire),
      g_store_live_listener_unavailable.load(std::memory_order_acquire),
      g_store_live_listener_rejected.load(std::memory_order_acquire),
      g_store_live_listener_errors.load(std::memory_order_acquire),
      g_store_live_listener_last_reject.load(std::memory_order_acquire));
  if (live_feed <= 0 ||
      live_feed >= static_cast<int>(sizeof(report) - length))
    return false;
  length += live_feed;
#endif
  char tmp[] = "/user/data/KfcStoreProbe/visual.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(length)) {
    const ssize_t written = write(fd, report + done,
                                  static_cast<std::size_t>(length) - done);
    if (written > 0) done += static_cast<std::size_t>(written);
    else if (written < 0 && errno == EINTR) continue;
    else ok = false;
  }
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreVisualReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif

#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
bool write_store_cta_probe_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  char last_view[37]{};
  {
    std::lock_guard<std::mutex> lock(g_store_cta_probe_mutex);
    std::memcpy(last_view, g_store_cta_probe_last_view, sizeof(last_view));
  }
  char body[384];
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  constexpr unsigned install_build_enabled = 1;
#else
  constexpr unsigned install_build_enabled = 0;
#endif
  int count = std::snprintf(body, sizeof(body),
      "pid=%d\ngeneration=%llu\nprobe_eval=%d\nprobe_arm_eval=%d\n"
      "render_events=%u\npress_events=%u\nlast_detail_view=%s\n"
      "install_build_enabled=%u\n", getpid(),
      static_cast<unsigned long long>(g_probe_generation),
      g_store_cta_probe_eval.load(std::memory_order_acquire),
      g_store_cta_probe_arm_eval.load(std::memory_order_acquire),
      g_store_cta_probe_renders.load(std::memory_order_acquire),
      g_store_cta_probe_presses.load(std::memory_order_acquire), last_view,
      install_build_enabled);
  if (count <= 0 || count >= static_cast<int>(sizeof(body))) return false;
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  const int gate = std::snprintf(body + count, sizeof(body) - count,
      "private_key_lease=%d\nactivation_outcome=%u\nui_epoch=%llu\n",
      g_store_install_private_key_ready.load(std::memory_order_acquire),
      g_store_install_activation_outcome.load(std::memory_order_acquire),
      static_cast<unsigned long long>(
          g_store_install_ui_epoch.load(std::memory_order_acquire)));
#else
  const int gate = std::snprintf(body + count, sizeof(body) - count,
      "private_key_lease=%d\nforeground_verified=0\n"
      "kfs2_attempted=0\n",
      g_store_install_private_key_ready.load(std::memory_order_acquire));
#endif
  if (gate <= 0 || gate >= static_cast<int>(sizeof(body) - count)) return false;
  count += gate;
#endif
  char tmp[] = "/user/data/KfcStoreProbe/install-cta.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(count)) {
    const ssize_t n = write(fd, body + done,
        static_cast<std::size_t>(count) - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreCtaProbeReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
bool write_store_direct_install_report(const std::string &numeric) {
  if (numeric.size() > 4096 ||
      (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST)) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  std::string body = "pid=" + std::to_string(getpid()) +
      "\ngeneration=" + std::to_string(g_probe_generation) +
      "\ninstall_build_enabled=1\nactivation_attempts=" +
      std::to_string(g_store_install_activation_attempts.load(
          std::memory_order_acquire)) + "\nactivation_outcome=" +
      std::to_string(g_store_install_activation_outcome.load(
          std::memory_order_acquire)) + "\nfirst_activation_outcome=" +
      std::to_string(g_store_install_first_activation_outcome.load(
          std::memory_order_acquire)) + "\nui_epoch=" +
      std::to_string(g_store_install_ui_epoch.load(
          std::memory_order_acquire)) + "\npre_bgs_scene=" +
      std::to_string(g_store_install_ui_pre_bgs_scene.load(
          std::memory_order_acquire)) + "\nobserver_eval=" +
      std::to_string(g_store_install_observer_eval.load(
          std::memory_order_acquire)) + "\nobserver_arm_eval=" +
      std::to_string(g_store_install_observer_arm_eval.load(
          std::memory_order_acquire)) + "\nobserver_replay_eval=" +
      std::to_string(g_store_install_observer_replay_eval.load(
          std::memory_order_acquire)) + "\nobserver_replay_outcome=" +
      std::to_string(g_store_install_observer_replay_outcome.load(
          std::memory_order_acquire)) + "\nobserver_status_eval=" +
      std::to_string(g_store_install_observer_status_eval.load(
          std::memory_order_acquire)) + "\nobserver_ready_eval=" +
      std::to_string(g_store_install_observer_ready_eval.load(
          std::memory_order_acquire)) + "\n" + numeric;
  if (body.size() > 6144) return false;
  char tmp[] = "/user/data/KfcStoreProbe/direct-install.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < body.size()) {
    const ssize_t n = write(fd, body.data() + done, body.size() - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  // This report is sampled every few seconds. Closing and renaming keeps
  // readers on a complete snapshot without forcing an SSD flush during installs.
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, "/user/data/KfcStoreProbe/direct-install.txt") == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
bool write_store_system_openurl_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  unsigned values[10]{};
  for (std::size_t i = 0; i < 10; ++i)
    values[i] = g_store_system_openurl_values[i].load(
        std::memory_order_acquire);
  char body[512];
  const int count = std::snprintf(body, sizeof(body),
      "pid=%d\ngeneration=%llu\nprobe_eval=%d\nprobe_arm_eval=%d\n"
      "messages=%u\nrejected=%u\nstate=%u\ncalls=%u\ncategory=%u\n"
      "detail=%u\nconfirmation=%u\nsearch=%u\nsign_in=%u\n"
      "unmatched=%u\nerrors=%u\nshape=%u\ninstall_enabled=0\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_store_system_openurl_eval.load(std::memory_order_acquire),
      g_store_system_openurl_arm_eval.load(std::memory_order_acquire),
      g_store_system_openurl_messages.load(std::memory_order_acquire),
      g_store_system_openurl_rejected.load(std::memory_order_acquire),
      values[0], values[1], values[2], values[3], values[4], values[5],
      values[6], values[7], values[8], values[9]);
  if (count <= 0 || count >= static_cast<int>(sizeof(body))) return false;
  char tmp[] = "/user/data/KfcStoreProbe/system-openurl.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(count)) {
    const ssize_t n = write(fd, body + done,
        static_cast<std::size_t>(count) - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreSystemOpenUrlReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
bool write_store_system_navigation_shape_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  unsigned values[6]{};
  for (std::size_t i = 0; i < 6; ++i)
    values[i] = g_store_system_nav_shape_values[i].load(
        std::memory_order_acquire);
  char body[352];
  const int count = std::snprintf(body, sizeof(body),
      "pid=%d\ngeneration=%llu\nprobe_eval=%d\nprobe_read_eval=%d\n"
      "probe_post_eval=%d\n"
      "messages=%u\nrejected=%u\nattempted=%u\nstage=%u\ndepth=%u\n"
      "ref=%u\ndispatch=%u\nerrors=%u\ninstall_enabled=0\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_store_system_nav_shape_eval.load(std::memory_order_acquire),
      g_store_system_nav_shape_arm_eval.load(std::memory_order_acquire),
      g_store_system_nav_shape_post_eval.load(std::memory_order_acquire),
      g_store_system_nav_shape_messages.load(std::memory_order_acquire),
      g_store_system_nav_shape_rejected.load(std::memory_order_acquire),
      values[0], values[1], values[2], values[3], values[4], values[5]);
  if (count <= 0 || count >= static_cast<int>(sizeof(body))) return false;
  char tmp[] = "/user/data/KfcStoreProbe/system-navigation-shape.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(count)) {
    const ssize_t n = write(fd, body + done,
        static_cast<std::size_t>(count) - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreSystemNavigationShapeReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
bool write_store_native_login_report(
    homebrew_tab::StoreLoginState state,
    homebrew_tab::StoreLoginTelemetry telemetry,
    homebrew_tab::StoreLoginFormStatus form,
    homebrew_tab::Ps5StoreImeDiagnostic ime,
    bool status_listener_active,
    unsigned status_listener_starts,
    unsigned status_listener_requests,
    unsigned status_listener_served,
    unsigned status_listener_rejected,
    unsigned status_listener_last_result,
    unsigned status_listener_reject_reason) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  char product_suffix[17]{};
  {
    std::lock_guard<std::mutex> lock(g_store_install_navigation_suffix_mutex);
    std::memcpy(product_suffix, g_store_install_navigation_product_suffix,
                sizeof(product_suffix));
  }
  char install_action_target[37]{};
  char install_action_route_source[7]{};
  char install_action_route_name[15]{};
  char install_action_route_view[37]{};
  {
    std::lock_guard<std::mutex> lock(g_store_install_action_route_mutex);
    std::memcpy(install_action_target, g_store_install_action_target,
                sizeof(install_action_target));
    std::memcpy(install_action_route_source,
                g_store_install_action_route_source,
                sizeof(install_action_route_source));
    std::memcpy(install_action_route_name,
                g_store_install_action_route_name,
                sizeof(install_action_route_name));
    std::memcpy(install_action_route_view,
                g_store_install_action_route_view,
                sizeof(install_action_route_view));
  }
  const auto login_category =
      g_store_login_press_channel.category_diagnostic_snapshot();
  const auto login_status =
      g_store_login_press_channel.status_diagnostic_snapshot();
  const auto login_route =
      g_store_login_press_channel.route_diagnostic_snapshot();
  const auto login_navigation =
      g_store_login_press_channel.navigation_diagnostic_snapshot();
  const auto login_openurl =
      g_store_login_press_channel.openurl_diagnostic_snapshot();
  char body[3800];
  const int count = std::snprintf(body, sizeof(body),
      "pid=%d\ngeneration=%llu\n"
      "origin_ready=%u\nentropy_ready=%u\nobserver_eval=%d\n"
      "observer_arm_eval=%d\nmarker_queued=%u\nmarker_rejected=%u\n"
       "login_category_requests=%u\nlogin_category_emits=%u\n"
       "login_category_rejected=%u\nlogin_category_diag_invalid=%u\n"
       "login_status_diag_seq=%u\nlogin_status_diag_polls=%u\n"
       "login_status_diag_responses=%u\n"
       "login_status_diag_failures=%u\n"
       "login_status_diag_route_attempts=%u\n"
       "login_status_diag_route_successes=%u\n"
       "login_status_diag_missing_require=%u\n"
       "login_status_diag_stack_misses=%u\n"
       "login_status_diag_invalid=%u\n"
       "login_route_diag_seq=%u\nlogin_route_diag_reason=%u\n"
       "login_route_diag_depth=%u\nlogin_route_diag_active=%u\n"
       "login_route_diag_top_role=%u\nlogin_route_diag_invalid=%u\n"
        "login_navigation_diag_seq=%u\nlogin_navigation_diag_stage=%u\n"
        "login_navigation_diag_depth=%u\nlogin_navigation_diag_active=%u\n"
        "login_navigation_diag_role=%u\nlogin_navigation_diag_invalid=%u\n"
        "login_openurl_diag_seq=%u\nlogin_openurl_diag_event=%u\n"
        "login_openurl_diag_shape=%u\nlogin_openurl_diag_handled=%u\n"
        "login_openurl_diag_delegated=%u\nlogin_openurl_diag_accepted=%u\n"
        "login_openurl_diag_invalid=%u\n"
      "executor_match=%u\npress_accepted=%u\nlogin_state=%d\n"
      "username_ime_open=%u\npassword_ime_open=%u\n"
      "form_phase=%u\nform_reason=%u\nform_revision=%u\n"
      "ime_active=%u\nime_opens=%u\nime_polls=%u\n"
      "ime_result_reads=%u\nime_term_attempts=%u\n"
      "ime_term_failures=%u\nime_abort_attempts=%u\n"
      "ime_pending_term_ms=%u\nime_last_status=%d\n"
      "ime_last_result_rc=%d\nime_last_outcome=%d\n"
      "ime_last_term_rc=%d\nime_last_abort_rc=%d\n"
      "status_listener_active=%u\nstatus_listener_starts=%u\n"
      "status_listener_requests=%u\nstatus_listener_served=%u\n"
      "status_listener_rejected=%u\nstatus_listener_last_result=%u\n"
      "status_listener_reject_reason=%u\n"
      "account_fetch_revision=%u\naccount_fetch_ready_revision=%u\n"
      "account_fetch_result=%d\naccount_fetch_state=%u\n"
      "login_reached=%u\nlogin_status=%d\n"
      "registration_reached=%u\nregistration_status=%d\n"
      "pairing_reached=%u\npairing_status=%d\n"
      "logout_reached=%u\nlogout_status=%d\nscoped_adopted=%u\n"
      "install_navigation_probe_eval=%d\ninstall_navigation_probe_arm_eval=%d\n"
      "install_nav_telemetry_eval=%d\ninstall_nav_messages=%u\n"
      "install_nav_rejected=%u\ninstall_nav_state=%u\n"
      "install_nav_calls=%u\ninstall_nav_matches=%u\n"
      "install_nav_errors=%u\ninstall_nav_product_suffix=%s\n"
       "install_poll_messages=%u\ninstall_poll_rejected=%u\n"
       "install_poll_heartbeat=%u\ninstall_poll_started=%u\n"
       "install_poll_settled=%u\ninstall_poll_failures=%u\n"
       "install_poll_in_flight=%u\ninstall_poll_timer_armed=%u\n"
      "install_action_route_messages=%u\n"
      "install_action_route_rejected=%u\n"
      "install_action_route_sequence=%u\n"
      "install_action_type=%s\ninstall_action_target_type=%s\n"
      "install_action_target=%s\n"
      "install_action_route_source=%s\n"
      "install_action_route_name=%s\n"
      "install_action_route_view=%s\n"
      "worker_eval_unsafe=%u\n"
      "install_enabled=0\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_store_login_origin_ready.load(std::memory_order_acquire),
      g_store_login_entropy_ready.load(std::memory_order_acquire),
      g_store_login_observer_eval.load(std::memory_order_acquire),
      g_store_login_observer_arm_eval.load(std::memory_order_acquire),
      g_store_login_marker_queued.load(std::memory_order_acquire),
      g_store_login_marker_rejected.load(std::memory_order_acquire),
      login_category.requests, login_category.emitted,
      login_category.rejected,
      g_store_login_category_diag_invalid.load(std::memory_order_acquire),
      login_status.sequence, login_status.polls, login_status.responses,
      login_status.status_failures, login_status.route_attempts,
      login_status.route_successes, login_status.route_missing_require,
      login_status.route_stack_misses,
      g_store_login_status_diag_invalid.load(std::memory_order_acquire),
      login_route.sequence, login_route.reason, login_route.depth,
      login_route.active, login_route.top_role,
      g_store_login_route_diag_invalid.load(std::memory_order_acquire),
       login_navigation.sequence, login_navigation.stage,
       login_navigation.depth, login_navigation.active, login_navigation.role,
       g_store_login_navigation_diag_invalid.load(std::memory_order_acquire),
      login_openurl.sequence, login_openurl.event, login_openurl.shape,
      login_openurl.handled, login_openurl.delegated,
      g_store_login_openurl_diag_accepted.load(std::memory_order_acquire),
      g_store_login_openurl_diag_invalid.load(std::memory_order_acquire),
      g_store_login_executor_match.load(std::memory_order_acquire),
      g_store_login_press_accepted.load(std::memory_order_acquire),
      static_cast<int>(state), telemetry.username_ime_open,
      telemetry.password_ime_open, static_cast<unsigned>(form.phase),
      static_cast<unsigned>(form.message), form.revision,
      static_cast<unsigned>(ime.active), ime.opens, ime.polls,
      ime.result_reads, ime.term_attempts, ime.term_failures,
      ime.abort_attempts, ime.pending_term_ms, ime.last_status,
      ime.last_result_rc, ime.last_outcome, ime.last_term_rc,
      ime.last_abort_rc,
      static_cast<unsigned>(status_listener_active), status_listener_starts,
      status_listener_requests, status_listener_served,
      status_listener_rejected, status_listener_last_result,
      status_listener_reject_reason,
      g_store_account_fetch_revision.load(std::memory_order_acquire),
      g_store_account_fetch_ready_revision.load(std::memory_order_acquire),
      g_store_account_fetch_result.load(std::memory_order_acquire),
      g_store_account_fetch_state.load(std::memory_order_acquire),
      telemetry.login_reached,
      telemetry.login_status, telemetry.registration_reached,
      telemetry.registration_status, telemetry.pairing_reached,
      telemetry.pairing_status, telemetry.logout_reached,
      telemetry.logout_status, telemetry.scoped_adopted,
      g_store_install_navigation_probe_eval.load(std::memory_order_acquire),
      g_store_install_navigation_probe_arm_eval.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_eval.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_messages.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_rejected.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_state.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_calls.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_matches.load(std::memory_order_acquire),
      g_store_install_navigation_telemetry_errors.load(std::memory_order_acquire),
      product_suffix[0] ? product_suffix : "-",
       g_store_install_poll_messages.load(std::memory_order_acquire),
       g_store_install_poll_rejected.load(std::memory_order_acquire),
       g_store_install_poll_heartbeat.load(std::memory_order_acquire),
       g_store_install_poll_started.load(std::memory_order_acquire),
       g_store_install_poll_settled.load(std::memory_order_acquire),
       g_store_install_poll_failures.load(std::memory_order_acquire),
       g_store_install_poll_in_flight.load(std::memory_order_acquire),
       g_store_install_poll_timer_armed.load(std::memory_order_acquire),
      g_store_install_action_route_messages.load(std::memory_order_acquire),
      g_store_install_action_route_rejected.load(std::memory_order_acquire),
      g_store_install_action_route_sequence.load(std::memory_order_acquire),
      install_action_target[0] ? "NAVIGATE" : "-",
      install_action_target[0] ? "EMS_VIEW" : "-",
      install_action_target[0] ? install_action_target : "-",
      install_action_route_source[0] ? install_action_route_source : "-",
      install_action_route_name[0] ? install_action_route_name : "-",
      install_action_route_view[0] ? install_action_route_view : "-",
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
      1u);
#else
      0u);
#endif
  if (count <= 0 || count >= static_cast<int>(sizeof(body))) return false;
  char tmp[] = "/user/data/KfcStoreProbe/native-login.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(count)) {
    const ssize_t n = write(fd, body + done,
                            static_cast<std::size_t>(count) - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreNativeLoginReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}

bool write_store_native_search_report(homebrew_tab::StoreSearchState state) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  char body[2048];
  const int count = std::snprintf(body, sizeof(body),
      "pid=%d\ngeneration=%llu\n"
      "executor_revision=%u\nprobe_eligible_revision=%u\n"
      "ready_revision=%u\n"
      "worker_probe_status=%d\nworker_probe_attempts=%u\n"
      "worker_probe_marker=%u\n"
      "delivery_ready=%u\nobserver_eval=%d\nobserver_arm_eval=%d\n"
      "marker_queued=%u\nmarker_rejected=%u\nsearch_state=%d\n"
      "ime_open=%u\ndelivery_attempts=%u\ndelivery_success=%u\n"
      "diag_accepted=%u\ndiag_rejected=%u\ndiag_phase=%u\n"
      "diag_state=%u\ndiag_presses=%u\ndiag_observer_rejected=%u\n"
      "diag_errors=%u\ndiag_utility_state=%u\ndiag_decorated=%u\n"
      "diag_routed=%u\ndiag_full_active=%u\n"
      "diag_utility_views=%u\ndiag_button_nav=%u\n"
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
      "search_back_eval=%d\nsearch_back_arm_eval=%d\n"
      "search_back_state=%u\nsearch_back_eligible=%u\n"
      "search_back_handled=%u\nsearch_back_delegated=%u\n"
      "search_back_errors=%u\nsearch_back_accepted=%u\n"
      "search_back_rejected=%u\n"
#endif
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
      "mailbox_client_eval=%d\nmailbox_client_arm_eval=%d\n"
      "mailbox_action_revision=%u\nmailbox_published=%u\n"
      "mailbox_listen_started=%u\nmailbox_served=%u\n"
      "mailbox_preflight=%u\n"
      "mailbox_rejected=%u\nmailbox_errors=%u\n"
      "mailbox_last_reject_reason=%u\n"
      "mailbox_client_status_accepted=%u\n"
      "mailbox_client_status_rejected=%u\n"
      "mailbox_client_phase=%u\nmailbox_client_polls=%u\n"
      "mailbox_client_submitted=%u\nmailbox_client_rejected=%u\n"
      "mailbox_client_errors=%u\n"
#endif
      "worker_eval_unsafe=%u\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      g_store_search_executor_revision.load(std::memory_order_acquire),
      g_store_search_probe_eligible_revision.load(std::memory_order_acquire),
      g_store_search_ready_revision.load(std::memory_order_acquire),
      g_store_search_worker_probe_status.load(std::memory_order_acquire),
      g_store_search_probe_attempts.load(std::memory_order_acquire),
      g_store_search_worker_probe_marker.load(std::memory_order_acquire),
      g_store_search_delivery_ready.load(std::memory_order_acquire),
      g_store_search_observer_eval.load(std::memory_order_acquire),
      g_store_search_observer_arm_eval.load(std::memory_order_acquire),
      g_store_search_marker_queued.load(std::memory_order_acquire),
      g_store_search_marker_rejected.load(std::memory_order_acquire),
      static_cast<int>(state),
      g_store_search_ime_open.load(std::memory_order_acquire),
      g_store_search_delivery_attempts.load(std::memory_order_acquire),
      g_store_search_delivery_success.load(std::memory_order_acquire),
      g_store_search_diag_accepted.load(std::memory_order_acquire),
      g_store_search_diag_rejected.load(std::memory_order_acquire),
      g_store_search_diag_phase.load(std::memory_order_acquire),
      g_store_search_diag_state.load(std::memory_order_acquire),
      g_store_search_diag_presses.load(std::memory_order_acquire),
      g_store_search_diag_observer_rejected.load(std::memory_order_acquire),
      g_store_search_diag_errors.load(std::memory_order_acquire),
      g_store_search_diag_utility_state.load(std::memory_order_acquire),
      g_store_search_diag_decorated.load(std::memory_order_acquire),
      g_store_search_diag_routed.load(std::memory_order_acquire),
      g_store_search_diag_full_active.load(std::memory_order_acquire),
      g_store_search_diag_utility_views.load(std::memory_order_acquire),
      g_store_search_diag_button_nav.load(std::memory_order_acquire),
#if defined(HBT_STORE_SEARCH_BACK) && HBT_STORE_SEARCH_BACK
      g_store_search_back_eval.load(std::memory_order_acquire),
      g_store_search_back_arm_eval.load(std::memory_order_acquire),
      g_store_search_back_state.load(std::memory_order_acquire),
      g_store_search_back_eligible.load(std::memory_order_acquire),
      g_store_search_back_handled.load(std::memory_order_acquire),
      g_store_search_back_delegated.load(std::memory_order_acquire),
      g_store_search_back_errors.load(std::memory_order_acquire),
      g_store_search_back_accepted.load(std::memory_order_acquire),
      g_store_search_back_rejected.load(std::memory_order_acquire),
#endif
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
      g_store_search_mailbox_client_eval.load(std::memory_order_acquire),
      g_store_search_mailbox_client_arm_eval.load(std::memory_order_acquire),
      g_store_search_mailbox_action_revision.load(std::memory_order_acquire),
      g_store_search_mailbox_published.load(std::memory_order_acquire),
      g_store_search_mailbox_listen_started.load(std::memory_order_acquire),
      g_store_search_mailbox_served.load(std::memory_order_acquire),
      g_store_search_mailbox_preflight.load(std::memory_order_acquire),
      g_store_search_mailbox_rejected.load(std::memory_order_acquire),
      g_store_search_mailbox_errors.load(std::memory_order_acquire),
      g_store_search_mailbox_last_reject_reason.load(
          std::memory_order_acquire),
      g_store_search_mailbox_status_accepted.load(std::memory_order_acquire),
      g_store_search_mailbox_status_rejected.load(std::memory_order_acquire),
      g_store_search_mailbox_status_phase.load(std::memory_order_acquire),
      g_store_search_mailbox_status_polls.load(std::memory_order_acquire),
      g_store_search_mailbox_status_submitted.load(std::memory_order_acquire),
      g_store_search_mailbox_status_client_rejected.load(
          std::memory_order_acquire),
      g_store_search_mailbox_status_errors.load(std::memory_order_acquire),
#endif
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
      1u);
#else
      0u);
#endif
  if (count <= 0 || count >= static_cast<int>(sizeof(body))) return false;
  char tmp[] = "/user/data/KfcStoreProbe/native-search.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < static_cast<std::size_t>(count)) {
    const ssize_t n = write(fd, body + done,
                            static_cast<std::size_t>(count) - done);
    if (n > 0) done += static_cast<std::size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreNativeSearchReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#endif

bool write_store_session_report(
    const homebrew_tab::StoreSessionProbeResult &probe) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  char report[256];
  const int length = std::snprintf(
      report, sizeof(report),
      "pid=%d\ngeneration=%llu\nsandbox_listed=%d\nkfc_slots=%u\n"
      "config_openable=%d\nsession_openable=%d\n"
      "session_authenticated=%d\nprojection_valid=%d\n"
      "store_safe_bytes=%u\ninstall_enabled=0\n",
      getpid(), static_cast<unsigned long long>(g_probe_generation),
      probe.sandbox_listed, probe.kfc_slots, probe.config_openable,
      probe.session_openable, probe.authenticated, probe.projection_valid,
      probe.store_safe_bytes);
  if (length <= 0 || length >= static_cast<int>(sizeof(report))) return false;
  char tmp[] = "/user/data/KfcStoreProbe/session-probe.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < static_cast<size_t>(length)) {
    const ssize_t n = write(fd, report + done,
                            static_cast<size_t>(length) - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreSessionReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}

#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
bool consume_store_session_paths_request() {
  static constexpr char expected[] = "KFC_SESSION_PATHS\n";
  const int fd = open(kStoreSessionPathsRequest, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat info{};
  char bytes[sizeof(expected) - 1]{};
  const bool valid = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
      info.st_size == static_cast<off_t>(sizeof(bytes)) &&
      read(fd, bytes, sizeof(bytes)) == static_cast<ssize_t>(sizeof(bytes)) &&
      std::memcmp(bytes, expected, sizeof(bytes)) == 0;
  (void)close(fd);
  return valid && unlink(kStoreSessionPathsRequest) == 0;
}

bool write_store_session_paths_report(
    const homebrew_tab::StoreSessionPathProbe &probe) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  const std::string report = "pid=" + std::to_string(getpid()) + "\n" +
      "generation=" + std::to_string(g_probe_generation) + "\n" +
      homebrew_tab::store_session_path_report(probe);
  if (report.size() < 32 || report.size() > 1200) return false;
  char tmp[] = "/user/data/KfcStoreProbe/session-paths.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < report.size()) {
    const ssize_t n = write(fd, report.data() + done, report.size() - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreSessionPathsReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#if defined(HBT_STORE_NATIVE_FOCUS_PROBE) && HBT_STORE_NATIVE_FOCUS_PROBE
// One-shot, generation-bound request supplied by the diagnostic operator.
// A Store script cannot label its own foreground phase.
int consume_store_native_focus_phase_request(unsigned expected_phase) {
  const int fd = open(kStoreNativeFocusRequest, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return 0;
  struct stat info{};
  char bytes[80]{};
  bool valid = false;
  if (fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
      info.st_size > 0 && info.st_size < static_cast<off_t>(sizeof(bytes))) {
    const ssize_t got = read(fd, bytes, static_cast<size_t>(info.st_size));
    valid = got == info.st_size &&
        homebrew_tab::store_native_focus_phase_request(
            std::string_view(bytes, static_cast<size_t>(got)),
            g_probe_generation, static_cast<std::uint8_t>(expected_phase));
  }
  (void)close(fd);
  if (unlink(kStoreNativeFocusRequest) != 0) return 2;
  return valid ? 1 : 2;
}

homebrew_tab::StoreNativeFocusCounts *focus_window(
    homebrew_tab::StoreNativeFocusWindows &windows, unsigned phase) {
  switch (phase) {
    case 1: return &windows.home_before;
    case 2: return &windows.store_catalog;
    case 3: return &windows.store_detail;
    case 4: return &windows.home_after;
    case 5: return &windows.other_rnps;
    default: return nullptr;
  }
}

#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
using ScenePins = homebrew_tab::MonoPinnedObjectSet<MonoObject, 9>;
using AppPin = homebrew_tab::MonoPinnedObjectSet<MonoObject, 1>;

bool allow_worker_managed_store_scene_walk() {
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
  static const bool allowed = []() {
    StoreSystemSwVersion version{};
    return sceKernelGetProsperoSystemSwVersion(&version) == 0 &&
        homebrew_tab::allow_worker_managed_store_scene_walk(version.version);
  }();
  return allowed;
#else
  // Existing 13.20 builds do not compile the cross-firmware path.
  return true;
#endif
}

struct StoreNativeSceneSample {
  // 0=ok, 1=API missing, 2=method shape, 3=managed exception,
  // 4=null scene, 5=invalid/oversize scene text.
  unsigned status = 1;
  std::string shown;
  std::string name;
  std::string ancestry;
  std::string nearest_app_scene;
  // 0=ended at root, 1=field/type absent, 2=cycle/depth limit,
  // 3=managed exception or invalid parent text.
  unsigned ancestry_status = 1;
};

bool scene_getter_shape(MonoMethod *method, bool expect_static) {
  if (!method) return false;
  MonoMethodSignature *signature = g_mono.method_signature(method);
  if (!signature || g_mono.param_count(signature) != 0) return false;
  std::uint32_t implementation_flags = 0;
  const bool is_static =
      (g_mono.method_flags(method, &implementation_flags) & 0x0010u) != 0;
  return is_static == expect_static &&
      type_name(g_mono.return_type(signature)) != "System.Void";
}

std::string scene_text(MonoString *managed) {
  if (!managed) return {};
  AppPin string_pin(g_mono.gchandle_new, g_mono.gchandle_get_target,
                    g_mono.gchandle_free);
  MonoObject *pinned = string_pin.pin(reinterpret_cast<MonoObject *>(managed));
  if (!pinned) return {};
  char *utf8 = g_mono.utf8(reinterpret_cast<MonoString *>(pinned));
  if (!utf8) return {};
  const size_t length = strnlen(utf8, 97);
  bool valid = length > 0 && length <= 96;
  for (size_t i = 0; valid && i < length; ++i) {
    const unsigned char ch = static_cast<unsigned char>(utf8[i]);
    if (ch < 0x20 || ch > 0x7e || ch == '|' || ch == '=') valid = false;
  }
  std::string result = valid ? std::string(utf8, length) : std::string();
  g_mono.free(utf8);
  return result;
}

void sample_scene_ancestry(ScenePins &scenes,
                           StoreNativeSceneSample &sample) {
  for (unsigned depth = 0; depth < 8; ++depth) {
    MonoObject *current = scenes.at(depth);
    if (!current) { sample.ancestry_status = 3; return; }
    MonoClass *klass = g_mono.object_class(current);
    MonoClassField *field = nullptr;
    for (unsigned base = 0; klass && base < 16; ++base) {
      field = g_mono.field(klass, "superScene");
      if (field) break;
      klass = g_mono.parent(klass);
    }
    if (!field) { sample.ancestry_status = 1; return; }
    const std::string field_type = type_name(g_mono.field_type(field));
    if (field_type.find("Scene") == std::string::npos &&
        field_type != "System.Object") {
      sample.ancestry_status = 1;
      return;
    }
    MonoObject *up = nullptr;
    g_mono.field_value(current, field, &up);
    if (!up) { sample.ancestry_status = 0; return; }
    if (scenes.contains(up)) { sample.ancestry_status = 2; return; }
    up = scenes.pin(up);
    if (!up) { sample.ancestry_status = 3; return; }
    MonoObject *exception = nullptr;
    MonoString *managed = g_mono.object_to_string(up, &exception);
    if (exception) { sample.ancestry_status = 3; return; }
    const std::string shown = scene_text(managed);
    if (shown.empty()) { sample.ancestry_status = 3; return; }
    if (sample.nearest_app_scene.empty() &&
        shown.ends_with(" : AppScene"))
      sample.nearest_app_scene = shown;
    if (!sample.ancestry.empty()) sample.ancestry += ">";
    sample.ancestry += shown;
  }
  sample.ancestry_status = 2;
}

StoreNativeSceneSample sample_store_native_scene() {
  StoreNativeSceneSample sample{};
  if (!allow_worker_managed_store_scene_walk()) return sample;
  if (!g_mono.object_to_string || !g_mono.attach || !g_root ||
      !g_mono.gchandle_new || !g_mono.gchandle_get_target ||
      !g_mono.gchandle_free ||
      !g_mono.attach(g_root)) return sample;
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  MonoClass *application = pui ?
      g_mono.klass(pui, "Sce.PlayStation.PUI", "Application") : nullptr;
  if (!application) return sample;
  MonoMethod *instance = g_mono.method(application, "get_Instance", 0);
  MonoMethod *focused =
      g_mono.method(application, "get_FocusActiveScene", 0);
  if (!scene_getter_shape(instance, true) ||
      !scene_getter_shape(focused, false)) {
    sample.status = 2;
    return sample;
  }
  MonoObject *exception = nullptr;
  MonoObject *app = g_mono.invoke(instance, nullptr, nullptr, &exception);
  if (exception) { sample.status = 3; return sample; }
  if (!app) { sample.status = 4; return sample; }
  AppPin app_pin(g_mono.gchandle_new, g_mono.gchandle_get_target,
                 g_mono.gchandle_free);
  app = app_pin.pin(app);
  if (!app) return sample;
  MonoObject *scene = g_mono.invoke(focused, app, nullptr, &exception);
  if (exception) { sample.status = 3; return sample; }
  if (!scene) { sample.status = 4; return sample; }
  ScenePins scenes(g_mono.gchandle_new, g_mono.gchandle_get_target,
                   g_mono.gchandle_free);
  scene = scenes.pin(scene);
  if (!scene) return sample;
  MonoString *shown = g_mono.object_to_string(scene, &exception);
  if (exception) { sample.status = 3; return sample; }
  sample.shown = scene_text(shown);
  if (sample.shown.ends_with(" : AppScene"))
    sample.nearest_app_scene = sample.shown;
  MonoClass *scene_class = g_mono.object_class(scene);
  MonoMethod *name = scene_class ? g_mono.method(scene_class, "get_Name", 0)
                                 : nullptr;
  if (name && scene_getter_shape(name, false) &&
      type_name(g_mono.return_type(g_mono.method_signature(name))) ==
          "System.String") {
    exception = nullptr;
    MonoObject *value = g_mono.invoke(name, scene, nullptr, &exception);
    if (!exception && value)
      sample.name = scene_text(reinterpret_cast<MonoString *>(value));
  }
  sample_scene_ancestry(scenes, sample);
  sample.status = sample.shown.empty() ? 5 : 0;
  return sample;
}

// Only the existing ShellUI worker and RunScript callers may invoke this
// managed PUI scene walk. The dedicated install dispatcher consumes a fresh
// native snapshot published by this worker instead.
[[maybe_unused]] bool read_current_nearest_app_scene(std::string &out) {
  if (!allow_worker_managed_store_scene_walk()) {
    out.clear();
    return false;
  }
  // The Store worker publishes scene snapshots while RunScript may inspect
  // focus during bundle startup. Refuse a concurrent read without waiting on
  // the other thread: a managed getter might need the UI thread to progress.
  static std::mutex scene_read_mutex;
  std::unique_lock<std::mutex> scene_lock(scene_read_mutex,
                                          std::try_to_lock);
  if (!scene_lock.owns_lock()) return false;
  out.clear();
  if (!g_mono.object_to_string || !g_mono.attach || !g_mono.thread_current ||
      !g_mono.detach || !g_root || !g_mono.gchandle_new ||
      !g_mono.gchandle_get_target || !g_mono.gchandle_free) return false;
  // The existing ShellUI worker is already attached. RunScript may also be
  // attached; detach only if this read attached it.
  struct ThreadGuard {
    MonoThread *thread;
    bool owned;
    ~ThreadGuard() {
      if (owned && thread) g_mono.detach(thread);
    }
  } guard{g_mono.thread_current(), false};
  if (!guard.thread) {
    guard.thread = g_mono.attach(g_root);
    guard.owned = guard.thread != nullptr;
  }
  if (!guard.thread) return false;
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  MonoClass *application = pui ?
      g_mono.klass(pui, "Sce.PlayStation.PUI", "Application") : nullptr;
  if (!application) return false;
  MonoMethod *instance = g_mono.method(application, "get_Instance", 0);
  MonoMethod *focused =
      g_mono.method(application, "get_FocusActiveScene", 0);
  if (!scene_getter_shape(instance, true) ||
      !scene_getter_shape(focused, false)) return false;
  MonoObject *exception = nullptr;
  MonoObject *app = g_mono.invoke(instance, nullptr, nullptr, &exception);
  if (exception || !app) return false;
  AppPin app_pin(g_mono.gchandle_new, g_mono.gchandle_get_target,
                 g_mono.gchandle_free);
  app = app_pin.pin(app);
  if (!app) return false;
  MonoObject *scene = g_mono.invoke(focused, app, nullptr, &exception);
  if (exception || !scene) return false;
  ScenePins scenes(g_mono.gchandle_new, g_mono.gchandle_get_target,
                   g_mono.gchandle_free);
  if (!scenes.pin(scene)) return false;
  for (unsigned depth = 0; depth < 9; ++depth) {
    scene = scenes.at(depth);
    if (!scene) return false;
    exception = nullptr;
    MonoString *managed = g_mono.object_to_string(scene, &exception);
    if (exception) return false;
    const std::string shown = scene_text(managed);
    if (shown.empty()) return false;
    if (shown.ends_with(" : AppScene")) {
      out = shown;
      return true;
    }
    if (depth == 8) return false;
    MonoClass *klass = g_mono.object_class(scene);
    MonoClassField *field = nullptr;
    for (unsigned base = 0; klass && base < 16; ++base) {
      field = g_mono.field(klass, "superScene");
      if (field) break;
      klass = g_mono.parent(klass);
    }
    if (!field) return false;
    const std::string field_type = type_name(g_mono.field_type(field));
    if (field_type.find("Scene") == std::string::npos &&
        field_type != "System.Object") return false;
    MonoObject *up = nullptr;
    g_mono.field_value(scene, field, &up);
    if (!up) return false;
    if (scenes.contains(up) || !scenes.pin(up)) return false;
  }
  return false;
}

#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
class StoreNativeSceneReaderPs5 final :
    public homebrew_tab::StoreNativeSceneReader {
public:
  bool read_nearest_app_scene(std::string &scene) override {
    return read_current_nearest_app_scene(scene);
  }
};
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
int current_install_scene_code() {
  std::string scene;
  if (!read_current_nearest_app_scene(scene)) return 0;
  if (homebrew_tab::classify_store_native_scene(scene) ==
      homebrew_tab::StoreNativeSceneKind::store) return 1;
  if (scene == "Render.NPXS40002 : AppScene") return 2;
  if (scene == "Render.NPXS40071 : AppScene") return 3;
  return 4;
}
#endif
#endif

using SceneWindows = std::array<std::array<StoreNativeSceneSample, 3>, 5>;

bool write_store_native_scene_report(const SceneWindows &windows,
                                     unsigned completed, unsigned active,
                                     unsigned settle, unsigned samples,
                                     unsigned rejected) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  std::string body = "pid=" + std::to_string(getpid()) + "\n" +
      "generation=" + std::to_string(g_probe_generation) + "\n" +
      "completed=" + std::to_string(completed) + "\n" +
      "next_phase=" + std::to_string(completed < 5 ? completed + 1 : 0) +
      "\nactive=" + std::to_string(active) + "\n" +
      "settle=" + std::to_string(settle) + "\n" +
      "samples=" + std::to_string(samples) + "\n" +
      "rejected_requests=" + std::to_string(rejected) + "\n";
  for (unsigned phase = 0; phase < 5; ++phase) {
    for (unsigned index = 0; index < 3; ++index) {
      if (phase + 1 > completed && phase + 1 != active) continue;
      if (phase + 1 == active && index >= samples) continue;
      const auto &item = windows[phase][index];
      body += "phase" + std::to_string(phase + 1) + "_sample" +
          std::to_string(index + 1) + "=" + std::to_string(item.status) +
          "|" + item.shown + "|" + item.name + "|" +
          std::to_string(static_cast<unsigned>(
              homebrew_tab::classify_store_native_scene(item.shown))) + "|" +
          std::to_string(item.ancestry_status) + "|" +
          (index == 0 ? item.ancestry : std::string()) + "\n";
    }
  }
  unsigned assessment = 0; // 0=incomplete, 1=failed, 2=separated
  if (completed == 5) {
    assessment = 2;
    for (unsigned phase = 0; phase < 5; ++phase)
      for (const auto &item : windows[phase]) {
        const auto kind = homebrew_tab::classify_store_native_scene(item.shown);
        const bool expect_store = phase == 1 || phase == 2;
        if (item.status != 0 || (kind == homebrew_tab::StoreNativeSceneKind::store)
                != expect_store) assessment = 1;
      }
  }
  body += "assessment=" + std::to_string(assessment) +
      "\ninstall_enabled=0\n";
  if (body.size() > 8192) return false;
  char tmp[] = "/user/data/KfcStoreProbe/scene.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < body.size()) {
    const ssize_t n = write(fd, body.data() + done, body.size() - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreNativeSceneReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif

void append_focus_counts(std::string &body, const char *name,
                         const homebrew_tab::StoreNativeFocusCounts &counts) {
  body += name;
  body += '=';
  for (std::uint32_t value : {counts.unavailable, counts.invalid_app_mapping,
       counts.aliased_app_mapping, counts.store_candidate, counts.home,
       counts.other}) {
    if (body.back() != '=') body += ',';
    body += std::to_string(value);
  }
  body += '\n';
}

bool write_store_native_focus_report(
    const homebrew_tab::StoreNativeFocusWindows &windows,
    const homebrew_tab::StoreNativeFocusRelationWindows &relation,
    unsigned completed, unsigned active, unsigned settle, unsigned samples,
    unsigned rejected) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  std::string body = "pid=" + std::to_string(getpid()) + "\n" +
      "generation=" + std::to_string(g_probe_generation) + "\n" +
      "completed=" + std::to_string(completed) + "\n" +
      "next_phase=" + std::to_string(completed < 5 ? completed + 1 : 0) +
      "\nactive=" + std::to_string(active) + "\n" +
      "settle=" + std::to_string(settle) + "\n" +
      "samples=" + std::to_string(samples) + "\n" +
      "rejected_requests=" + std::to_string(rejected) + "\n" +
      "assessment=" + std::to_string(static_cast<unsigned>(
          homebrew_tab::assess_store_native_focus_windows(windows))) + "\n" +
      "relation_assessment=" + std::to_string(static_cast<unsigned>(
          homebrew_tab::assess_store_native_focus_relation(relation))) + "\n" +
      "first48_assessment=" + std::to_string(static_cast<unsigned>(
          homebrew_tab::assess_store_native_focus_prefix_relation(
              relation, homebrew_tab::StoreNativeFocusBuffer::first))) + "\n" +
      "second48_assessment=" + std::to_string(static_cast<unsigned>(
          homebrew_tab::assess_store_native_focus_prefix_relation(
              relation, homebrew_tab::StoreNativeFocusBuffer::second))) + "\n";
  append_focus_counts(body, "home_before", windows.home_before);
  append_focus_counts(body, "store_catalog", windows.store_catalog);
  append_focus_counts(body, "store_detail", windows.store_detail);
  append_focus_counts(body, "home_after", windows.home_after);
  append_focus_counts(body, "other_rnps", windows.other_rnps);
  body += "install_enabled=0\n";
  if (body.size() > 1024) return false;
  char tmp[] = "/user/data/KfcStoreProbe/focus.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  size_t done = 0;
  while (ok && done < body.size()) {
    const ssize_t n = write(fd, body.data() + done, body.size() - done);
    if (n > 0) done += static_cast<size_t>(n);
    else if (n < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreNativeFocusReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif
#endif

#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
bool write_store_search_report() {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
  std::string snapshot;
  {
    std::lock_guard<std::mutex> lock(g_store_search_probe_mutex);
    snapshot = g_store_search_probe_report;
  }
  const std::string body =
      "executor_seen=" + std::to_string(
          g_store_search_executor_seen.load(std::memory_order_acquire)) +
      "\nprobe_installed=" + std::to_string(
          g_store_search_probe_installed.load(std::memory_order_acquire)) +
      "\n" + (snapshot.empty() ? "" : "shape=" + snapshot + "\n");
  char tmp[] = "/user/data/KfcStoreProbe/search-transport.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < body.size()) {
    const ssize_t count = write(fd, body.data() + done, body.size() - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  if (ok) ok = fsync(fd) == 0;
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreSearchReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif

#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE && \
    (!defined(HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH) || !HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH)
// The operator submits this exact, generation-bound file after reviewing the
// numeric Home/Store/detail/modal/other-app samples from this one ELF run.
// It is never accepted from a Store script or an old ShellUI generation.
int consume_store_ui_scene_enable_request() {
  struct stat directory{};
  if (lstat(kStoreProbeDir, &directory) != 0)
    return errno == ENOENT ? 0 : 2;
  if (!S_ISDIR(directory.st_mode) || S_ISLNK(directory.st_mode)) return 2;
  struct stat before{};
  if (lstat(kStoreUiSceneEnableRequest, &before) != 0)
    return errno == ENOENT ? 0 : 2;
  if (!S_ISREG(before.st_mode) || S_ISLNK(before.st_mode) ||
      before.st_size <= 0 || before.st_size >= 96) return 2;
  const int fd = open(kStoreUiSceneEnableRequest, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return 2;
  // A previous 10.20 ShellUI core showed close(2) is unsafe. If a standard
  // descriptor was vacant, leave this one open and permanently reject this
  // generation rather than ever closing fd 0, 1, or 2.
  if (fd <= 2) return 3;
  struct stat opened{};
  char bytes[96]{};
  bool valid = fstat(fd, &opened) == 0 && S_ISREG(opened.st_mode) &&
      opened.st_dev == before.st_dev && opened.st_ino == before.st_ino &&
      opened.st_size == before.st_size;
  std::size_t done = 0;
  while (valid && done < static_cast<std::size_t>(opened.st_size)) {
    const ssize_t count = read(fd, bytes + done,
        static_cast<std::size_t>(opened.st_size) - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else valid = false;
  }
  struct stat current{};
  valid = valid && lstat(kStoreUiSceneEnableRequest, &current) == 0 &&
      S_ISREG(current.st_mode) && !S_ISLNK(current.st_mode) &&
      current.st_dev == opened.st_dev && current.st_ino == opened.st_ino &&
      current.st_size == opened.st_size &&
      homebrew_tab::store_ui_scene_enable_request(
          std::string_view(bytes, done),
          static_cast<std::uint32_t>(getpid()), g_probe_generation);
  if (close(fd) != 0) valid = false;
  if (unlink(kStoreUiSceneEnableRequest) != 0) valid = false;
  return valid ? 1 : 2;
}
#endif

bool write_store_ui_update_probe_report(std::uint64_t now_ms) {
  if (mkdir(kStoreProbeDir, 0755) < 0 && errno != EEXIST) return false;
  struct stat dir{};
  if (lstat(kStoreProbeDir, &dir) != 0 || !S_ISDIR(dir.st_mode) ||
      S_ISLNK(dir.st_mode)) return false;
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  const std::uint32_t latch_status =
      g_store_ui_install_latch_status.load(std::memory_order_acquire);
#else
  const std::uint32_t latch_status = 0;
#endif
  const auto report = homebrew_tab::store_ui_update_probe_report(
      static_cast<std::uint32_t>(getpid()), g_probe_generation,
      g_store_ui_update_firmware, now_ms,
      g_store_ui_update_probe.snapshot(), latch_status);
  if (report.empty() || report.size() > 1024) return false;
  char tmp[] = "/user/data/KfcStoreProbe/ui-scene.txt.XXXXXX";
  const int fd = mkstemp(tmp);
  if (fd < 0) return false;
  if (fd <= 2) {
    // As above, do not close a protected standard descriptor in ShellUI.
    (void)unlink(tmp);
    return false;
  }
  bool ok = fchmod(fd, 0644) == 0;
  std::size_t done = 0;
  while (ok && done < report.size()) {
    const ssize_t count = write(fd, report.data() + done,
                                report.size() - done);
    if (count > 0) done += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else ok = false;
  }
  // Keep this periodic scene snapshot atomic without a forced SSD flush.
  ok = close(fd) == 0 && ok;
  if (ok) ok = rename(tmp, kStoreUiUpdateReport) == 0;
  if (!ok) (void)unlink(tmp);
  return ok;
}
#endif

#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
bool standalone_launcher_report_proves_exit() {
  constexpr const char *path =
      "/user/data/HomebrewTabRuntime/launcher-stage.txt";
  const int fd = open(path, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat file{};
  if (fstat(fd, &file) != 0 || !S_ISREG(file.st_mode) ||
      file.st_size <= 0 || file.st_size >= 256) {
    close(fd);
    return false;
  }
  char report[256] = {};
  std::size_t received = 0;
  while (received < static_cast<std::size_t>(file.st_size)) {
    const ssize_t count = read(fd, report + received,
                               static_cast<std::size_t>(file.st_size) - received);
    if (count > 0) received += static_cast<std::size_t>(count);
    else if (count < 0 && errno == EINTR) continue;
    else break;
  }
  close(fd);
  if (received != static_cast<std::size_t>(file.st_size)) return false;
  long launcher_pid = 0;
  if (!homebrew_tab::store_launcher_report_matches_ready(
          report, static_cast<long>(getpid()), g_probe_generation,
          &launcher_pid))
    return false;
  // A ready report is written just before the outer ELF returns. The
  // nested port-9021 load is safe only after that process has disappeared.
  return kill(static_cast<pid_t>(launcher_pid), 0) < 0 && errno == ESRCH;
}
#endif

void keep_alive(bool allow_store_helper = false,
                bool fast_broker_helper = false) {
  (void)allow_store_helper;
  (void)fast_broker_helper;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("worker_enter");
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
  uint64_t last_scan = monotonic_ms();
#endif
  uint64_t last_probe_write = 0;
  uint32_t last_probe_count = 0, last_shape_count = 0;
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
  std::uint64_t last_ui_update_report_ms = 0;
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
  bool search_report_written = false;
  unsigned search_report_revision = 0;
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  const uint64_t helper_start_clock = allow_store_helper ? monotonic_ms() : 0;
  const uint64_t helper_start_due_ms =
      homebrew_tab::store_helper_start_due_ms(helper_start_clock,
                                               fast_broker_helper);
  bool helper_start_attempted = false;
  bool standalone_loader_unwound = false;
  unsigned helper_launch_attempts = 0;
  uint64_t last_account_refresh_ms = helper_start_clock;
  bool last_account_signed_in = false;
  homebrew_tab::StoreResidentResult last_account_result =
      homebrew_tab::StoreResidentResult::unavailable;
  homebrew_tab::StoreAccountState last_account_state =
      homebrew_tab::StoreAccountState::signed_out;
  std::string last_account_console_id;
  uint64_t last_helper_retry_ms = 0;
#if defined(HBT_STORE_AVAILABILITY_NOTIFICATIONS) && HBT_STORE_AVAILABILITY_NOTIFICATIONS
  uint64_t install_debug_store_seen_ms = 0;
  std::string install_debug_last_wait;
#endif
  homebrew_tab::StoreResidentHelperLiveness helper_liveness;
  homebrew_tab::Ps5StoreResidentIo periodic_io;
  homebrew_tab::StorePeriodicResidentReader periodic_reader(periodic_io);
  uint64_t last_visual_refresh_ms = 0;
  uint64_t last_visual_report_ms = 0;
  uint64_t last_queue_refresh_ms = 0;
  homebrew_tab::StoreResidentStatus last_helper_status;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("worker_reader_ready");
#endif
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
  homebrew_tab::StoreLiveVisualLoopbackListener visual_listener(
      g_store_live_visual);
  uint64_t last_visual_listener_start_ms = 0;
#endif
  bool cta_report_written = false;
  unsigned cta_report_revision = 0;
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
  bool openurl_report_written = false;
  unsigned openurl_report_revision = 0;
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
  bool system_nav_shape_report_written = false;
  unsigned system_nav_shape_report_revision = 0;
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  // Installer teardown joins its dispatcher. Bound only this adapter's
  // helper exchange so a stalled local read fails closed promptly.
  homebrew_tab::Ps5StoreResidentIo direct_install_io(10);
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  auto &direct_install_foreground = g_store_ui_scene_foreground;
  auto *direct_install_dispatch_foreground = &g_store_ui_scene_foreground;
#else
  StoreNativeSceneReaderPs5 direct_install_scene_reader;
  homebrew_tab::StoreExactSceneForeground direct_install_foreground(
      direct_install_scene_reader, true);
  homebrew_tab::StoreRecentSceneForeground direct_install_dispatch_scene;
  auto *direct_install_dispatch_foreground = &direct_install_dispatch_scene;
#endif
  homebrew_tab::Ps5StoreImePlatform direct_install_ime;
  homebrew_tab::StoreInstallImeConsent direct_install_consent(
      direct_install_ime);
  homebrew_tab::StoreInstallRuntimeCoordinator direct_install(
      direct_install_io, direct_install_foreground, direct_install_consent,
      g_store_install_bridge, g_store_press_channel,
      direct_install_dispatch_foreground);
  bool direct_install_key_exhausted = false;
  class DirectInstallLoginLifecycle final :
      public homebrew_tab::StoreLoginHelperLifecycle {
  public:
    explicit DirectInstallLoginLifecycle(
        homebrew_tab::StoreInstallRuntimeCoordinator &owner,
        bool &key_exhausted) : owner_(owner),
            key_exhausted_(key_exhausted) {}
    void before_helper_stop() noexcept override {
      clear_ui();
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
      g_store_ui_scene_foreground.invalidate();
#endif
      owner_.before_helper_stop();
      key_exhausted_ = true;
    }
    void after_helper_launch(
        homebrew_tab::StoreResidentLaunchKeyResult result,
        std::array<std::uint8_t, 32> &candidate) noexcept override {
      clear_ui();
      owner_.after_helper_launch(result, candidate);
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
      if (g_store_ui_install_latch_status.load(std::memory_order_acquire) == 1 &&
          result != homebrew_tab::StoreResidentLaunchKeyResult::failed &&
          g_store_ui_update_probe.snapshot().hook_status ==
              homebrew_tab::StoreUiUpdateHookStatus::armed &&
          g_store_ui_update_probe.snapshot().scene_metadata_status ==
              homebrew_tab::StoreUiSceneStatus::ok)
        g_store_ui_scene_foreground.arm(g_probe_generation);
#endif
      key_exhausted_ = false;
      g_store_install_private_key_ready.store(
          owner_.private_key_pending(),
          std::memory_order_release);
    }
  private:
    void clear_ui() noexcept {
      g_store_install_ui_epoch.store(0, std::memory_order_release);
      std::lock_guard<std::mutex> lock(g_store_install_ui_scripts_mutex);
      g_store_install_ui_scripts = {};
      g_store_install_private_key_ready.store(false,
                                              std::memory_order_release);
    }
    homebrew_tab::StoreInstallRuntimeCoordinator &owner_;
    bool &key_exhausted_;
  } direct_install_lifecycle(direct_install, direct_install_key_exhausted);
  auto ensure_helper_for_worker = [&](homebrew_tab::StoreResidentIo &io) {
    std::array<std::uint8_t, 32> candidate{};
    const auto result =
        homebrew_tab::ensure_store_resident_helper_with_private_key(
            io, candidate);
    direct_install_lifecycle.after_helper_launch(result, candidate);
    return result != homebrew_tab::StoreResidentLaunchKeyResult::failed;
  };
  std::uint64_t last_direct_install_attempt_ms = 0;
  std::uint64_t last_direct_install_reconcile_ms = 0;
  std::uint64_t last_direct_install_report_ms = 0;
  std::uint64_t pending_install_observer_ready_epoch = 0;
  std::uint64_t pending_install_observer_ready_since_ms = 0;
#else
  auto ensure_helper_for_worker = [](homebrew_tab::StoreResidentIo &io) {
    return ensure_store_resident_helper_for_shell(io);
  };
#endif
  kfc::store_broker::Ps5HttpClient login_http;
  homebrew_tab::BrokerStoreLoginTransport login_transport(
      login_http, g_store_origin);
  homebrew_tab::Ps5StoreImePlatform login_ime;
  homebrew_tab::NativeStoreLoginPrompt login_prompt(login_ime);
  homebrew_tab::Ps5StoreResidentIo login_io;
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  homebrew_tab::Ps5StoreLoginHelperRuntime login_runtime(
      &direct_install_lifecycle);
#else
  homebrew_tab::Ps5StoreLoginHelperRuntime login_runtime;
#endif
  homebrew_tab::NativeStoreLoginHelperAdopter login_adopter(
      login_io, login_runtime);
  homebrew_tab::PrivateStoreLoginVault login_vault(
      login_adopter, "/user/data/KfcStoreRuntime");
  homebrew_tab::StoreNativeLogin native_login(
      login_prompt, login_transport, login_vault);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("worker_login_ready");
#endif
#if (defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION) || \
    (defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) || \
    (defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE)
  std::array<char, 37> active_login_detail{};
#endif
  homebrew_tab::StoreLiveVisualLoopbackListener login_status_listener(
      g_store_live_visual);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("worker_listener_ready");
#endif
  uint64_t last_login_status_listener_start_ms = 0;
  uint64_t last_login_action_ms = 0;
  uint64_t last_login_report_ms = 0;
  unsigned login_status_listener_starts = 0;
  unsigned login_status_listener_requests = 0;
  unsigned login_status_listener_served = 0;
  unsigned login_status_listener_rejected = 0;
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  bool last_install_status_signed_in = false;
  bool last_install_status_scene = false;
#endif
  auto login_status_listener_last_result =
      homebrew_tab::StoreLiveVisualLoopbackResult::disabled;
  homebrew_tab::StoreNativeSearch native_search(login_prompt);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("worker_search_ready");
#endif
  homebrew_tab::StoreLoginState last_login_state = native_login.state();
  homebrew_tab::StoreSearchState last_search_state = native_search.state();
  unsigned last_login_revision = 0;
  unsigned last_search_revision = 0;
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
  unsigned search_probe_revision = 0;
  unsigned search_probe_attempts = 0;
  uint64_t search_probe_started_ms = 0;
#endif
  bool login_report_written = false;
  bool search_report_written_native = false;
  bool login_account_refreshed = false;
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
  homebrew_tab::StoreSearchLoopbackListener search_listener;
  std::string search_action_executor_name;
  std::string search_request_nonce;
  auto clear_search_request_nonce = [&search_request_nonce]() {
    volatile char *bytes = search_request_nonce.empty() ? nullptr :
        search_request_nonce.data();
    for (std::size_t i = 0; i < search_request_nonce.size(); ++i)
      bytes[i] = 0;
    search_request_nonce.clear();
  };
#endif
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
  uint64_t search_ready_started_ms = 0;
#endif
#endif
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
#if defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
  auto ensure_helper_for_worker = [](homebrew_tab::StoreResidentIo &io) {
    return ensure_store_resident_helper_for_shell(io);
  };
#endif
  std::string live_account_status_json;
  auto current_store_account_script = [&](
      const homebrew_tab::StoreResidentAccount &account) {
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    const bool confirmed_sign_out =
        native_login.state() == homebrew_tab::StoreLoginState::signed_out &&
        (account.result != homebrew_tab::StoreResidentResult::ready ||
         account.state == homebrew_tab::StoreAccountState::signed_out);
    live_account_status_json =
        store_account_status_json(account, confirmed_sign_out);
    return store_account_script(account, confirmed_sign_out);
#else
    live_account_status_json = store_account_status_json(account);
    return store_account_script(account);
#endif
  };
  auto publish_store_account = [
      &current_store_account_script, &last_account_signed_in,
      &last_account_result, &last_account_state,
      &last_account_console_id, &live_account_status_json,
      &last_visual_refresh_ms,
      &last_queue_refresh_ms, &last_helper_status, &periodic_reader
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      , &direct_install
#endif
      ](
      const homebrew_tab::StoreResidentAccount &account) {
    // The helper may have restarted or changed this console's account while
    // older public reads were still in flight. Drop those replies before the
    // new account state can be served to the mounted Store.
    const bool account_epoch_changed =
        account.result != last_account_result ||
        (account.result == homebrew_tab::StoreResidentResult::ready &&
         (account.state != last_account_state ||
          account.console_id != last_account_console_id));
    if (account_epoch_changed) {
      g_store_account_epoch.fetch_add(1, std::memory_order_acq_rel);
      periodic_reader.advance_generation();
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.invalidate_account_snapshot();
#endif
      last_visual_refresh_ms = 0;
      last_queue_refresh_ms = 0;
      last_helper_status = {};
    }
    last_account_result = account.result;
    last_account_state = account.state;
    last_account_console_id = account.console_id;
    const std::string next = current_store_account_script(account);
    const std::string next_public =
        "globalThis.__kfcStoreAccountStateV1=" +
        live_account_status_json + ";";
    {
      std::lock_guard<std::mutex> lock(g_store_account_mutex);
      g_store_account_js = next;
      g_store_account_public_js = next_public.size() <= 256 ? next_public :
          "globalThis.__kfcStoreAccountStateV1={state:'error'};";
      g_store_account_public_epoch =
          g_store_account_epoch.load(std::memory_order_acquire);
    }
    last_account_signed_in =
        account.result == homebrew_tab::StoreResidentResult::ready &&
        account.state == homebrew_tab::StoreAccountState::signed_in;
    if (!last_account_signed_in) {
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.invalidate_account_snapshot();
#endif
    }
    if (account_epoch_changed || !last_account_signed_in) {
      // A later approval or account switch must not expose the previous
      // account's queue while its first fresh auxiliary read is pending.
      last_queue_refresh_ms = 0;
      {
        std::lock_guard<std::mutex> lock(g_store_queue_mutex);
        g_store_queue_js = "globalThis.__kfcStoreQueueStateV1=null;";
        g_store_queue_public_json = "null";
        g_store_queue_public_epoch = 0;
        g_store_queue_revision.fetch_add(1, std::memory_order_release);
      }
      {
        std::lock_guard<std::mutex> lock(g_store_saved_mutex);
        g_store_saved_js = "globalThis.__kfcStoreSavedStateV1=null;";
        g_store_saved_public_json = "null";
        g_store_saved_public_epoch = 0;
      }
    }
    g_store_account_fetch_result.store(static_cast<int>(account.result),
                                       std::memory_order_release);
    g_store_account_fetch_state.store(
        account.result == homebrew_tab::StoreResidentResult::ready ?
            static_cast<unsigned>(account.state) : 4u,
        std::memory_order_release);
    const unsigned revision =
        g_store_account_fetch_revision.fetch_add(1,
            std::memory_order_acq_rel) + 1;
    if (account.result == homebrew_tab::StoreResidentResult::ready)
      g_store_account_fetch_ready_revision.store(revision,
                                                std::memory_order_release);
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    g_store_login_revision.fetch_add(1, std::memory_order_release);
#endif
  };
#endif
  bool probe_written = false, probe_final = false;
  bool shape_final_written = false;
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  bool store_executor_write_attempted = false;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  unsigned visual_samples_written = 0;
  bool visual_canary_written = false;
  bool visual_final_written = false;
  bool visual_store_seen_written = false;
#endif
  bool executor_names_written = false;
  uint32_t last_names_revision = 0;
  uint64_t last_session_probe_ms = 0;
  homebrew_tab::StoreSessionProbeResult last_session_probe{};
  bool session_report_written = false;
  bool session_probe_complete = false;
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
  bool session_path_probe_complete = false;
#endif
#if defined(HBT_STORE_NATIVE_FOCUS_PROBE) && HBT_STORE_NATIVE_FOCUS_PROBE
  homebrew_tab::StoreNativeFocusWindows focus_windows{};
  homebrew_tab::StoreNativeFocusRelationWindows focus_relation_windows{};
  unsigned focus_completed = 0, focus_active = 0;
  unsigned focus_settle = 0, focus_samples = 0, focus_rejected = 0;
  bool focus_report_written = false;
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
  SceneWindows scene_windows{};
  bool scene_report_written = false;
#endif
#endif
#endif
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  uint64_t last_keep_alive_slow_ms = 0;
#endif
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  bool first_candidate_loop = true;
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
  unsigned published_queue_revision = ~0u;
  auto poll_login_status_listener = [&] {
    if (!login_status_listener.active() ||
        !login_status_listener.has_pending_client()) return;
    login_status_listener.set_form_status(native_login.form_status());
    if (!live_account_status_json.empty())
      login_status_listener.set_account_state_json(live_account_status_json);
    std::string public_queue_json;
    unsigned queue_revision = 0;
    {
      std::lock_guard<std::mutex> lock(g_store_queue_mutex);
      queue_revision = g_store_queue_revision.load(std::memory_order_relaxed);
      if (queue_revision != published_queue_revision)
        public_queue_json = g_store_queue_public_json;
    }
    if (queue_revision != published_queue_revision) {
      login_status_listener.set_queue_state_json(std::move(public_queue_json));
      published_queue_revision = queue_revision;
    }
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
    bool install_signed_in = false;
    {
      std::lock_guard<std::mutex> lock(g_store_account_mutex);
      install_signed_in = g_store_account_js.find("state:'signed_in'") !=
          std::string::npos;
    }
    last_install_status_signed_in = install_signed_in;
    last_install_status_scene =
        direct_install_foreground.is_current_store();
    login_status_listener.set_install_status_json(
        direct_install.status_only_json(install_signed_in,
            last_install_status_scene));
    const auto arm_epoch = g_store_install_ui_epoch.load(
        std::memory_order_acquire);
    login_status_listener.set_install_arm_available(
        install_signed_in && last_install_status_scene &&
        direct_install.observer_arm_delivery_ready(arm_epoch));
#endif
    login_status_listener_last_result =
        login_status_listener.poll_once(monotonic_ms());
    if (login_status_listener_last_result !=
            homebrew_tab::StoreLiveVisualLoopbackResult::waiting &&
        login_status_listener_last_result !=
            homebrew_tab::StoreLiveVisualLoopbackResult::disabled &&
        login_status_listener_requests < 0xffffffffu)
      ++login_status_listener_requests;
    if (login_status_listener_last_result ==
            homebrew_tab::StoreLiveVisualLoopbackResult::served &&
        login_status_listener_served < 0xffffffffu)
      ++login_status_listener_served;
    if (login_status_listener_last_result ==
            homebrew_tab::StoreLiveVisualLoopbackResult::rejected &&
        login_status_listener_rejected < 0xffffffffu)
      ++login_status_listener_rejected;
    // poll_once stops on a socket error. Keep the boot-scoped nonce; the
    // next listener start restores the endpoint mounted Store JS is using.
  };
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  homebrew_tab::StoreLiveVisualLoopbackListener runtime_public_listener(
      g_store_live_visual);
  std::uint64_t last_runtime_public_start_ms = 0;
  auto update_runtime_public_listener = [&] {
    if (!runtime_public_listener.active()) return;
    runtime_public_listener.set_account_state_json(
        live_account_status_json.empty() ? "{\"state\":\"error\"}" :
        live_account_status_json);
    const unsigned epoch =
        g_store_account_epoch.load(std::memory_order_acquire);
    std::string queue_json = "null", saved_json = "null";
    if (last_account_signed_in) {
      {
        std::lock_guard<std::mutex> lock(g_store_queue_mutex);
        if (g_store_queue_public_epoch == epoch)
          queue_json = g_store_queue_public_json;
      }
      {
        std::lock_guard<std::mutex> lock(g_store_saved_mutex);
        if (g_store_saved_public_epoch == epoch)
          saved_json = g_store_saved_public_json;
      }
    }
    runtime_public_listener.set_queue_state_json(std::move(queue_json));
    runtime_public_listener.set_saved_state_json(std::move(saved_json));
#if defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
    // The nonce-bound endpoint carries display status. Native admission
    // remains with the coordinator and the physical Store scene checks.
    const bool install_signed_in = last_account_signed_in &&
        live_account_status_json.find("\"state\":\"signed_in\"") !=
            std::string::npos;
    const bool current_store_scene =
        direct_install_foreground.is_current_store();
    runtime_public_listener.set_install_status_json(
        direct_install.status_only_json(install_signed_in,
                                        current_store_scene));
    const auto arm_epoch = g_store_install_ui_epoch.load(
        std::memory_order_acquire);
    const bool arm_ready = install_signed_in && current_store_scene &&
        direct_install.observer_arm_delivery_ready(arm_epoch);
    if (arm_ready) {
      std::string arm_json;
      {
        std::lock_guard<std::mutex> lock(g_store_install_ui_scripts_mutex);
        if (g_store_install_ui_scripts.epoch == arm_epoch)
          arm_json = g_store_install_ui_scripts.observer_arm_json;
      }
      runtime_public_listener.set_install_arm_json(std::move(arm_json));
    }
    runtime_public_listener.set_install_arm_available(arm_ready);
#endif
  };
  auto poll_runtime_public_listener = [&](std::uint64_t now_ms) {
    if (!runtime_public_listener.active() ||
        !runtime_public_listener.has_pending_client()) return;
    // Compute Install display status and arm material only after a client is
    // waiting, using a fresh UI-thread scene challenge for this response.
    update_runtime_public_listener();
    const auto batch = runtime_public_listener.drain_public_burst(now_ms);
    if (batch.served)
      g_runtime_public_poll_served.fetch_add(batch.served,
                                             std::memory_order_relaxed);
    if (batch.rejected)
      g_runtime_public_poll_rejected.fetch_add(batch.rejected,
                                               std::memory_order_relaxed);
    g_runtime_public_listener_active.store(runtime_public_listener.active(),
                                           std::memory_order_release);
  };
#endif
  for (;;) {
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop)
      write_ten20_startup_breadcrumb("worker_loop_enter");
#endif
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
    // Publish a native AppScene sample from the existing ShellUI worker. The
    // dedicated install dispatcher reads only this <=500 ms snapshot; it must
    // not invoke managed PUI APIs while the Store action callback is active.
    usleep(250000);
#if !defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) || !HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
    direct_install_dispatch_scene.publish_from_reader(
        direct_install_scene_reader);
#endif
    const uint64_t keep_alive_now = monotonic_ms();
    if (keep_alive_now && last_keep_alive_slow_ms &&
        keep_alive_now >= last_keep_alive_slow_ms &&
        keep_alive_now - last_keep_alive_slow_ms < 1000) {
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL && \
    defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      // Serve queued local account/install status reads on the 250 ms tick.
      // The native status is refreshed here, while the heavier worker tasks
      // keep their one-second cadence below.
      poll_login_status_listener();
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
      // The runtime family shares one loopback port for public account,
      // install-arm, and install-status reads. Drain a bounded burst on each
      // 250 ms tick while preserving the next native scene sample.
      poll_runtime_public_listener(keep_alive_now);
#endif
      continue;
    }
    last_keep_alive_slow_ms = keep_alive_now;
#else
    sleep(1);
#endif
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE && \
    defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
    if (g_kfchen_run_method) poll_kfchen_broker(getpid());
#endif
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop)
      write_ten20_startup_breadcrumb("worker_loop_wake");
#endif
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
#if defined(HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE) && HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
    const auto latch_state = g_store_ui_install_latch_status.load(
        std::memory_order_acquire);
    if (latch_state != 1 && latch_state != 3) {
#if defined(HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH) && HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH
      const auto scene = g_store_ui_update_probe.snapshot();
      if (homebrew_tab::store_ui_scene_auto_latch_ready(scene,
              g_store_ui_hook_generation.load(std::memory_order_acquire),
              g_probe_generation)) {
        g_store_ui_scene_foreground.arm(g_probe_generation);
        g_store_ui_install_latch_status.store(1,
                                             std::memory_order_release);
      }
#else
      const int request = consume_store_ui_scene_enable_request();
      if (request == 1) {
        const auto scene = g_store_ui_update_probe.snapshot();
        const bool shape_ready = scene.hook_status ==
                homebrew_tab::StoreUiUpdateHookStatus::armed &&
            scene.scene_metadata_status ==
                homebrew_tab::StoreUiSceneStatus::ok;
        const bool phases_seen = scene.scene_store_main > 0 &&
            scene.scene_store_detail > 0 && scene.scene_modal_leaf > 0 &&
            scene.scene_home_app > 0 && scene.scene_other_app > 0;
        if (shape_ready && phases_seen && g_probe_generation) {
          g_store_ui_scene_foreground.arm(g_probe_generation);
          g_store_ui_install_latch_status.store(1,
                                               std::memory_order_release);
        } else {
          g_store_ui_install_latch_status.store(2,
                                               std::memory_order_release);
        }
      } else if (request == 2) {
        g_store_ui_install_latch_status.store(2,
                                             std::memory_order_release);
      } else if (request == 3) {
        g_store_ui_install_latch_status.store(3,
                                             std::memory_order_release);
      }
#endif
    }
#endif
    const std::uint64_t ui_update_now_ms = monotonic_ms();
    if (ui_update_now_ms &&
        (!last_ui_update_report_ms ||
         (ui_update_now_ms >= last_ui_update_report_ms &&
          ui_update_now_ms - last_ui_update_report_ms >= 5000)) &&
        write_store_ui_update_probe_report(ui_update_now_ms))
      last_ui_update_report_ms = ui_update_now_ms;
#endif
#if defined(HBT_STORE_NATIVE_FOCUS_PROBE) && HBT_STORE_NATIVE_FOCUS_PROBE
    bool focus_changed = !focus_report_written;
    if (!focus_active && focus_completed < 5) {
      const int request = consume_store_native_focus_phase_request(
          focus_completed + 1);
      if (request == 1) {
        focus_active = focus_completed + 1;
        focus_settle = 0;
        focus_samples = 0;
        focus_changed = true;
      } else if (request == 2) {
        if (focus_rejected < 65535) ++focus_rejected;
        focus_changed = true;
      }
    }
    if (focus_active) {
      if (focus_settle < 2) {
        ++focus_settle;
      } else if (auto *window = focus_window(focus_windows, focus_active)) {
        const auto native_sample = homebrew_tab::sample_store_native_focus_ps5();
        homebrew_tab::count_store_native_focus(
            *window, homebrew_tab::classify_store_native_focus(native_sample));
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
        scene_windows[focus_active - 1][focus_samples] =
            sample_store_native_scene();
#endif
        if (auto *slot = homebrew_tab::store_native_focus_relation_slot(
                focus_relation_windows, focus_active, focus_samples))
          *slot = native_sample;
        if (++focus_samples == 3) {
          focus_completed = focus_active;
          focus_active = 0;
          focus_settle = 0;
          focus_samples = 0;
        }
      }
      focus_changed = true;
    }
    if (focus_changed && write_store_native_focus_report(
            focus_windows, focus_relation_windows, focus_completed,
            focus_active, focus_settle,
            focus_samples, focus_rejected))
      focus_report_written = true;
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
    if ((focus_changed || !scene_report_written) &&
        write_store_native_scene_report(
            scene_windows, focus_completed, focus_active, focus_settle,
            focus_samples, focus_rejected))
      scene_report_written = true;
#endif
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
    const uint64_t account_now = monotonic_ms();
    const bool standalone_launcher_exited = !fast_broker_helper &&
        !helper_start_attempted && helper_start_clock &&
        account_now >= helper_start_clock + 2000u &&
        account_now < helper_start_due_ms &&
        standalone_launcher_report_proves_exit();
    standalone_loader_unwound |= standalone_launcher_exited;
    const bool helper_launch_due_now = homebrew_tab::store_helper_can_start(
        account_now, helper_start_clock, fast_broker_helper,
        standalone_loader_unwound);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop)
      write_ten20_startup_breadcrumb("worker_account_tick");
#endif
    if (!helper_start_attempted && helper_launch_due_now) {
      // Start the embedded helper only after both mandatory detours and the
      // marker are live. The delay lets the outer port-9021 load unwind.
      helper_start_attempted = true;
      ++helper_launch_attempts;
      last_helper_retry_ms = account_now;
      periodic_reader.advance_generation();
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.invalidate_account_snapshot();
#endif
      g_store_helper_launch_attempted.store(true, std::memory_order_release);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_net_start");
#endif
      (void)sceNetCtlInit();
      (void)sceNetInit();
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_net_done");
#endif
      homebrew_tab::Ps5StoreResidentIo helper_io;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_ensure_start");
#endif
      const bool helper_ready = ensure_helper_for_worker(helper_io);
      g_store_helper_control_ready.store(helper_ready,
                                         std::memory_order_release);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_ensure_done",
                                    helper_ready ? 1u : 0u);
      write_ten20_startup_breadcrumb("helper_account_fetch_start");
#endif
      const auto helper_account =
          homebrew_tab::fetch_store_account_state(helper_io);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_account_fetch_done",
          static_cast<unsigned>(helper_account.result));
#endif
      publish_store_account(helper_account);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.observe_account_snapshot(
          helper_account, std::chrono::steady_clock::now());
#endif
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_account_publish_done");
#endif
      last_account_refresh_ms = monotonic_ms();
      (void)write_store_visual_report(g_store_visual_load,
                                      g_store_visual_bytes);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("helper_visual_report_done");
#endif
    }
    if (helper_start_attempted && account_now &&
        !g_store_helper_control_ready.load(std::memory_order_acquire) &&
        account_now >= last_helper_retry_ms &&
        account_now - last_helper_retry_ms >=
            homebrew_tab::store_helper_retry_ms(
                fast_broker_helper || standalone_loader_unwound,
                homebrew_tab::store_resident_helper_launch_pending(),
                helper_launch_attempts)) {
      last_helper_retry_ms = account_now;
      ++helper_launch_attempts;
      periodic_reader.advance_generation();
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.invalidate_account_snapshot();
#endif
      last_visual_refresh_ms = 0;
      last_queue_refresh_ms = 0;
      last_helper_status = {};
      homebrew_tab::Ps5StoreResidentIo helper_io;
      g_store_helper_control_ready.store(
          ensure_helper_for_worker(helper_io),
          std::memory_order_release);
    }
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
    if (helper_start_attempted && account_now &&
        g_store_helper_control_ready.load(std::memory_order_acquire) &&
        !visual_listener.active() &&
        (!last_visual_listener_start_ms ||
         (account_now >= last_visual_listener_start_ms &&
          account_now - last_visual_listener_start_ms >= 15000))) {
      last_visual_listener_start_ms = account_now;
      if (sodium_init() >= 0) {
        std::array<unsigned char, 16> random{};
        randombytes_buf(random.data(), random.size());
        char nonce[33]{};
        static constexpr char hex[] = "0123456789abcdef";
        for (std::size_t i = 0; i < random.size(); ++i) {
          nonce[2 * i] = hex[random[i] >> 4];
          nonce[2 * i + 1] = hex[random[i] & 15];
        }
        if (visual_listener.start(nonce, 19181)) {
          {
            std::lock_guard<std::mutex> lock(
                g_store_live_listener_nonce_mutex);
            std::memcpy(g_store_live_listener_nonce, nonce,
                        sizeof(g_store_live_listener_nonce));
          }
          g_store_live_listener_started.store(true,
                                              std::memory_order_release);
        } else
          g_store_live_listener_errors.fetch_add(1,
                                                 std::memory_order_relaxed);
        sodium_memzero(random.data(), random.size());
        sodium_memzero(nonce, sizeof(nonce));
      } else {
        g_store_live_listener_errors.fetch_add(1,
                                               std::memory_order_relaxed);
      }
    }
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop)
      write_ten20_startup_breadcrumb("worker_listener_tick");
#endif
    if (account_now &&
        !login_status_listener.active() &&
        (!last_login_status_listener_start_ms ||
         (account_now >= last_login_status_listener_start_ms &&
          account_now - last_login_status_listener_start_ms >= 15000))) {
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("login_listener_start");
#endif
      last_login_status_listener_start_ms = account_now;
      // The form status channel is local and does not need the resident
      // helper. Start it before the helper's deliberate launch delay so an
      // early Store entry can still receive field and error updates.
      (void)sceNetCtlInit();
      (void)sceNetInit();
      char status_nonce[33]{};
      {
        std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
        std::memcpy(status_nonce, g_store_login_status_nonce,
                    sizeof(status_nonce));
      }
      // This nonce is generated before the Store hook is committed. Reuse it
      // across listener restarts so a mounted Store observer can recover from
      // an early connection failure without a second RunScript or reboot.
      if (status_nonce[32] == 0 &&
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
          login_status_listener.start(status_nonce, 19182, true,
              [](const char *stage) {
                write_ten20_startup_breadcrumb(stage);
              })) {
#else
          login_status_listener.start(status_nonce, 19182, true)) {
#endif
          if (login_status_listener_starts < 0xffffffffu)
            ++login_status_listener_starts;
      }
      sodium_memzero(status_nonce, sizeof(status_nonce));
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      write_ten20_startup_breadcrumb("login_listener_done");
#endif
    }
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop)
      write_ten20_startup_breadcrumb("worker_listener_pass");
#endif
#endif
#if (defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION) || \
    (defined(HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) || \
    (defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE)
    std::array<char, 37> login_detail{};
    homebrew_tab::StoreAccountAction account_action =
        homebrew_tab::StoreAccountAction::sign_in;
    if (g_store_login_press_channel.take_recent(login_detail,
                                                account_action)) {
      if (account_action == homebrew_tab::StoreAccountAction::cancel_form) {
        // The nonce-bound Back marker may arrive after the account route has
        // already left the Store executor. Match the active detail, then abort
        // its IME and discard partial credentials before any busy gate.
        if (login_detail == active_login_detail && native_login.abandon_form()) {
          active_login_detail.fill(0);
          last_login_action_ms = account_now;
        }
      } else {
      // This flag is published only by the exact StoreExecutorPreludeGate
      // after a validated NPXS40047 RunScript. The display-name buffer is
      // intentionally not read across threads.
      const bool store_executor =
          g_store_executor_ready.load(std::memory_order_acquire);
      if (store_executor)
        g_store_login_executor_match.fetch_add(1,
                                                std::memory_order_relaxed);
      const unsigned action_revision =
          g_store_login_observer_arm_revision.load(
              std::memory_order_acquire);
      bool current_store_executor = false;
      {
        std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
        current_store_executor = g_store_search_executor_handle &&
            homebrew_tab::is_store_executor(g_store_search_executor_name);
      }
      const bool action_armed = action_revision != 0 &&
          current_store_executor &&
          g_store_login_observer_arm_eval.load(
              std::memory_order_acquire) == 1 &&
          action_revision ==
              g_store_search_executor_revision.load(
                  std::memory_order_acquire);
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
      const bool overlay_ready = action_armed &&
          homebrew_tab::store_overlay_ready_for_native_action(
              g_store_search_executor_revision.load(
                  std::memory_order_acquire),
              g_store_search_ready_revision.load(std::memory_order_acquire),
              g_store_login_observer_arm_eval.load(
                  std::memory_order_acquire));
#else
      // The nonce-bound exact Store login-category request is the login
      // trigger. It
      // does not grant install permission or require worker EvalScript.
      const bool overlay_ready = action_armed;
#endif
      // The helper's first launch may use the port-9021 loader. Do not let
      // an unusually early Store press bypass the post-load delay above.
      // A preexisting, responsive helper can be used immediately.
      const bool helper_ready_for_login =
          g_store_helper_control_ready.load(std::memory_order_acquire);
      const bool helper_launch_due_for_login = helper_launch_due_now;
      if ((helper_ready_for_login || helper_launch_due_for_login) &&
          store_executor && overlay_ready &&
          native_search.state() != homebrew_tab::StoreSearchState::keyboard &&
          native_search.state() != homebrew_tab::StoreSearchState::ready &&
          g_store_login_origin_ready.load(std::memory_order_acquire)) {
        if (!helper_ready_for_login &&
            homebrew_tab::store_account_action_requires_live_account(
                account_action)) {
          (void)sceNetCtlInit();
          (void)sceNetInit();
          helper_start_attempted = true;
          ++helper_launch_attempts;
          g_store_helper_launch_attempted.store(true,
                                                 std::memory_order_release);
          periodic_reader.advance_generation();
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
          direct_install.invalidate_account_snapshot();
#endif
          g_store_helper_control_ready.store(
              ensure_helper_for_worker(login_io),
              std::memory_order_release);
        }
        const bool form_continuation =
            homebrew_tab::store_account_action_is_form_continuation(
                account_action);
        const bool registering =
            account_action == homebrew_tab::StoreAccountAction::register_password ||
            account_action == homebrew_tab::StoreAccountAction::register_confirm ||
            account_action == homebrew_tab::StoreAccountAction::register_submit;
        bool account_action_started = false;
        bool action_allowed = !native_login.busy() &&
            (!form_continuation || native_login.can_continue_form(
                g_store_origin, registering));
        if (action_allowed &&
            (helper_ready_for_login ||
             homebrew_tab::store_account_action_requires_live_account(
                 account_action))) {
          const auto account =
              homebrew_tab::fetch_store_account_state(login_io);
          if (account.result == homebrew_tab::StoreResidentResult::ready ||
              homebrew_tab::store_account_action_requires_live_account(
                  account_action))
            action_allowed = homebrew_tab::store_account_action_allowed(
                account_action, account, native_login.state());
        }
        if (action_allowed) {
          if (account_action == homebrew_tab::StoreAccountAction::sign_out)
            account_action_started = native_login.sign_out_after_verified_store_action(
                g_store_origin, true);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::register_account)
            account_action_started =
                native_login.begin_registration_after_verified_store_action(
                    g_store_origin, true);
          else if (account_action == homebrew_tab::StoreAccountAction::sign_in)
            account_action_started = native_login.begin_after_verified_store_action(
                g_store_origin, true);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::sign_in_password)
            account_action_started =
                native_login.edit_password_after_verified_store_action(
                    g_store_origin, true, false);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::register_password)
            account_action_started =
                native_login.edit_password_after_verified_store_action(
                    g_store_origin, true, true);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::register_confirm)
            account_action_started =
                native_login.edit_confirmation_after_verified_store_action(
                    g_store_origin, true);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::sign_in_submit)
            account_action_started =
                native_login.submit_after_verified_store_action(
                    g_store_origin, true, false);
          else if (account_action ==
                   homebrew_tab::StoreAccountAction::register_submit)
            account_action_started =
                native_login.submit_after_verified_store_action(
                    g_store_origin, true, true);
        }
        if (account_action_started) {
          periodic_reader.advance_generation();
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
          direct_install.invalidate_account_snapshot();
#endif
          active_login_detail = login_detail;
          g_store_login_press_accepted.fetch_add(1,
                                                  std::memory_order_relaxed);
          login_account_refreshed = false;
          last_login_action_ms = account_now;
        }
      }
      }
      g_store_login_revision.fetch_add(1, std::memory_order_release);
    }
    native_login.tick();
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    poll_login_status_listener();
#endif
    const auto refresh_due = homebrew_tab::store_periodic_refresh_due(
        helper_start_attempted, account_now, last_visual_refresh_ms,
        last_account_refresh_ms, last_account_signed_in);
    // The resident helper can block on a backend round trip. A separate
    // reader fetches validated public data; this worker owns all PUI calls,
    // mounted Store publications, native login, and install coordination.
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
    const bool account_action_busy = native_login.busy();
#else
    const bool account_action_busy = false;
#endif
    if (!account_action_busy && refresh_due.account &&
        periodic_reader.request(homebrew_tab::StorePeriodicReadKind::account))
      last_account_refresh_ms = account_now;
    if (!account_action_busy && refresh_due.visual &&
        periodic_reader.request(homebrew_tab::StorePeriodicReadKind::projection))
      last_visual_refresh_ms = account_now;
    if (!account_action_busy &&
        homebrew_tab::store_account_auxiliary_refresh_due(
            helper_start_attempted, last_account_signed_in, account_now,
            last_queue_refresh_ms)) {
      const bool queued = periodic_reader.request(
          homebrew_tab::StorePeriodicReadKind::queue);
      const bool saved = periodic_reader.request(
          homebrew_tab::StorePeriodicReadKind::saved);
      if (queued || saved) last_queue_refresh_ms = account_now;
    }
    homebrew_tab::StorePeriodicReadResult periodic_result;
    while (periodic_reader.take(periodic_result)) {
      switch (periodic_result.kind) {
      case homebrew_tab::StorePeriodicReadKind::account: {
      const auto &account = periodic_result.account;
      if (helper_liveness.account_result(account.result,
              g_store_helper_control_ready.load(std::memory_order_acquire))) {
        // Expiry closes the helper's listener after 30 minutes. The worker's
        // normal retry will launch a fresh, nonce-bound helper and key.
        g_store_helper_control_ready.store(false,
                                           std::memory_order_release);
      }
      publish_store_account(account);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      direct_install.observe_account_snapshot(
          account, periodic_result.completed_at);
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      // The helper may need a backend round trip. Serve a waiting local
      // account-status request immediately after publishing its new state.
      poll_login_status_listener();
#endif
      break;
      }
      case homebrew_tab::StorePeriodicReadKind::projection: {
      auto &projection = periodic_result.projection;
      helper_liveness.other_result(projection.result);
      g_store_live_fetch_result = static_cast<int>(projection.result);
      homebrew_tab::StoreVisualLoad live_load =
          homebrew_tab::StoreVisualLoad::resident_unavailable;
      if (projection.result == homebrew_tab::StoreResidentResult::ready) {
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
        live_load = visual_listener.publish_validated(
#else
        live_load = g_store_live_visual.publish(
#endif
            projection.projection, projection.category_id,
            projection.product_count, monotonic_ms());
      }
      if (live_load == homebrew_tab::StoreVisualLoad::ready) {
        g_store_resident_projection_valid = true;
        g_store_resident_product_count = projection.product_count;
        g_store_resident_category_id = std::move(projection.category_id);
        g_store_visual_bytes = projection.projection.size();
        g_store_visual_ready = true;
        g_store_helper_control_ready.store(true, std::memory_order_release);
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
        if (g_store_launch_notification.catalog_ready())
          send_store_launch_notification("KFC Store: Catalog ready.");
#endif
      } else {
        // The Store may only use a recent successful live reply. A failed,
        // oversized, or unsafe reply immediately revokes the prior catalog.
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
        visual_listener.invalidate();
#else
        g_store_live_visual.invalidate();
#endif
        g_store_resident_projection_valid = false;
        g_store_resident_product_count = 0;
        g_store_resident_category_id.clear();
        g_store_visual_bytes = 0;
        g_store_visual_ready = false;
        // A rejected catalog does not imply that the resident helper died.
        // Retrying an already-running helper would lose its private launch key.
        // Native install activation performs its own fresh authenticated
        // projection check before it can use that key.
      }
      g_store_visual_load = live_load;
      g_store_live_load_result = static_cast<int>(live_load);
      ++g_store_live_refresh_revision;
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      poll_login_status_listener();
#endif
      if (!last_visual_report_ms || account_now - last_visual_report_ms >= 10000 ||
          live_load != homebrew_tab::StoreVisualLoad::ready) {
        last_visual_report_ms = account_now;
        (void)write_store_visual_report(live_load, g_store_visual_bytes);
      }
      break;
      }
      case homebrew_tab::StorePeriodicReadKind::queue: {
      const auto &queue = periodic_result.queue;
      const std::string next = queue.result ==
          homebrew_tab::StoreResidentResult::ready ?
          "globalThis.__kfcStoreQueueStateV1=" + queue.json + ";" :
          "globalThis.__kfcStoreQueueStateV1=null;";
      {
        std::lock_guard<std::mutex> lock(g_store_queue_mutex);
        g_store_queue_js = next;
        g_store_queue_public_json = queue.result ==
            homebrew_tab::StoreResidentResult::ready ? queue.json : "null";
        g_store_queue_public_epoch =
            queue.result == homebrew_tab::StoreResidentResult::ready &&
                    last_account_signed_in ?
                g_store_account_epoch.load(std::memory_order_acquire) : 0;
        g_store_queue_revision.fetch_add(1, std::memory_order_release);
      }
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      poll_login_status_listener();
#endif
      break;
      }
      case homebrew_tab::StorePeriodicReadKind::saved: {
      const auto &saved = periodic_result.saved;
      const std::string saved_next = saved.result ==
          homebrew_tab::StoreResidentResult::ready ?
          "globalThis.__kfcStoreSavedStateV1=" + saved.json + ";" :
          "globalThis.__kfcStoreSavedStateV1=null;";
      {
        std::lock_guard<std::mutex> lock(g_store_saved_mutex);
        g_store_saved_js = saved_next;
        g_store_saved_public_json = saved.result ==
            homebrew_tab::StoreResidentResult::ready ? saved.json : "null";
        g_store_saved_public_epoch =
            saved.result == homebrew_tab::StoreResidentResult::ready &&
                    last_account_signed_in ?
                g_store_account_epoch.load(std::memory_order_acquire) : 0;
      }
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      poll_login_status_listener();
#endif
      break;
      }
      case homebrew_tab::StorePeriodicReadKind::status:
        last_helper_status = std::move(periodic_result.status);
        break;
      }
    }
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK
    if (visual_listener.active()) {
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      visual_listener.set_form_status(native_login.form_status());
#endif
      const auto result = visual_listener.poll_once(monotonic_ms());
      switch (result) {
      case homebrew_tab::StoreLiveVisualLoopbackResult::served:
        g_store_live_listener_served.fetch_add(1,
                                               std::memory_order_relaxed);
        break;
      case homebrew_tab::StoreLiveVisualLoopbackResult::unchanged:
        g_store_live_listener_unchanged.fetch_add(1,
                                                 std::memory_order_relaxed);
        break;
      case homebrew_tab::StoreLiveVisualLoopbackResult::preflight:
        g_store_live_listener_preflight.fetch_add(1,
                                                 std::memory_order_relaxed);
        break;
      case homebrew_tab::StoreLiveVisualLoopbackResult::unavailable:
        g_store_live_listener_unavailable.fetch_add(1,
                                                   std::memory_order_relaxed);
        break;
      case homebrew_tab::StoreLiveVisualLoopbackResult::rejected:
        g_store_live_listener_rejected.fetch_add(1,
                                                std::memory_order_relaxed);
        g_store_live_listener_last_reject.store(
            visual_listener.last_reject_reason(), std::memory_order_relaxed);
        break;
      case homebrew_tab::StoreLiveVisualLoopbackResult::io_error:
        g_store_live_listener_errors.fetch_add(1,
                                              std::memory_order_relaxed);
        {
          std::lock_guard<std::mutex> lock(g_store_live_listener_nonce_mutex);
          sodium_memzero(g_store_live_listener_nonce,
                         sizeof(g_store_live_listener_nonce));
        }
        g_store_live_listener_started.store(false,
                                            std::memory_order_release);
        break;
      default: break;
      }
    }
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    if (g_runtime_public_account_signed_in.exchange(last_account_signed_in,
            std::memory_order_acq_rel) != last_account_signed_in)
      g_runtime_family_revision.fetch_add(1, std::memory_order_release);
    if (!runtime_public_listener.active() && account_now &&
        g_runtime_public_nonce_ready.load(std::memory_order_acquire) &&
        (!last_runtime_public_start_ms ||
         (account_now >= last_runtime_public_start_ms &&
          account_now - last_runtime_public_start_ms >= 15000))) {
      last_runtime_public_start_ms = account_now;
      (void)sceNetCtlInit();
      (void)sceNetInit();
      char nonce[33]{};
      {
        std::lock_guard<std::mutex> lock(g_runtime_public_nonce_mutex);
        std::memcpy(nonce, g_runtime_public_nonce, sizeof(nonce));
      }
      (void)runtime_public_listener.start(nonce, 19183, true, nullptr, true);
      sodium_memzero(nonce, sizeof(nonce));
    }
    const bool public_listener_active = runtime_public_listener.active();
    if (g_runtime_public_listener_active.exchange(public_listener_active,
            std::memory_order_acq_rel) != public_listener_active)
      g_runtime_family_revision.fetch_add(1, std::memory_order_release);
    if (runtime_public_listener.active()) {
      poll_runtime_public_listener(account_now);
    }
#endif
    const unsigned next_cta_revision =
        g_store_cta_probe_revision.load(std::memory_order_acquire);
    if (g_store_executor_ready.load(std::memory_order_acquire) &&
        (!cta_report_written || next_cta_revision != cta_report_revision) &&
        write_store_cta_probe_report()) {
      cta_report_written = true;
      cta_report_revision = next_cta_revision;
    }
#if defined(HBT_STORE_SYSTEM_OPENURL_PROBE) && HBT_STORE_SYSTEM_OPENURL_PROBE
    const unsigned next_openurl_revision =
        g_store_system_openurl_revision.load(std::memory_order_acquire);
    if (g_store_executor_ready.load(std::memory_order_acquire) &&
        (!openurl_report_written ||
         next_openurl_revision != openurl_report_revision) &&
        write_store_system_openurl_report()) {
      openurl_report_written = true;
      openurl_report_revision = next_openurl_revision;
    }
#endif
#if defined(HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE) && HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
    const unsigned next_system_nav_shape_revision =
        g_store_system_nav_shape_revision.load(std::memory_order_acquire);
    if (g_store_executor_ready.load(std::memory_order_acquire) &&
        (!system_nav_shape_report_written || next_system_nav_shape_revision !=
         system_nav_shape_report_revision) &&
        write_store_system_navigation_shape_report()) {
      system_nav_shape_report_written = true;
      system_nav_shape_report_revision = next_system_nav_shape_revision;
    }
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
    const unsigned current_search_revision =
        g_store_search_executor_revision.load(std::memory_order_acquire);
    if (current_search_revision != search_probe_revision) {
      search_probe_revision = current_search_revision;
      search_probe_attempts = 0;
      search_probe_started_ms = 0;
    }
    const uint64_t search_probe_now = monotonic_ms();
    if (homebrew_tab::should_retry_store_probe(
            current_search_revision,
            g_store_search_probe_eligible_revision.load(
                std::memory_order_acquire),
            g_store_search_ready_revision.load(std::memory_order_acquire),
            search_probe_attempts, search_probe_started_ms,
            search_probe_now)) {
      if (!search_probe_started_ms)
        search_probe_started_ms = search_probe_now;
      ++search_probe_attempts;
      g_store_search_probe_attempts.store(search_probe_attempts,
                                          std::memory_order_release);
      homebrew_tab::StoreSearchEvalProbeStatus probe =
          homebrew_tab::StoreSearchEvalProbeStatus::unpinned_executor;
      {
        std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
        if (g_store_search_executor_handle &&
            g_mono.gchandle_get_target && g_mono.root &&
            g_mono.attach &&
            homebrew_tab::is_store_executor(
                g_store_search_executor_name)) {
          MonoDomain *domain = g_mono.root();
          if (domain && g_mono.attach(domain)) {
            MonoObject *pinned = g_mono.gchandle_get_target(
                g_store_search_executor_handle);
            g_store_search_probe_in_flight.store(true,
                                                 std::memory_order_release);
            probe = homebrew_tab::probe_store_search_worker_eval(
                g_mono, pinned, g_eval, g_store_search_executor_name,
                true, true);
            g_store_search_probe_in_flight.store(false,
                                                  std::memory_order_release);
          }
        }
      }
      g_store_search_worker_probe_status.store(static_cast<int>(probe),
                                                std::memory_order_release);
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
#endif
#if defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE
    if (g_store_search_press_channel.take_recent()) {
      std::string search_executor_name;
      {
        std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
        if (g_store_search_executor_handle)
          search_executor_name = g_store_search_executor_name;
      }
      const bool verified_store =
          g_store_search_worker_probe_marker.load(
              std::memory_order_acquire) &&
          g_store_search_worker_probe_status.load(
              std::memory_order_acquire) ==
              static_cast<int>(
                  homebrew_tab::StoreSearchEvalProbeStatus::invoked) &&
          homebrew_tab::store_overlay_ready_for_native_action(
              g_store_search_executor_revision.load(
                  std::memory_order_acquire),
              g_store_search_ready_revision.load(std::memory_order_acquire),
              g_store_search_observer_arm_eval.load(
                  std::memory_order_acquire));
      if (native_login.state() != homebrew_tab::StoreLoginState::username &&
          native_login.state() != homebrew_tab::StoreLoginState::password &&
          native_login.state() != homebrew_tab::StoreLoginState::confirm_password &&
          native_login.state() != homebrew_tab::StoreLoginState::exchanging &&
          native_search.begin_after_store_search_press(
              search_executor_name, verified_store, true))
        g_store_search_ime_open.fetch_add(1, std::memory_order_relaxed);
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
    native_search.tick();
    if (native_search.state() == homebrew_tab::StoreSearchState::ready) {
      if (!search_ready_started_ms) search_ready_started_ms = monotonic_ms();
      const bool current_probe =
          g_store_search_worker_probe_marker.load(
              std::memory_order_acquire) &&
          g_store_search_worker_probe_status.load(
              std::memory_order_acquire) ==
              static_cast<int>(
                  homebrew_tab::StoreSearchEvalProbeStatus::invoked);
      if (current_probe) {
        std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
        if (g_store_search_executor_handle &&
            g_mono.gchandle_get_target &&
            g_mono.root && g_mono.attach && g_mono.string_new &&
            g_mono.invoke && g_eval &&
            homebrew_tab::is_store_executor(
                g_store_search_executor_name)) {
          MonoDomain *domain = g_mono.root();
          if (domain && g_mono.attach(domain)) {
            MonoObject *pinned = g_mono.gchandle_get_target(
                g_store_search_executor_handle);
            if (pinned) {
              std::string script = native_search.take_submission_script(
                  g_store_search_executor_name);
              if (!script.empty()) {
                g_store_search_delivery_attempts.fetch_add(
                    1, std::memory_order_relaxed);
                void *args[2] = {
                    g_mono.string_new(domain, script.c_str()),
                    g_mono.string_new(domain,
                        "kfc-store-native-search-submit.js")};
                MonoObject *exception = nullptr;
                if (args[0] && args[1]) {
                  (void)g_mono.invoke(g_eval, pinned, args, &exception);
                  if (!exception)
                    g_store_search_delivery_success.fetch_add(
                        1, std::memory_order_relaxed);
                }
                volatile char *bytes = script.data();
                for (std::size_t i = 0; i < script.size(); ++i)
                  bytes[i] = 0;
                script.clear();
                g_store_search_revision.fetch_add(1,
                                                  std::memory_order_release);
              }
            }
          }
        }
      }
      const uint64_t search_now = monotonic_ms();
      if (native_search.state() == homebrew_tab::StoreSearchState::ready &&
          search_ready_started_ms && search_now &&
          search_now - search_ready_started_ms >= 10000)
        native_search.cancel();
    } else search_ready_started_ms = 0;
#endif
#if defined(HBT_STORE_NATIVE_SEARCH_MAILBOX) && HBT_STORE_NATIVE_SEARCH_MAILBOX
    const unsigned mailbox_revision =
        g_store_search_executor_revision.load(std::memory_order_acquire);
    std::uint32_t press_sequence = 0;
    std::string base_nonce;
    std::string executor_name;
    if (g_store_search_press_channel.take_recent(&press_sequence,
                                                  &base_nonce,
                                                  &executor_name)) {
      // The header Search icon can belong to an earlier, still-live Store
      // executor after a nested page launches another RunScript. The press
      // channel supplies that exact executor's nonce; the matching mailbox
      // client consumes the query in its own JS context.
      const bool action_armed =
          homebrew_tab::is_store_executor(executor_name) &&
          base_nonce.size() == 32;
      std::string request_nonce = action_armed ?
          homebrew_tab::store_search_request_nonce(base_nonce,
                                                   press_sequence) : "";
      if (!base_nonce.empty()) {
        volatile char *bytes = base_nonce.data();
        for (std::size_t i = 0; i < base_nonce.size(); ++i) bytes[i] = 0;
        base_nonce.clear();
      }
      if (!request_nonce.empty() &&
          native_login.state() != homebrew_tab::StoreLoginState::username &&
          native_login.state() != homebrew_tab::StoreLoginState::password &&
          native_login.state() != homebrew_tab::StoreLoginState::confirm_password &&
          native_login.state() != homebrew_tab::StoreLoginState::exchanging) {
        search_listener.stop();
        g_store_search_mailbox.disarm();
        native_search.cancel();
        if (native_search.begin_after_store_search_press(
                executor_name, true, true)) {
          // The Store starts polling as soon as the keyboard opens. Bind
          // before the user types so early reads return 204, not ECONNREFUSED.
          (void)sceNetInit();
          if (g_store_search_mailbox.arm(request_nonce) &&
              search_listener.start(g_store_search_mailbox, request_nonce,
                                    monotonic_ms(), 19180)) {
            search_action_executor_name = executor_name;
            search_request_nonce.swap(request_nonce);
            g_store_search_mailbox_action_revision.store(
                mailbox_revision, std::memory_order_release);
            g_store_search_ime_open.fetch_add(1,
                                              std::memory_order_relaxed);
            g_store_search_mailbox_listen_started.fetch_add(
                1, std::memory_order_relaxed);
          } else {
            g_store_search_mailbox_errors.fetch_add(
                1, std::memory_order_relaxed);
            search_listener.stop();
            g_store_search_mailbox.disarm();
            native_search.cancel();
          }
        }
      }
      if (!request_nonce.empty()) {
        volatile char *bytes = request_nonce.data();
        for (std::size_t i = 0; i < request_nonce.size(); ++i) bytes[i] = 0;
      }
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
    native_search.tick();
    if (native_search.state() == homebrew_tab::StoreSearchState::ready &&
        !search_request_nonce.empty()) {
      std::string query = native_search.take_mailbox_query(
          search_action_executor_name);
      const bool published = !query.empty() && search_listener.active() &&
          g_store_search_mailbox.publish(query);
      if (!query.empty()) {
        volatile char *bytes = query.data();
        for (std::size_t i = 0; i < query.size(); ++i) bytes[i] = 0;
        query.clear();
      }
      if (published) {
        g_store_search_mailbox_published.fetch_add(1,
                                                   std::memory_order_relaxed);
        g_store_search_delivery_attempts.fetch_add(1,
                                                    std::memory_order_relaxed);
      } else {
        g_store_search_mailbox_errors.fetch_add(1,
                                                std::memory_order_relaxed);
        search_listener.stop();
        g_store_search_mailbox.disarm();
        native_search.cancel();
      }
      search_action_executor_name.clear();
      clear_search_request_nonce();
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
    if ((native_search.state() == homebrew_tab::StoreSearchState::cancelled ||
         native_search.state() == homebrew_tab::StoreSearchState::failed) &&
        (!search_action_executor_name.empty() ||
         !search_request_nonce.empty() ||
         g_store_search_mailbox.has_pending())) {
      search_action_executor_name.clear();
      clear_search_request_nonce();
      search_listener.stop();
      g_store_search_mailbox.disarm();
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
    if (search_listener.active() && g_store_search_mailbox.acknowledged())
      search_listener.stop();
    if (search_listener.active()) {
      const auto result = search_listener.poll_once(monotonic_ms());
      if (result == homebrew_tab::StoreSearchLoopbackResult::served) {
        g_store_search_mailbox_served.fetch_add(1,
                                                std::memory_order_relaxed);
        g_store_search_delivery_success.fetch_add(1,
                                                   std::memory_order_relaxed);
      } else if (result ==
                 homebrew_tab::StoreSearchLoopbackResult::preflight) {
        g_store_search_mailbox_preflight.fetch_add(
            1, std::memory_order_relaxed);
      } else if (result ==
                 homebrew_tab::StoreSearchLoopbackResult::rejected) {
        g_store_search_mailbox_rejected.fetch_add(1,
                                                  std::memory_order_relaxed);
        g_store_search_mailbox_last_reject_reason.store(
            static_cast<unsigned>(search_listener.last_reject_reason()),
            std::memory_order_relaxed);
      } else if (result ==
                     homebrew_tab::StoreSearchLoopbackResult::expired ||
                 result == homebrew_tab::StoreSearchLoopbackResult::io_error) {
        g_store_search_mailbox_errors.fetch_add(1,
                                                std::memory_order_relaxed);
        if (result == homebrew_tab::StoreSearchLoopbackResult::io_error)
          g_store_search_mailbox_last_reject_reason.store(
              static_cast<unsigned>(search_listener.last_reject_reason()),
              std::memory_order_relaxed);
      }
      if (result != homebrew_tab::StoreSearchLoopbackResult::waiting)
        g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
#endif
    if (native_login.state() != last_login_state) {
      last_login_state = native_login.state();
      g_store_login_revision.fetch_add(1, std::memory_order_release);
    }
    if (native_search.state() != last_search_state) {
      last_search_state = native_search.state();
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
    if ((native_login.state() == homebrew_tab::StoreLoginState::signed_in ||
         native_login.state() == homebrew_tab::StoreLoginState::signed_out) &&
        !login_account_refreshed) {
      publish_store_account(
          homebrew_tab::fetch_store_account_state(login_io));
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      poll_login_status_listener();
#endif
      // Account refresh is separate from helper liveness. A transient account
      // reply must not trigger a relaunch of an already-running helper and
      // invalidate the private install key.
      login_account_refreshed = true;
      g_store_login_revision.fetch_add(1, std::memory_order_release);
    }
    const unsigned login_revision =
        g_store_login_revision.load(std::memory_order_acquire);
    const bool login_report_periodic = last_login_action_ms && account_now &&
        account_now >= last_login_action_ms &&
        account_now - last_login_action_ms <= 60000 &&
        (!last_login_report_ms ||
         (account_now >= last_login_report_ms &&
          account_now - last_login_report_ms >= 3000));
    if ((!login_report_written || login_revision != last_login_revision ||
         login_report_periodic) &&
        write_store_native_login_report(native_login.state(),
                                        native_login.telemetry(),
                                        native_login.form_status(),
                                        login_ime.diagnostic(),
                                        login_status_listener.active(),
                                        login_status_listener_starts,
                                        login_status_listener_requests,
                                        login_status_listener_served,
                                        login_status_listener_rejected,
                                        static_cast<unsigned>(
                                            login_status_listener_last_result),
                                        login_status_listener.last_reject_reason())) {
      login_report_written = true;
      last_login_revision = login_revision;
      last_login_report_ms = account_now;
    }
    const unsigned native_search_revision =
        g_store_search_revision.load(std::memory_order_acquire);
    if ((!search_report_written_native ||
         native_search_revision != last_search_revision) &&
        write_store_native_search_report(native_search.state())) {
      search_report_written_native = true;
      last_search_revision = native_search_revision;
    }
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
#if defined(HBT_STORE_AVAILABILITY_NOTIFICATIONS) && HBT_STORE_AVAILABILITY_NOTIFICATIONS
    // Diagnostic notices are emitted only by this worker. Store callbacks
    // keep their existing nonblocking path, and each notice is once per boot.
    if (g_store_helper_control_ready.load(std::memory_order_acquire) &&
        g_store_launch_notification.install_helper_ready())
      send_store_launch_notification("KFC Install: helper control ready.");
    if (!install_debug_store_seen_ms &&
        g_runtime_family_prelude_count.load(std::memory_order_acquire))
      install_debug_store_seen_ms = account_now;
#endif
    // The exact Store observer reports readiness from the UI thread only
    // after module #1457 is decorated. Focus can still be transitioning when
    // that marker arrives, so keep the verified epoch briefly and complete
    // the native scene check on this worker. A stale or replaced helper epoch
    // cannot make the current status ready.
    const auto observer_ready_epoch =
        g_store_install_observer_ready_epoch.exchange(
            0, std::memory_order_acq_rel);
    if (observer_ready_epoch) {
      pending_install_observer_ready_epoch = observer_ready_epoch;
      pending_install_observer_ready_since_ms = monotonic_ms();
    }
    const auto active_install_epoch =
        g_store_install_ui_epoch.load(std::memory_order_acquire);
    const auto observer_check_now = monotonic_ms();
    if (pending_install_observer_ready_epoch &&
        (pending_install_observer_ready_epoch != active_install_epoch ||
         observer_check_now < pending_install_observer_ready_since_ms ||
         observer_check_now - pending_install_observer_ready_since_ms > 15000)) {
      pending_install_observer_ready_epoch = 0;
      pending_install_observer_ready_since_ms = 0;
    }
    if (pending_install_observer_ready_epoch &&
        direct_install_foreground.is_current_store()) {
      direct_install.note_observer_ready(true);
      // Keep the pre-BGS "armed" display hint for the next Store executor.
      // A stored "ready" script could outlive the JS observer that produced
      // this marker; detailView checks the *current* observer before showing
      // Install. The native coordinator still records readiness for this
      // epoch, and terminal status is published after reconciliation.
      pending_install_observer_ready_epoch = 0;
      pending_install_observer_ready_since_ms = 0;
    }
    // Activation runs only after a fresh helper launch and native sign-in.
    // Its authenticated KFCQR and KFS2 checks still require the current
    // focused scene to be the original Store. A first Store open may finish
    // before this worker runs; the prepared observer catches the next open.
    if (helper_start_attempted &&
        g_store_helper_control_ready.load(std::memory_order_acquire) &&
        !direct_install_key_exhausted &&
        !g_store_install_ui_epoch.load(std::memory_order_acquire) &&
        account_now >= last_direct_install_attempt_ms &&
        (!last_direct_install_attempt_ms ||
         account_now - last_direct_install_attempt_ms >= 3000) &&
        direct_install_foreground.is_current_store()) {
      last_direct_install_attempt_ms = account_now;
      const auto account = homebrew_tab::fetch_store_account_state(
          direct_install_io);
      if (account.result == homebrew_tab::StoreResidentResult::ready &&
          account.state == homebrew_tab::StoreAccountState::signed_in) {
        std::string install_executor_name;
        {
          std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
          if (g_store_search_executor_handle &&
              homebrew_tab::is_store_executor(g_store_search_executor_name))
            install_executor_name = g_store_search_executor_name;
        }
        if (!install_executor_name.empty()) {
          homebrew_tab::StoreDeviceEnableEvidence evidence{};
          evidence.mode = KFC_DEVICE_INSTALL_MODE_SHAPE_AND_NATIVE_CONFIRM;
          evidence.native_confirmation_verified = true;
          evidence.native_store_foreground_verified = true;
          evidence.shape_mode_opted_in = true;
          g_store_install_activation_attempts.fetch_add(
              1, std::memory_order_release);
          const auto outcome = direct_install.activate(
              evidence, install_executor_name,
              homebrew_tab::StoreInstallActivationPolicy{true});
          const unsigned outcome_code = static_cast<unsigned>(outcome);
          g_store_install_activation_outcome.store(
              outcome_code, std::memory_order_release);
          if (outcome_code) {
            unsigned unset = 0;
            (void)g_store_install_first_activation_outcome.compare_exchange_strong(
                unset, outcome_code, std::memory_order_release,
                std::memory_order_relaxed);
          }
          const bool key_pending = direct_install.private_key_pending();
          g_store_install_private_key_ready.store(key_pending,
                                                  std::memory_order_release);
          if (!key_pending) direct_install_key_exhausted = true;
          if (outcome == homebrew_tab::StoreInstallActivationOutcome::ready) {
            const auto snapshot = direct_install.pre_bgs_snapshot();
            if (snapshot) {
              login_status_listener.set_install_arm_json(
                  snapshot.observer_arm_json);
              std::lock_guard<std::mutex> lock(
                  g_store_install_ui_scripts_mutex);
              g_store_install_ui_scripts.epoch = snapshot.bridge_epoch;
              g_store_install_ui_scripts.observer_arm_js =
                  snapshot.observer_arm_js;
              g_store_install_ui_scripts.observer_arm_json =
                  snapshot.observer_arm_json;
              g_store_install_ui_scripts.display_status_js =
                  snapshot.status_js;
              g_store_install_ui_epoch.store(snapshot.bridge_epoch,
                                             std::memory_order_release);
            }
          }
#if defined(HBT_STORE_AVAILABILITY_NOTIFICATIONS) && HBT_STORE_AVAILABILITY_NOTIFICATIONS
          if (outcome == homebrew_tab::StoreInstallActivationOutcome::ready) {
            if (g_store_launch_notification.install_activation_ready())
              send_store_launch_notification(
                  g_store_install_ui_epoch.load(std::memory_order_acquire)
                      ? "KFC Install: activation ready; UI bridge prepared."
                      : "KFC Install: activation ready; UI snapshot missing.");
          } else if (g_store_launch_notification.install_activation_result()) {
            char notice[160];
            std::snprintf(notice, sizeof(notice),
                          "KFC Install: activation %s (code %u).",
                          install_activation_outcome_label(outcome),
                          outcome_code);
            send_store_launch_notification(notice);
          }
#endif
        }
      }
    }
#if defined(HBT_STORE_AVAILABILITY_NOTIFICATIONS) && HBT_STORE_AVAILABILITY_NOTIFICATIONS
    // These indices follow the named install fields in the runtime-family
    // report: arm accepted=2, status accepted=5, native state=9,
    // native fresh=10, detail mounted=11. An accepted status can still say
    // unavailable or carry a stale value.
    const unsigned js_arm_accepted =
        g_runtime_family_install_values[2].load(std::memory_order_acquire);
    const unsigned js_status_accepted =
        g_runtime_family_install_values[5].load(std::memory_order_acquire);
    const unsigned js_native_state =
        g_runtime_family_install_values[9].load(std::memory_order_acquire);
    const unsigned js_native_fresh =
        g_runtime_family_install_values[10].load(std::memory_order_acquire);
    const bool install_status_resolved = js_status_accepted && js_native_fresh &&
        js_native_state >= 2 && js_native_state <= 7;
    if (js_arm_accepted && g_store_launch_notification.install_js_arm_ready())
      send_store_launch_notification("KFC Install: Store UI arm accepted.");
    if (js_status_accepted &&
        g_store_launch_notification.install_js_status_ready()) {
      char notice[128];
      std::snprintf(notice, sizeof(notice),
                    "KFC Install: Store UI status received (state %u, fresh %u).",
                    js_native_state, js_native_fresh);
      send_store_launch_notification(notice);
    }
    if (install_status_resolved &&
        g_store_launch_notification.install_ui_ready()) {
      char notice[128];
      std::snprintf(notice, sizeof(notice),
                    "KFC Install: Store UI ready (state %u).",
                    js_native_state);
      send_store_launch_notification(notice);
    }
    const bool install_debug_wait_due = install_debug_store_seen_ms &&
        account_now >= install_debug_store_seen_ms &&
        account_now - install_debug_store_seen_ms >= 8000 &&
        !install_status_resolved &&
        (account_now - install_debug_store_seen_ms >= 20000
             ? g_store_launch_notification.install_wait_followup()
             : g_store_launch_notification.install_wait_diagnostic());
    if (install_debug_wait_due) {
      char notice[160] = {};
      const auto scene = g_store_ui_update_probe.snapshot();
      const unsigned latch = g_store_ui_install_latch_status.load(
          std::memory_order_acquire);
      if (!helper_start_attempted)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: helper launch not attempted.");
      else if (!g_store_helper_control_ready.load(std::memory_order_acquire))
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: helper control unavailable.");
      else if (!last_account_signed_in)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: account result=%u state=%u.",
                      static_cast<unsigned>(last_account_result),
                      static_cast<unsigned>(last_account_state));
      else if (scene.hook_status != homebrew_tab::StoreUiUpdateHookStatus::armed ||
               scene.scene_metadata_status != homebrew_tab::StoreUiSceneStatus::ok)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: scene hook=%u metadata=%u.",
                      static_cast<unsigned>(scene.hook_status),
                      static_cast<unsigned>(scene.scene_metadata_status));
      else if (latch != 1)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: scene latch=%u Home=%u Store=%u.",
                      latch, scene.scene_home_app, scene.scene_store_main);
      else if (!g_store_install_activation_attempts.load(
                   std::memory_order_acquire)) {
        bool executor_ready = false;
        {
          std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
          executor_ready = g_store_search_executor_handle &&
              homebrew_tab::is_store_executor(g_store_search_executor_name);
        }
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: activation not entered; executor=%u key=%u.",
                      executor_ready ? 1u : 0u,
                      direct_install_key_exhausted ? 0u : 1u);
      } else if (!g_store_install_ui_epoch.load(std::memory_order_acquire))
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: activation code=%u; bridge absent.",
                      g_store_install_activation_outcome.load(
                          std::memory_order_acquire));
      else if (!js_arm_accepted)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: UI arm not accepted (polls %u).",
                      g_runtime_family_install_values[1].load(
                          std::memory_order_acquire));
      else if (js_status_accepted)
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: UI state=%u fresh=%u detail=%u.",
                      js_native_state, js_native_fresh,
                      g_runtime_family_install_values[11].load(
                          std::memory_order_acquire));
      else
        std::snprintf(notice, sizeof(notice),
                      "KFC Install wait: UI status not accepted (polls %u).",
                      g_runtime_family_install_values[4].load(
                          std::memory_order_acquire));
      if (install_debug_last_wait != notice) {
        install_debug_last_wait = notice;
        send_store_launch_notification(notice);
      }
    }
#endif
    if (account_now >= last_direct_install_reconcile_ms &&
        (!last_direct_install_reconcile_ms ||
         account_now - last_direct_install_reconcile_ms >= 3000)) {
      last_direct_install_reconcile_ms = account_now;
      if (direct_install.reconcile_once()) {
        const auto epoch = g_store_install_ui_epoch.load(
            std::memory_order_acquire);
        if (epoch) {
          const auto status_js = direct_install.status_only_script(true, true);
          std::lock_guard<std::mutex> lock(g_store_install_ui_scripts_mutex);
          if (g_store_install_ui_scripts.epoch == epoch)
            g_store_install_ui_scripts.display_status_js = status_js;
        }
      }
    }
    if (account_now >= last_direct_install_report_ms &&
        (!last_direct_install_report_ms ||
         account_now - last_direct_install_report_ms >= 3000)) {
      last_direct_install_report_ms = account_now;
      (void)periodic_reader.request(
          homebrew_tab::StorePeriodicReadKind::status);
      const std::string helper_numeric =
          "helper_status_result=" +
          std::to_string(static_cast<unsigned>(last_helper_status.result)) +
          "\nhelper_status_ready=" +
          std::to_string(last_helper_status.ready ? 1 : 0) +
          "\nhelper_status_install_enabled=" +
          std::to_string(last_helper_status.install_enabled ? 1 : 0) +
          "\ninstall_status_signed_in=" +
          std::to_string(last_install_status_signed_in ? 1 : 0) +
          "\ninstall_status_scene=" +
          std::to_string(last_install_status_scene ? 1 : 0) + "\n";
      const auto gate_diag = g_store_press_channel.diagnostic_snapshot();
      const std::string gate_numeric =
          "js_selected_install_actions=" + std::to_string(gate_diag.count) +
          "\njs_last_install_gate_reason=" +
          std::to_string(gate_diag.last_reason) +
          "\npress_channel_seen=" + std::to_string(gate_diag.press_seen) +
          "\npress_channel_queued=" + std::to_string(gate_diag.press_queued) +
          "\npress_channel_rejected=" + std::to_string(gate_diag.press_rejected) +
          "\npress_channel_last_reject_reason=" +
          std::to_string(gate_diag.last_press_reject_reason) +
          "\npress_channel_last_sequence=" +
          std::to_string(gate_diag.last_sequence) +
          "\npress_channel_pending=" + std::to_string(gate_diag.pending) +
          "\npress_channel_dispatching=" +
          std::to_string(gate_diag.dispatching) + "\n";
      (void)write_store_direct_install_report(
          direct_install.numeric_report() + helper_numeric + gate_numeric);
    }
#endif
#endif
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
    const unsigned search_revision =
        g_store_search_probe_revision.load(std::memory_order_acquire);
    if (g_store_search_executor_seen.load(std::memory_order_acquire) &&
        (!search_report_written || search_revision != search_report_revision) &&
        write_store_search_report()) {
      search_report_written = true;
      search_report_revision = search_revision;
    }
#endif
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
#if !defined(HBT_STORE_DIRECT_INSTALL_LIVE) || !HBT_STORE_DIRECT_INSTALL_LIVE
    // Socket I/O stays on this worker. The channel remains unarmed until an
    // exact active-HBC provider can safely authorize this build's bridge.
    if (g_store_install_bridge.epoch()) {
      homebrew_tab::Ps5StoreResidentIo install_io;
      (void)g_store_press_channel.dispatch_pending(install_io,
                                                    g_store_install_bridge);
    }
#endif
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
    if (g_run_script_armed.load(std::memory_order_acquire) &&
        (!executor_names_written ||
         g_executor_names.revision() != last_names_revision)) {
      const auto names = g_executor_names.snapshot();
      if (write_executor_names_report(names)) {
        executor_names_written = true;
        last_names_revision = names.revision;
      }
    }
    if (!store_executor_write_attempted &&
        g_store_executor_ready.load(std::memory_order_acquire)) {
      store_executor_write_attempted = true;
      if (!write_store_executor_report())
        LOG_WARN("Store executor probe: could not write one-shot report");
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
      if (!write_store_visual_report(g_store_visual_load, g_store_visual_bytes))
        LOG_WARN("Store visual probe: could not write Store result report");
#endif
    }
#endif
    const uint64_t now = monotonic_ms();
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#if defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE
    static unsigned last_ten20_revision = ~0u;
    const unsigned ten20_revision =
        g_ten20_experience_revision.load(std::memory_order_acquire);
    if (g_ten20_experience_eval.load(std::memory_order_acquire) != 0 &&
        ten20_revision != last_ten20_revision &&
        write_ten20_experience_report())
      last_ten20_revision = ten20_revision;
#endif
#if (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)
#if !defined(HBT_STORE_TEN20_NATIVE_SEED) || !HBT_STORE_TEN20_NATIVE_SEED
    static unsigned last_ten20_smoke_revision = ~0u;
    const unsigned ten20_smoke_revision =
        g_ten20_smoke_revision.load(std::memory_order_acquire);
    if (g_ten20_smoke_eval.load(std::memory_order_acquire) != 0 &&
        ten20_smoke_revision != last_ten20_smoke_revision &&
        write_ten20_visual_smoke_report())
      last_ten20_smoke_revision = ten20_smoke_revision;
#endif
#endif
#if defined(HBT_STORE_TEN20_NATIVE_SEED) && HBT_STORE_TEN20_NATIVE_SEED
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
    static unsigned last_system_experience_revision = 0;
    const unsigned system_experience_revision =
        g_system_experience_revision.load(std::memory_order_acquire);
    if (system_experience_revision != 0 &&
        system_experience_revision != last_system_experience_revision &&
        write_system_experience_report())
      last_system_experience_revision = system_experience_revision;
    static unsigned last_store_bgs_timing_revision = 0;
    const unsigned store_bgs_timing_revision =
        g_store_bgs_timing_revision.load(std::memory_order_acquire);
    if (store_bgs_timing_revision != 0 &&
        store_bgs_timing_revision != last_store_bgs_timing_revision &&
        write_store_bgs_timing_report())
      last_store_bgs_timing_revision = store_bgs_timing_revision;
#endif
    static unsigned last_ten20_native_revision = ~0u;
    static unsigned last_cached_route_revision = ~0u;
    static unsigned last_category_revision = ~0u;
    static unsigned last_cart_revision = ~0u;
    static unsigned last_capability_revision = ~0u;
    static unsigned last_discovery_revision = ~0u;
    static unsigned last_stock_catalog_revision = ~0u;
    static unsigned last_account_stage_revision = ~0u;
    static unsigned last_select_detail_revision = ~0u;
    static unsigned last_account_detail_revision = ~0u;
    static unsigned last_install_detail_revision = ~0u;
    static unsigned last_install_poll_revision = ~0u;
    static unsigned last_install_press_revision = ~0u;
    static unsigned last_queue_worker_revision = ~0u;
    static unsigned last_executor_identity_revision = ~0u;
    static unsigned last_search_flow_revision = ~0u;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    static unsigned last_dynamic_action_revision = ~0u;
    static unsigned last_dynamic_catalog_revision = ~0u;
    static unsigned last_dynamic_request_revision = ~0u;
    static unsigned last_dynamic_optional_role_revision = ~0u;
    static unsigned last_dynamic_late_factory_revision = ~0u;
#endif
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
    static unsigned last_detail_wait_revision = ~0u;
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
    static unsigned last_lifecycle_trace_revision = ~0u;
#endif
    const unsigned native_revision =
        g_ten20_native_seed_revision.load(std::memory_order_acquire);
    const unsigned cached_route_revision =
        g_native_cached_route_revision.load(std::memory_order_acquire);
    const unsigned category_revision =
        g_native_category_revision.load(std::memory_order_acquire);
    const unsigned cart_revision =
        g_native_cart_revision.load(std::memory_order_acquire);
    const unsigned capability_revision =
        g_native_capability_revision.load(std::memory_order_acquire);
    const unsigned discovery_revision =
        g_native_discovery_revision.load(std::memory_order_acquire);
    const unsigned stock_catalog_revision =
        g_native_stock_catalog_revision.load(std::memory_order_acquire);
    const unsigned account_stage_revision =
        g_native_account_stage_revision.load(std::memory_order_acquire);
    const unsigned select_detail_revision =
        g_native_select_detail_revision.load(std::memory_order_acquire);
    const unsigned account_detail_revision =
        g_native_account_detail_revision.load(std::memory_order_acquire);
    const unsigned install_detail_revision =
        g_native_install_detail_revision.load(std::memory_order_acquire);
    const unsigned install_poll_revision =
        g_native_install_poll_revision.load(std::memory_order_acquire);
    const unsigned install_press_revision =
        g_native_install_press_revision.load(std::memory_order_acquire);
    const unsigned queue_worker_revision =
        g_store_queue_revision.load(std::memory_order_acquire);
    const unsigned executor_identity_revision =
        g_native_executor_identity_revision.load(std::memory_order_acquire);
    const unsigned search_flow_revision =
        g_native_search_flow_revision.load(std::memory_order_acquire);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    const unsigned dynamic_action_revision =
        g_native_dynamic_action_revision.load(std::memory_order_acquire);
    const unsigned dynamic_catalog_revision =
        g_native_dynamic_catalog_revision.load(std::memory_order_acquire);
    const unsigned dynamic_request_revision =
        g_native_dynamic_request_revision.load(std::memory_order_acquire);
    const unsigned dynamic_optional_role_revision =
        g_native_dynamic_optional_role_revision.load(
            std::memory_order_acquire);
    const unsigned dynamic_late_factory_revision =
        g_native_dynamic_late_factory_revision.load(
            std::memory_order_acquire);
#endif
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
    const unsigned detail_wait_revision =
        g_native_detail_wait_revision.load(std::memory_order_acquire);
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
    const unsigned lifecycle_trace_revision =
        g_native_lifecycle_trace_revision.load(std::memory_order_acquire);
#endif
    if (g_ten20_smoke_eval.load(std::memory_order_acquire) != 0 &&
        (native_revision != last_ten20_native_revision ||
         cached_route_revision != last_cached_route_revision ||
         category_revision != last_category_revision ||
         cart_revision != last_cart_revision ||
         capability_revision != last_capability_revision ||
         discovery_revision != last_discovery_revision ||
         stock_catalog_revision != last_stock_catalog_revision ||
         account_stage_revision != last_account_stage_revision ||
         select_detail_revision != last_select_detail_revision ||
         account_detail_revision != last_account_detail_revision ||
         install_detail_revision != last_install_detail_revision ||
         install_poll_revision != last_install_poll_revision
         || install_press_revision != last_install_press_revision
         || queue_worker_revision != last_queue_worker_revision
         || executor_identity_revision != last_executor_identity_revision
         || search_flow_revision != last_search_flow_revision
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
         || dynamic_action_revision != last_dynamic_action_revision
         || dynamic_catalog_revision != last_dynamic_catalog_revision
         || dynamic_request_revision != last_dynamic_request_revision
         || dynamic_optional_role_revision != last_dynamic_optional_role_revision
         || dynamic_late_factory_revision !=
              last_dynamic_late_factory_revision
#endif
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
         || detail_wait_revision != last_detail_wait_revision
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
         || lifecycle_trace_revision != last_lifecycle_trace_revision
#endif
         ) &&
        write_ten20_native_seed_report()) {
      last_ten20_native_revision = native_revision;
      last_cached_route_revision = cached_route_revision;
      last_category_revision = category_revision;
      last_cart_revision = cart_revision;
      last_capability_revision = capability_revision;
      last_discovery_revision = discovery_revision;
      last_stock_catalog_revision = stock_catalog_revision;
      last_account_stage_revision = account_stage_revision;
      last_select_detail_revision = select_detail_revision;
      last_account_detail_revision = account_detail_revision;
      last_install_detail_revision = install_detail_revision;
      last_install_poll_revision = install_poll_revision;
      last_install_press_revision = install_press_revision;
      last_queue_worker_revision = queue_worker_revision;
      last_executor_identity_revision = executor_identity_revision;
      last_search_flow_revision = search_flow_revision;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      last_dynamic_action_revision = dynamic_action_revision;
      last_dynamic_catalog_revision = dynamic_catalog_revision;
      last_dynamic_request_revision = dynamic_request_revision;
      last_dynamic_optional_role_revision = dynamic_optional_role_revision;
      last_dynamic_late_factory_revision = dynamic_late_factory_revision;
#endif
#if defined(HBT_STORE_TEN20_FULL_NATIVE_MODEL) && HBT_STORE_TEN20_FULL_NATIVE_MODEL
      last_detail_wait_revision = detail_wait_revision;
#endif
#if defined(HBT_STORE_TEN20_LIFECYCLE_TRACE) && HBT_STORE_TEN20_LIFECYCLE_TRACE
      last_lifecycle_trace_revision = lifecycle_trace_revision;
#endif
    }
#if defined(HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT) && HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    static uint64_t first_candidate_hook_ms = 0;
    static bool candidate_no_prelude_reported = false;
    static unsigned last_candidate_runscript_reported = 0;
    if (!first_candidate_hook_ms &&
        g_run_script_armed.load(std::memory_order_acquire))
      first_candidate_hook_ms = now;
    const unsigned candidate_runscript_total =
        g_diagnostic_executor_counts.snapshot().total;
    if (first_candidate_hook_ms && candidate_runscript_total !=
            last_candidate_runscript_reported &&
        !g_store_native_prelude_seen.load(std::memory_order_acquire)) {
      const auto reason = candidate_no_prelude_reported
          ? homebrew_tab::StoreObservationReason::no_store_prelude
          : homebrew_tab::StoreObservationReason::awaiting_store_prelude;
      if (write_native_dynamic_candidate_observation_report(reason))
        last_candidate_runscript_reported = candidate_runscript_total;
    }
    if (homebrew_tab::no_store_prelude_report_due(
            first_candidate_hook_ms, now,
            g_store_native_prelude_seen.load(std::memory_order_acquire),
            candidate_no_prelude_reported)) {
      candidate_no_prelude_reported = true;
      write_ten20_startup_breadcrumb("candidate_timer_due");
      if (!g_store_native_prelude_seen.load(std::memory_order_acquire)) {
        const bool reported = write_native_dynamic_candidate_observation_report(
            homebrew_tab::StoreObservationReason::no_store_prelude);
        write_ten20_startup_breadcrumb("candidate_timer_done",
                                        reported ? 1u : 0u);
        if (!reported)
          LOG_WARN("Store native candidate: no-prelude report write failed");
      }
    }
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
    // An installed HBC capture is not evidence that the original Store ran.
    // Give Store a bounded window from hook arming, then record that no exact
    // Store prelude was observed. A later accepted prelude still replaces this
    // report through the normal support path below.
    static uint64_t first_diagnostic_hook_ms = 0;
    static bool no_store_prelude_report_attempted = false;
    static unsigned last_diagnostic_runscript_reported = 0;
    if (!first_diagnostic_hook_ms &&
        g_run_script_armed.load(std::memory_order_acquire))
      first_diagnostic_hook_ms = now;
    // Keep the live report useful if ShellUI exits before the timeout. The
    // hook only increments bounded counters; atomic file replacement remains
    // on this worker thread.
    const unsigned runscript_total =
        g_diagnostic_executor_counts.snapshot().total;
    if (first_diagnostic_hook_ms && runscript_total !=
            last_diagnostic_runscript_reported &&
        !g_store_native_prelude_seen.load(std::memory_order_acquire)) {
      const auto reason = no_store_prelude_report_attempted
          ? homebrew_tab::StoreObservationReason::no_store_prelude
          : homebrew_tab::StoreObservationReason::awaiting_store_prelude;
      if (write_diagnostic_observation_report(reason))
        last_diagnostic_runscript_reported = runscript_total;
    }
    if (homebrew_tab::no_store_prelude_report_due(
            first_diagnostic_hook_ms, now,
            g_store_native_prelude_seen.load(std::memory_order_acquire),
            no_store_prelude_report_attempted)) {
      no_store_prelude_report_attempted = true;
      if (!g_store_native_prelude_seen.load(std::memory_order_acquire) &&
          !write_diagnostic_observation_report(
              homebrew_tab::StoreObservationReason::no_store_prelude))
        LOG_WARN("Store diagnostic: no-prelude report write failed");
    }
    static uint64_t last_diagnostic_hook_report_ms = 0;
    if (!last_diagnostic_hook_report_ms ||
        (now && now >= last_diagnostic_hook_report_ms &&
         now - last_diagnostic_hook_report_ms >= 5000)) {
      last_diagnostic_hook_report_ms = now;
      (void)write_diagnostic_hook_report();
    }
#endif
    // The opt-in support pack is emitted only after the native probe has
    // failed to reach a ready Store state. It carries bounded numeric facts
    // and fixed-size hashes, not Store data, addresses, or account content.
    // Check once after the bounded runtime classifier has had time to see
    // the active loader. Installed Store files are captured by the separate
    // diagnostic launcher, never by ShellUI.
    static uint64_t first_native_probe_ms = 0;
    static bool support_fallback_checked = false;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    static bool candidate_success_reported = false;
#endif
    if (g_store_native_prelude_seen.load(std::memory_order_acquire) &&
        !first_native_probe_ms)
      first_native_probe_ms = monotonic_ms();
    const uint64_t support_now = monotonic_ms();
    if (first_native_probe_ms && support_now &&
        support_now >= first_native_probe_ms &&
        support_now - first_native_probe_ms >= 10000) {
      const bool classified = capability_revision != 0;
      const unsigned state = classified ?
          g_native_capability_values[0].load(std::memory_order_acquire) : 0;
      const unsigned native_stage = g_ten20_native_seed_values[0].load(
          std::memory_order_acquire);
      const bool native_ready = homebrew_tab::native_store_ready(
          state, native_stage,
          g_ten20_native_seed_values[2].load(std::memory_order_acquire),
          g_ten20_native_seed_values[6].load(std::memory_order_acquire),
          g_ten20_native_seed_values[13].load(std::memory_order_acquire),
          g_ten20_native_seed_values[14].load(std::memory_order_acquire),
          g_ten20_dynamic_bundle_match.load(std::memory_order_acquire));
      const bool diagnostic_route =
          g_store_native_diagnostic_route.load(std::memory_order_acquire);
      bool support_report_due = !support_fallback_checked;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
      constexpr bool kWriteNativeReadySupport = true;
      const bool candidate_native_ready = native_ready &&
          !diagnostic_route;
      support_report_due = support_report_due ||
          (candidate_native_ready && !candidate_success_reported);
#else
      constexpr bool kWriteNativeReadySupport = false;
#endif
      if (support_report_due &&
          (!native_ready || kWriteNativeReadySupport)) {
        homebrew_tab::StoreBundleSupportObservation observation;
        observation.capability_observed = classified;
        observation.capability_scans = homebrew_tab::support_numeric(
            capability_revision, 65535);
        if (classified) {
          for (std::size_t i = 0; i < observation.capability.size(); ++i)
            observation.capability[i] = g_native_capability_values[i].load(
                std::memory_order_acquire);
        }
        observation.discovery_observed = discovery_revision != 0;
        if (observation.discovery_observed) {
          for (std::size_t i = 0; i < observation.discovery.size(); ++i)
            observation.discovery[i] = g_native_discovery_values[i].load(
                std::memory_order_acquire);
        }
        observation.relation_observed =
            g_native_relation_revision.load(std::memory_order_acquire) != 0;
        if (observation.relation_observed) {
          for (std::size_t i = 0; i < observation.relation.size(); ++i)
            observation.relation[i] = g_native_relation_values[i].load(
                std::memory_order_acquire);
        }
        observation.bundle_gate = g_ten20_dynamic_bundle_match.load(
            std::memory_order_acquire);
        observation.module_shape_ok = g_ten20_native_seed_values[2].load(
            std::memory_order_acquire);
        observation.native_phase = native_stage;
        observation.native_failure_stage =
            g_ten20_native_seed_values[6].load(std::memory_order_acquire);
        observation.fetch_experience_calls =
            g_ten20_native_seed_values[13].load(std::memory_order_acquire);
        observation.fetch_experience_errors =
            g_ten20_native_seed_values[15].load(std::memory_order_acquire);
        observation.transformed_scene_ok =
            g_ten20_native_seed_values[14].load(std::memory_order_acquire);
        auto support = homebrew_tab::make_store_bundle_support_report(
            observation);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
        if (candidate_native_ready)
          homebrew_tab::mark_store_bundle_ready(support);
#endif
        if (diagnostic_route) {
          support.failure_stage = homebrew_tab::StoreSupportStage::preflight;
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
          support.unsupported_reason =
              homebrew_tab::StoreUnsupportedReason::diagnostic_only;
#else
          support.unsupported_reason =
              homebrew_tab::StoreUnsupportedReason::firmware_unrecognized;
#endif
          support.failure_status = -1;
        }
        support.shellui_pid = getpid();
        support.shellui_generation = g_probe_generation;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
        support.console_bridge_available =
            g_store_status_bridge_available.load(std::memory_order_acquire)
                ? 1 : 0;
#endif
        StoreSystemSwVersion support_sw{};
        if (sceKernelGetProsperoSystemSwVersion(&support_sw) == 0) {
          std::size_t length = 0;
          while (length < sizeof(support_sw.version_str) &&
                 support_sw.version_str[length]) ++length;
          if (length > 0 && length < sizeof(support_sw.version_str))
            support.firmware_version.assign(support_sw.version_str, length);
        }
        {
          std::lock_guard<std::mutex> lock(
              g_ten20_dynamic_bundle_digest_mutex);
          support.active_hbc_sha256 = g_ten20_dynamic_bundle_digest;
        }
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE)
        // This late report replaces the initial observation. Snapshot again
        // after the active-byte digest has had a chance to be validated.
        populate_diagnostic_executor_counts(support);
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
        constexpr const char *support_directory =
            "/user/data/KfcStoreFirmwareDiagnostic";
#else
        constexpr const char *support_directory =
            "/user/data/KfcStoreProbe";
#endif
        const bool support_report_written =
            homebrew_tab::write_store_bundle_support_report(
                support, support_directory);
        if (!support_report_written)
          LOG_WARN("Store support report: could not write support.txt");
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
        if (candidate_native_ready && support_report_written)
          candidate_success_reported = true;
#endif
        // Copying installed RNPS files from ShellUI has restarted this
        // process on 10.20. The diagnostic launcher owns the bounded
        // installed-bundle capture after its ShellUI-ready marker. Keep
        // ShellUI's bounded text support report without attempting a copy.
        write_ten20_startup_breadcrumb("export_skipped", 1);
      }
      support_fallback_checked = true;
    }
#endif
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    // Keep notification I/O off the Store's RunScript/console hooks. These
    // status samples are numeric-only and are consumed on the existing worker.
    if (g_store_launch_failure_pending.exchange(false,
            std::memory_order_acq_rel)) {
      char stage[64];
      std::snprintf(stage, sizeof(stage), "Store loader stage %u code %u",
                    g_runtime_family_stage.load(std::memory_order_acquire),
                    g_runtime_family_eval_code.load(std::memory_order_acquire));
      notify_store_startup_failure(stage);
    }
    const unsigned notice_revision = g_runtime_family_status_revision.load(
        std::memory_order_acquire);
    if (notice_revision != 0) {
      const unsigned family = g_runtime_family_status_values[2].load(
          std::memory_order_acquire);
      const unsigned family_state = g_runtime_family_status_values[0].load(
          std::memory_order_acquire);
      if (notice_revision == g_runtime_family_status_revision.load(
              std::memory_order_acquire)) {
        if (family_state == 3u &&
            g_store_launch_notification.family_detected(family))
          send_store_launch_notification(family == 2u
              ? "KFC Store: Native Store route detected."
              : "KFC Store: Legacy Store route detected.");
        else if (family_state == 4u || family_state == 5u) {
          char stage[48];
          std::snprintf(stage, sizeof(stage), "Store family state %u",
                        family_state);
          notify_store_startup_failure(stage);
        }
      }
    }
    static std::uint64_t runtime_family_written = ~std::uint64_t{0};
    const std::uint64_t runtime_family_revision =
        (static_cast<std::uint64_t>(g_runtime_family_revision.load(
             std::memory_order_acquire)) << 32) |
        g_runtime_family_status_revision.load(std::memory_order_acquire);
    static unsigned runtime_family_action_written = ~0u;
    const unsigned runtime_family_action_revision =
        g_runtime_family_action_revision.load(std::memory_order_acquire);
    static unsigned runtime_family_route_latency_written = ~0u;
    const unsigned runtime_family_route_latency_revision =
        g_runtime_family_route_latency_revision.load(
            std::memory_order_acquire);
    static unsigned runtime_family_page_written = ~0u;
    const unsigned runtime_family_page_revision =
        g_runtime_family_page_revision.load(std::memory_order_acquire);
    static unsigned runtime_family_image_written = ~0u;
    const unsigned runtime_family_image_revision =
        g_runtime_family_image_revision.load(std::memory_order_acquire);
    static unsigned runtime_family_scan_written = ~0u;
    const unsigned runtime_family_scan_revision =
        g_runtime_family_scan_revision.load(std::memory_order_acquire);
    static unsigned runtime_family_install_written = ~0u;
    const unsigned runtime_family_install_revision =
        g_runtime_family_install_revision.load(std::memory_order_acquire);
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
    static unsigned runtime_family_search_written = ~0u;
    const unsigned runtime_family_search_revision =
        g_store_search_revision.load(std::memory_order_acquire);
    const bool runtime_family_report_changed =
        runtime_family_revision != runtime_family_written ||
        runtime_family_search_revision != runtime_family_search_written ||
        runtime_family_action_revision != runtime_family_action_written ||
        runtime_family_route_latency_revision !=
            runtime_family_route_latency_written ||
        runtime_family_page_revision != runtime_family_page_written ||
        runtime_family_image_revision != runtime_family_image_written ||
        runtime_family_scan_revision != runtime_family_scan_written ||
        runtime_family_install_revision != runtime_family_install_written;
#else
    const bool runtime_family_report_changed =
        runtime_family_revision != runtime_family_written ||
        runtime_family_action_revision != runtime_family_action_written ||
        runtime_family_route_latency_revision !=
            runtime_family_route_latency_written ||
        runtime_family_page_revision != runtime_family_page_written ||
        runtime_family_image_revision != runtime_family_image_written ||
        runtime_family_scan_revision != runtime_family_scan_written ||
        runtime_family_install_revision != runtime_family_install_written;
#endif
    if (runtime_family_report_changed && write_runtime_family_report()) {
      runtime_family_written = runtime_family_revision;
      runtime_family_action_written = runtime_family_action_revision;
      runtime_family_route_latency_written =
          runtime_family_route_latency_revision;
      runtime_family_page_written = runtime_family_page_revision;
      runtime_family_image_written = runtime_family_image_revision;
      runtime_family_scan_written = runtime_family_scan_revision;
      runtime_family_install_written = runtime_family_install_revision;
#if defined(HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
      runtime_family_search_written = runtime_family_search_revision;
#endif
    }
#endif
    const uint64_t visual_started =
        g_store_status_started_ms.load(std::memory_order_acquire);
    const unsigned visual_samples =
        g_store_status_samples.load(std::memory_order_acquire);
    const bool visual_canary =
        g_store_canary_response_received.load(std::memory_order_acquire);
    bool visual_store_seen =
        g_store_executor_ready.load(std::memory_order_acquire) != 0;
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    visual_store_seen = visual_store_seen ||
        g_store_native_prelude_seen.load(std::memory_order_acquire);
#endif
    const bool visual_final =
        (visual_samples >= 2 && visual_canary) ||
        (visual_started && now && now >= visual_started &&
         now - visual_started >= 22000);
    const bool visual_due = visual_samples != visual_samples_written ||
                            visual_canary != visual_canary_written ||
                            visual_store_seen != visual_store_seen_written ||
                            (visual_final && !visual_final_written);
    if (visual_due) {
      if (visual_final)
        g_store_status_capture_armed.store(false, std::memory_order_release);
      if (write_store_visual_report(g_store_visual_load,
                                    g_store_visual_bytes)) {
        visual_samples_written = visual_samples;
        visual_canary_written = visual_canary;
        visual_final_written = visual_final;
        visual_store_seen_written = visual_store_seen;
      }
    }
#endif
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
    if (!session_path_probe_complete &&
        consume_store_session_paths_request()) {
      session_path_probe_complete = true;
      if (!write_store_session_paths_report(
              homebrew_tab::observe_store_session_paths()))
        LOG_WARN("Store session path probe: could not write one-shot report");
    }
#endif
    if (!session_probe_complete && now &&
        (!last_session_probe_ms || now - last_session_probe_ms >= 15000)) {
      last_session_probe_ms = now;
      const auto probe = homebrew_tab::run_store_session_probe();
      if ((!session_report_written || probe != last_session_probe) &&
          write_store_session_report(probe)) {
        last_session_probe = probe;
        session_report_written = true;
      }
      // The direct-install build uses console identity. Its legacy sandbox
      // session check is a one-shot diagnostic, including a failed lookup.
      // Other diagnostic builds continue probing until authenticated.
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      session_probe_complete =
          homebrew_tab::store_session_probe_complete_after_attempt(true, probe);
#else
      session_probe_complete =
          homebrew_tab::store_session_probe_complete_after_attempt(false, probe);
#endif
    }
#endif
    const uint64_t shape_install =
        g_shape_install_ms.load(std::memory_order_acquire);
    const uint64_t shape_library =
        g_shape_library_ms.load(std::memory_order_acquire);
    // The bridge remains available while the user reaches Library, but it
    // never observes ordinary ConsoleLog traffic indefinitely.
    const bool shape_final =
        (shape_install && now >= shape_install &&
         now - shape_install >= 90000) ||
        (shape_library && now >= shape_library &&
         now - shape_library >= 20000);
    if (shape_final)
      g_shape_bridge_armed.store(false, std::memory_order_release);
    const uint32_t count = g_query_probe.count();
    const uint32_t shape_count = g_shape_probe.count();
    const bool final = g_query_probe.finished(now);
    const bool due = now &&
        (!probe_written ||
         ((count != last_probe_count || shape_count != last_shape_count) &&
          now - last_probe_write >= 5000) ||
         (final && !probe_final) || (shape_final && !shape_final_written));
    const std::string report = due
        ? (shape_probe_opted_in()
               ? g_shape_probe.report(shape_final,
                                      g_console_original != nullptr)
               : std::string()) +
              g_query_probe.report(now, getpid(), g_probe_generation,
                                   g_probe_space_type, g_probe_switcher_type,
                                   g_mono.string_length != nullptr)
        : std::string();
    if (due && write_probe_report(report)) {
      probe_written = true;
      probe_final = final;
      shape_final_written = shape_final;
      last_probe_write = now;
      last_probe_count = count;
      last_shape_count = shape_count;
      if (final) g_query_probe.stop();
    }
    // The distributable Store profile never scans or changes Homebrew rows.
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
    if (first_candidate_loop) {
      write_ten20_startup_breadcrumb("worker_loop_done");
      first_candidate_loop = false;
    }
#endif
    continue;
#else
    if (!now || (last_scan && now - last_scan < 60000)) continue;
    last_scan = now;
    const auto scan = homebrew_tab::catalog::effective_ids();
    if (!scan.ok) {
      status("catalog_rescan_failed; keeping_prior_view");
      continue;
    }
    std::lock_guard<std::mutex> lock(g_catalog_mutex);
    if (scan.ids != g_ids) {
      g_ids = scan.ids;
      g_config_js = g_store_only_hook.load(std::memory_order_acquire) ||
                            g_ids.empty() ?
          std::string() : config_script(g_ids);
      if (!g_store_only_hook.load(std::memory_order_acquire))
        status("catalog_changed; reload_Home_NPXS40002_on_UI_thread");
    }
#endif
  }
}

} // namespace

int main() {
  onion_log_configure("HomebrewTabShell", nullptr);
  origin_stage("main_entered");
#if defined(HBT_STORE_INSTALL_EXPERIMENT) && HBT_STORE_INSTALL_EXPERIMENT
  // Fail closed until an active RunScript HBC byte source is proven. This
  // consumes any patched key before hooks or Store JS can run. No network I/O
  // occurs because the empty HBC is rejected before helper status/projection.
  homebrew_tab::Ps5StoreResidentIo install_io;
  (void)g_store_install_bridge.arm(install_io,
      std::span<char, homebrew_tab::StoreInstallBridge::action_slot_bytes>(
          g_store_action_slot), "Elysion",
      std::span<const std::uint8_t>{});
  g_store_press_channel.disarm();
  (void)kStoreInstallPressObserverScript;
#endif
  const pid_t pid = getpid();
  const uint64_t generation = onion_proc_generation(pid);
  g_probe_generation = generation;
  if (disabled()) { status("disabled"); return 0; }
  if (!generation) {
    status("process_generation_unavailable");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("process_generation_unavailable");
#endif
    return 1;
  }
  if (marker_matches(pid, generation)) { status("already_armed"); return 0; }
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
  // This visual trial has no login UI. Use the same administrator-selected
  // origin as the full Store build, and refuse to arm on an unconfigured
  // console. The helper reads its private copy only at startup.
  const std::string visual_origin = homebrew_tab::read_public_store_origin();
  if (visual_origin.empty() || !homebrew_tab::ensure_native_store_origin(
          "/user/data/KfcStoreRuntime", visual_origin)) {
    g_runtime_family_stage.store(93, std::memory_order_release);
    g_runtime_family_revision.fetch_add(1, std::memory_order_release);
    (void)write_runtime_family_report(true);
    status("runtime_family_visual_origin_unconfigured");
    notify_store_startup_failure("runtime_family_visual_origin_unconfigured");
    return 1;
  }
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  origin_stage("origin_read_begin");
  g_store_origin = homebrew_tab::read_public_store_origin();
  origin_stage("origin_read_done");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (g_store_origin.empty() && !prompt_public_store_origin()) return 1;
  if (g_store_origin.empty())
    g_store_origin = homebrew_tab::read_public_store_origin();
#endif
  if (g_store_origin.empty()) {
    status("store_origin_unconfigured");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("store_origin_unconfigured");
#endif
    return 1;
  }
  if (!homebrew_tab::ensure_native_store_origin(
          "/user/data/KfcStoreRuntime", g_store_origin)) {
    status("store_origin_private_binding_failed");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("store_origin_private_binding_failed");
#endif
    return 1;
  }
#else
  g_store_origin = "http://127.0.0.1:4178";
#endif
#endif
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  g_ids.clear();
  g_config_js.clear();
#else
  const auto scan = homebrew_tab::catalog::effective_ids();
  if (!scan.ok) { status("catalog_scan_failed; stock rows unchanged"); return 1; }
  g_ids = scan.ids;
  g_config_js = g_ids.empty() ? std::string() : config_script(g_ids);
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
  const bool login_entropy_ready = sodium_init() >= 0;
  if (login_entropy_ready) {
    std::array<unsigned char, 16> random{};
    randombytes_buf(random.data(), random.size());
    static constexpr char hex[] = "0123456789abcdef";
    {
      std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
      for (std::size_t i = 0; i < random.size(); ++i) {
        g_store_login_status_nonce[2 * i] = hex[random[i] >> 4];
        g_store_login_status_nonce[2 * i + 1] = hex[random[i] & 15];
      }
      g_store_login_status_nonce[32] = 0;
    }
    sodium_memzero(random.data(), random.size());
  }
  // The observer can arm on the first Store RunScript, before the worker's
  // local status listener starts. Give both a nonce before committing hooks.
  g_store_login_entropy_ready.store(login_entropy_ready,
                                    std::memory_order_release);
  g_store_login_origin_ready.store(
      homebrew_tab::ensure_native_store_origin(
          "/user/data/KfcStoreRuntime", g_store_origin),
      std::memory_order_release);
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  // This nonce selects a read-only, loopback-only public status feed. It is
  // prepared before the Store hook can run, and never authorizes an action.
  if (sodium_init() >= 0) {
    std::array<unsigned char, 16> random{};
    randombytes_buf(random.data(), random.size());
    static constexpr char hex[] = "0123456789abcdef";
    {
      std::lock_guard<std::mutex> lock(g_runtime_public_nonce_mutex);
      for (std::size_t i = 0; i < random.size(); ++i) {
        g_runtime_public_nonce[2 * i] = hex[random[i] >> 4];
        g_runtime_public_nonce[2 * i + 1] = hex[random[i] & 15];
      }
      g_runtime_public_nonce[32] = 0;
    }
    sodium_memzero(random.data(), random.size());
    g_runtime_public_nonce_ready.store(true, std::memory_order_release);
  }
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  // The support ELF needs no backend or pinned catalog to observe a Store
  // startup. Its RunScript detour delegates without evaluating Store JS.
  const auto visual = homebrew_tab::StoreVisualLoad::resident_unavailable;
#elif defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  // The Store starts without catalog content. The resident worker launches
  // the helper after the outer loader unwinds, then publishes live replies.
  // No pinned snapshot is read or used as a fallback in full visual mode.
  const auto visual = homebrew_tab::StoreVisualLoad::resident_unavailable;
#else
  (void)sceNetCtlInit();
  (void)sceNetInit();
  homebrew_tab::Ps5StoreResidentIo resident_io;
  const auto resident =
      homebrew_tab::fetch_store_safe_projection(resident_io);
  g_store_resident_projection_valid =
      resident.result == homebrew_tab::StoreResidentResult::ready;
  g_store_resident_product_count = resident.product_count;
  g_store_resident_category_id = resident.category_id;
  const auto visual = resident.result == homebrew_tab::StoreResidentResult::ready
      ? homebrew_tab::prepare_store_visual_json(
            resident.projection, g_store_stage_scripts,
            g_store_install_script, g_store_visual_bytes)
      : homebrew_tab::StoreVisualLoad::resident_unavailable;
#endif
#else
  const auto visual = homebrew_tab::load_store_visual_snapshot(
      kStoreProbeDir, kStoreVisualSnapshot,
      homebrew_tab::kStoreVisualSnapshotSha256,
      g_store_stage_scripts, g_store_install_script, g_store_visual_bytes);
#endif
  g_store_visual_load = visual;
  g_store_visual_ready = visual == homebrew_tab::StoreVisualLoad::ready;
  (void)write_store_visual_report(visual, g_store_visual_bytes);
#endif
  if (!resolve_mono(pid)) {
    status("mono_runtime_unavailable");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("mono_runtime_unavailable");
#endif
    return 1;
  }
  const int kernel = get_module_handle(pid, "libkernel_sys.sprx");
  if (kernel > 0) (void)resolve(kernel, "sceKernelMprotect", sceKernelMprotect);
  uint64_t run = 0, query = 0;
  if (!resolve_methods(run, query)) {
    status("required_mono_shape_missing");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("required_mono_shape_missing");
#endif
    return 1;
  }
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE && \
    defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  const bool kfchen_broker_mode = connect_kfchen_broker(pid, run);
#else
  const bool kfchen_broker_mode = false;
#endif
  uint8_t run_code[16] = {}, query_code[16] = {};
  TargetCheck run_check{}, query_check{};
  unsigned run_attempts = 1, query_attempts = 1;
#if defined(HBT_STORE_TARGET_RETRY) && HBT_STORE_TARGET_RETRY
  const bool run_safe = kfchen_broker_mode ||
      safe_target_bounded(pid, run, run_code, run_check, run_attempts);
  const bool query_safe = safe_target_bounded(pid, query, query_code,
                                              query_check, query_attempts);
#else
  const bool run_safe = kfchen_broker_mode ||
      safe_target(pid, run, run_code, &run_check);
  const bool query_safe = safe_target(pid, query, query_code, &query_check);
#endif
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  (void)query_safe;
  const auto target_mode = run_safe
      ? homebrew_tab::StoreTargetMode::store_only
      : homebrew_tab::StoreTargetMode::reject;
#elif defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  const auto target_mode = homebrew_tab::store_target_mode(
      run_safe, query_safe,
      query_check.reason == TargetReject::protection_unavailable);
#else
  const auto target_mode = run_safe && query_safe
      ? homebrew_tab::StoreTargetMode::both
      : homebrew_tab::StoreTargetMode::reject;
#endif
  const bool store_only = target_mode == homebrew_tab::StoreTargetMode::store_only;
  if (target_mode == homebrew_tab::StoreTargetMode::reject) {
    char run_hex[33]{}, query_hex[33]{};
    target_bytes_hex(run_code, run_check.copied, run_hex);
    target_bytes_hex(query_code, query_check.copied, query_hex);
    char report[512];
    const int length = std::snprintf(report, sizeof(report),
        "%s; stock rows unchanged\n"
        "RunScript reason=%s prot=%d,%d copy=%d first16=%s\n"
        "BuildWhereClause reason=%s prot=%d,%d copy=%d first16=%s\n"
        "Hook target attempts=run:%u query:%u",
        run_check.reason == TargetReject::foreign_jump
            ? "run_script_already_hooked" : "foreign_hook_or_unknown_prologue",
        target_reject_name(run_check.reason), run_check.first_protection,
        run_check.last_protection, run_check.copy_result, run_hex,
        target_reject_name(query_check.reason), query_check.first_protection,
        query_check.last_protection, query_check.copy_result, query_hex,
        run_attempts, query_attempts);
    status(length > 0 && length < static_cast<int>(sizeof(report)) ? report :
           "foreign_hook_or_unknown_prologue; diagnostic_overflow");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure(target_reject_name(run_check.reason),
                                 run_check.reason == TargetReject::foreign_jump);
#endif
    return 1;
  }
  if (store_only) {
    // The Home query remains stock. Never inject the Home row script without
    // its matching query detour, including after a later catalog rescan.
    g_store_only_hook.store(true, std::memory_order_release);
    std::lock_guard<std::mutex> lock(g_catalog_mutex);
    g_config_js.clear();
  }
  if ((!store_only &&
       !PrepareDetour(query, reinterpret_cast<void *>(&build_where_hook),
                      &g_query_hook, false)) ||
      (!kfchen_broker_mode &&
       !PrepareDetour(run, reinterpret_cast<void *>(&run_script_hook),
                      &g_script_hook, false))) {
    status("detour_prepare_failed; stock rows unchanged");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("detour_prepare_failed");
#endif
    return 1;
  }
  if ((!store_only &&
       std::memcmp(g_query_hook.patch.expected, query_code,
                   sizeof(query_code))) ||
      (!kfchen_broker_mode &&
       std::memcmp(g_script_hook.patch.expected, run_code,
                   sizeof(run_code)))) {
    status("target_changed_during_prepare; stock rows unchanged");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("target_changed_during_prepare");
#endif
    return 1;
  }
  if (!store_only)
    g_query_original = reinterpret_cast<BuildWhere>(g_query_hook.trampoline);
  if (!kfchen_broker_mode)
    g_script_original = reinterpret_cast<RunScript>(g_script_hook.trampoline);
  if (!store_only && !CommitDetour(&g_query_hook, false)) {
    status("query_detour_commit_failed; stock rows unchanged");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("query_detour_commit_failed");
#endif
    return 1;
  }
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    (defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) || \
    (defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE)
  // Reset before publishing the RunScript detour: a concurrently starting
  // Store can reach the hook as soon as CommitDetour succeeds.
  write_ten20_startup_breadcrumb("hook_prepare", 0, 0, true);
#endif
  if (!kfchen_broker_mode && !CommitDetour(&g_script_hook, false)) {
    status("script_detour_commit_failed; stock rows unchanged");
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
    notify_store_startup_failure("script_detour_commit_failed");
#endif
    // A committed query detour is process-lifetime. Store-only mode has no
    // committed detour here, so it can return without a resident worker.
    if (!store_only) keep_alive();
    return 1;
  }
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE && \
    defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  if (kfchen_broker_mode) {
    // Equivalent to publishing the direct RunScript detour above. The broker
    // has forwarded all earlier callbacks to the original unchanged.
    mark_store_ui_update_probe_armed();
    g_kfchen_client_startup_complete.store(true, std::memory_order_release);
    g_kfchen_client_ready.store(true, std::memory_order_release);
  }
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  g_runtime_family_revision.fetch_add(1, std::memory_order_release);
  (void)write_runtime_family_report(true);
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  g_run_script_armed.store(true, std::memory_order_release);
#endif
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("hook_armed", 1);
  if (!write_native_dynamic_candidate_observation_report(
          homebrew_tab::StoreObservationReason::awaiting_store_prelude))
    LOG_WARN("Store native candidate: initial support report write failed");
  write_ten20_startup_breadcrumb("initial_report_done");
#endif
#if defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY
  // Persist a same-generation report immediately. If Store or ShellUI exits
  // before the worker's 30-second window, the FTP pack still explains that
  // the hook armed but no Store prelude was observed yet.
  write_ten20_startup_breadcrumb("hook_armed", 1);
  // Leave the bounded counters on the proven ShellUI path even if the
  // separate support writer faults before it can return a result.
  (void)write_diagnostic_hook_report();
  if (!write_diagnostic_observation_report(
          homebrew_tab::StoreObservationReason::awaiting_store_prelude))
    LOG_WARN("Store diagnostic: initial support report write failed");
  (void)write_diagnostic_hook_report();
#endif
#if (defined(HBT_STORE_DIAGNOSTIC_ONLY) && HBT_STORE_DIAGNOSTIC_ONLY) || \
    ((!defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD || \
    (defined(HBT_STORE_TEN20_EXPERIENCE_PROBE) && HBT_STORE_TEN20_EXPERIENCE_PROBE) || \
    (defined(HBT_STORE_TEN20_VISUAL_SMOKE) && HBT_STORE_TEN20_VISUAL_SMOKE) || \
    (defined(HBT_STORE_TEN20_DYNAMIC_SCENE) && HBT_STORE_TEN20_DYNAMIC_SCENE)) && \
    (!defined(HBT_STORE_DIAGNOSTIC_ONLY) || !HBT_STORE_DIAGNOSTIC_ONLY))
  const uint64_t shape_clock = monotonic_ms();
  if (!kfchen_broker_mode && shape_clock &&
      install_optional_console_bridge(pid) &&
      shape_probe_opted_in())
    g_shape_install_ms.store(shape_clock, std::memory_order_release);
#endif
  const char *reload_status = nullptr;
#if defined(HBT_STORE_TEN20_UI_UPDATE_PROBE) && HBT_STORE_TEN20_UI_UPDATE_PROBE
  // A separate opt-in Store probe owns the PUI Update detour for this run.
  // Do not also arm the Home reload callback on that same method.
  if (!kfchen_broker_mode) install_store_ui_update_probe(pid);
  reload_status = kfchen_broker_mode ?
      "kfchen_broker_ui_update_probe; see ui-scene.txt" :
      "ten20_ui_update_probe; see ui-scene.txt";
#else
  if (!store_only && !g_ids.empty())
    reload_status = auto_reload_opted_in()
        ? install_optional_home_reload(pid)
        : "auto_reload_off_by_default; manual_reload_required";
#endif
  const bool marker_published = publish_marker(pid, generation);
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("marker_done", marker_published ? 1u : 0u);
#endif
  if (!marker_published)
    status(store_only ? "store_only_hook_armed; marker_write_failed" :
                        "hooks_armed; marker_write_failed");
  else if (store_only)
    status("store_only_hook_armed; Home rows unchanged; query target unavailable");
  else if (g_ids.empty())
    status("hooks_armed; no_homebrew_detected; rescan_in_60s");
  else {
    const std::string message = std::string("hooks_armed; ") +
        (reload_status ? reload_status :
         "auto_reload_unavailable; manual_reload_required");
    status(message.c_str());
  }
#if defined(HBT_STORE_NATIVE_DYNAMIC_CANDIDATE) && HBT_STORE_NATIVE_DYNAMIC_CANDIDATE
  write_ten20_startup_breadcrumb("status_done");
#endif
#if defined(HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE) && HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  if (g_store_launch_notification.hook_armed())
    send_store_launch_notification(kfchen_broker_mode ?
        "KFC Store: KFCHen hooks attached." :
        "KFC Store: Payload loaded; Store hook armed.");
#endif
  keep_alive(marker_published, kfchen_broker_mode);
  return 0;
}
