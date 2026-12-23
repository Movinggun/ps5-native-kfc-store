// SPDX-License-Identifier: GPL-3.0-or-later
// A small ShellUI companion with guarded Mono detours, no HEN bootstrapper.
#include "shape_probe.hpp"
#include "store_target_retry.hpp"
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#include "executor_name_probe.hpp"
#include "store_executor_name.hpp"
#include "store_executor_prelude_gate.hpp"
#include "store_run_arg.hpp"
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
#include "store_session_probe.hpp"
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
#include "store_session_path_probe.hpp"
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
    (defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN)
#include "store_live_visual_loopback.hpp"
#endif
#endif
#if !defined(HBT_STORE_RESIDENT_VISUAL) || !HBT_STORE_RESIDENT_VISUAL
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
#if defined(HBT_STORE_LIVE_VISUAL_LOOPBACK) && HBT_STORE_LIVE_VISUAL_LOOPBACK && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
#include <sodium.h>
#endif

#include <onion/detour.h>
#include <onion/log.h>
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#include <onion/notify.h>
#endif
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
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    (!defined(HBT_STORE_NATIVE_LOGIN) || !HBT_STORE_NATIVE_LOGIN)
#error Public Store build requires the native account/status channel
#endif

// libonion_detour expects this variable, not a function symbol.
int (*sceKernelMprotect)(void *, size_t, int) = nullptr;
bool has_hv_bypass = false;

namespace {

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
// ShellUI resolves the real sender at runtime. Never link a direct call to
// sceKernelSendNotificationRequest: injected modules may expose that name as
// pointer storage rather than executable code.
onion_notify_send_fn g_store_notification_target = nullptr;

int32_t store_notification_send(int32_t device, void *request, size_t size,
                                int32_t blocking) {
  const auto target = g_store_notification_target;
  return target ? target(device, request, size, blocking) : -1;
}
#endif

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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
constexpr const char *kServerSetupMarker =
    "/user/data/HomebrewTabRuntime/server-setup.pid";
constexpr const char *kServerControlDir = "/user/data/KfcStoreControl";
constexpr const char *kServerControlRequest =
    "/user/data/KfcStoreControl/server-setup.request";
constexpr const char *kServerChangeBootMarker =
    "/system_tmp/HomebrewTab/server-change-pending";
constexpr const char *kPrivateStoreRuntime = "/user/data/KfcStoreRuntime";
constexpr const char *kPendingServerOrigin =
    "/user/data/kfcstore/server-origin.next";
#endif
constexpr const char *kDisabled = "/user/data/HomebrewTab/disabled";
constexpr const char *kShapeProbeReport =
    "/user/data/HomebrewTabRuntime/shape-probe.txt";
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
constexpr const char *kStoreProbeDir = "/user/data/KfcStoreProbe";
constexpr const char *kStoreExecutorReport =
    "/user/data/KfcStoreProbe/executor.txt";
constexpr const char *kExecutorNamesReport =
    "/user/data/KfcStoreProbe/executor-names.txt";
constexpr const char *kStoreSessionReport =
    "/user/data/KfcStoreProbe/session-probe.txt";
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
constexpr const char *kStoreSessionPathsRequest =
    "/user/data/KfcStoreProbe/session-paths.request";
constexpr const char *kStoreSessionPathsReport =
    "/user/data/KfcStoreProbe/session-paths.txt";
#endif
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
constexpr const char *kStoreSearchReport =
    "/user/data/KfcStoreProbe/search-transport.txt";
#endif
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if !defined(HBT_STORE_RESIDENT_VISUAL) || !HBT_STORE_RESIDENT_VISUAL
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
using GcHandleGetTarget = MonoObject *(*)(std::uint32_t);
using GcHandleFree = void (*)(std::uint32_t);
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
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
  GcHandleGetTarget gchandle_get_target = nullptr;
  GcHandleFree gchandle_free = nullptr;
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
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
homebrew_tab::ShapeProbe g_shape_probe;
uint64_t g_probe_generation = 0;
std::atomic<bool> g_shape_bridge_armed{false};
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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
// PUI.Application.Update is the only public-build publisher. The worker and
// install dispatcher read this process-lifetime, expiring scene snapshot.
homebrew_tab::StoreRecentSceneForeground g_store_ui_scene_foreground;
std::atomic<bool> g_store_ui_sampler_armed{false};
std::atomic<uint64_t> g_store_ui_last_sample_ms{0};
std::atomic<unsigned> g_store_ui_sample_count{0};
std::atomic<unsigned> g_store_ui_store_samples{0};
std::atomic<unsigned> g_store_ui_last_kind{0};
#endif
#endif
#endif
std::atomic<uint64_t> g_shape_install_ms{0};
std::atomic<uint64_t> g_shape_library_ms{0};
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
std::mutex g_store_saved_mutex;
std::string g_store_saved_js =
    "globalThis.__kfcStoreSavedStateV1=null;";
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
const std::string kStoreInstallPressObserverScript =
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
DetourHandle g_script_hook{};
DetourHandle g_console_hook{};
DetourHandle g_update_hook{};
using RunScript = void (*)(MonoObject *, MonoObject *);
using ConsoleLog = void (*)(MonoString *, int, void *, void *);
using Update = void (*)(MonoObject *);
RunScript g_script_original = nullptr;
ConsoleLog g_console_original = nullptr;
std::atomic<Update> g_update_original{nullptr};

#if defined(HBT_SHAPE_PROBE) && HBT_SHAPE_PROBE
const char kShapeProbeScript[] =
#include "shape_probe_js.inc"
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

#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
uint64_t monotonic_ms();
std::atomic<uint64_t> g_startup_trace_started_ms{0};

// Diagnostic builds keep a short ordered trace in addition to status.txt,
// which only contains the latest stage. The input is always a fixed literal.
// This file is private, bounded, and absent from release builds.
bool append_startup_trace(const char *stage, unsigned tick = 0) {
  if (!stage || !state_dir()) return false;
  constexpr const char *path =
      "/user/data/HomebrewTabRuntime/startup-trace-v11.txt";
  constexpr off_t kMaxTraceBytes = 16384;
  const int fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW, 0600);
  if (fd < 0) return false;
  struct stat file{};
  bool okay = fstat(fd, &file) == 0 && S_ISREG(file.st_mode) &&
      file.st_nlink == 1 && (file.st_uid == 0 || file.st_uid == geteuid()) &&
      (file.st_mode & 022) == 0 && file.st_size >= 0 &&
      file.st_size <= kMaxTraceBytes;
  const uint64_t now = monotonic_ms();
  uint64_t started = g_startup_trace_started_ms.load(std::memory_order_acquire);
  if (!started) {
    uint64_t empty = 0;
    (void)g_startup_trace_started_ms.compare_exchange_strong(
        empty, now, std::memory_order_acq_rel);
    started = g_startup_trace_started_ms.load(std::memory_order_acquire);
  }
  const uint64_t elapsed = now >= started ? now - started : 0;
  char line[128]{};
  const int length = std::snprintf(line, sizeof(line), "%llu %u %s\n",
      static_cast<unsigned long long>(elapsed), tick, stage);
  okay = okay && length > 0 && length < static_cast<int>(sizeof(line)) &&
      file.st_size + length <= kMaxTraceBytes &&
      write(fd, line, static_cast<std::size_t>(length)) == length &&
      fsync(fd) == 0;
  if (close(fd) != 0) okay = false;
  return okay;
}

#define STORE_STARTUP_TRACE(stage) do { \
  (void)append_startup_trace(stage); \
  status("startup_trace:" stage); \
} while (0)
#define STORE_WORKER_TRACE(stage) do { \
  if (trace_slow_ticks > 0 && trace_slow_ticks <= 10) \
    (void)append_startup_trace(stage, trace_slow_ticks); \
} while (0)
#else
#define STORE_STARTUP_TRACE(stage) ((void)0)
#define STORE_WORKER_TRACE(stage) ((void)0)
#endif

bool disabled() {
  struct stat st {};
  return stat(kDisabled, &st) == 0;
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

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
uint64_t monotonic_ms();

bool write_server_setup_marker(pid_t pid, uint64_t generation) {
  if (!generation || !state_dir()) return false;
  char text[80];
  const int length = std::snprintf(text, sizeof(text), "%d %llu\n", pid,
      static_cast<unsigned long long>(generation));
  if (length <= 0 || length >= static_cast<int>(sizeof(text))) return false;
  char temporary[] = "/user/data/HomebrewTabRuntime/server-setup.XXXXXX";
  const int fd = mkstemp(temporary);
  if (fd < 0) return false;
  bool okay = write(fd, text, static_cast<std::size_t>(length)) == length &&
              fchmod(fd, 0644) == 0 && fsync(fd) == 0;
  okay = close(fd) == 0 && okay;
  if (okay) okay = rename(temporary, kServerSetupMarker) == 0;
  if (!okay) (void)unlink(temporary);
  return okay;
}

bool server_setup_requested(pid_t pid, uint64_t generation) {
  static unsigned long long last_sequence = 0;
  // The request file normally does not exist. Avoid opening the absent
  // control directory on every ShellUI worker tick. The directory and opened
  // file are still verified below if a request appears.
  struct stat named{};
  if (lstat(kServerControlRequest, &named) != 0) return false;
  if (!S_ISREG(named.st_mode) || named.st_nlink != 1 ||
      named.st_uid != 0 || (named.st_mode & 022) != 0)
    return false;
  const int directory = open(kServerControlDir,
      O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
  if (directory < 0) return false;
  struct stat folder{};
  if (fstat(directory, &folder) != 0 || !S_ISDIR(folder.st_mode) ||
      folder.st_uid != 0 || (folder.st_mode & 022) != 0) {
    (void)close(directory);
    return false;
  }
  const int fd = openat(directory, "server-setup.request", O_RDONLY | O_NOFOLLOW);
  if (fd < 0) { (void)close(directory); return false; }
  struct stat info{};
  char text[96]{};
  const bool okay = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
      info.st_nlink == 1 && info.st_uid == 0 && (info.st_mode & 022) == 0 &&
      info.st_size > 0 && info.st_size < static_cast<off_t>(sizeof(text)) &&
      read(fd, text, sizeof(text) - 1) == info.st_size;
  (void)close(fd);
  (void)close(directory);
  if (!okay) return false;
  long long saved_pid = 0;
  unsigned long long saved_generation = 0;
  unsigned long long sequence = 0;
  if (std::sscanf(text, "%lld %llu %llu", &saved_pid, &saved_generation,
                  &sequence) != 3 || saved_pid != pid ||
      saved_generation != generation || sequence <= last_sequence)
    return false;
  last_sequence = sequence;
  return true;
}

bool probe_public_store_server(std::string_view origin) {
  if (!homebrew_tab::valid_public_store_origin(origin)) return false;
  (void)sceNetCtlInit();
  (void)sceNetInit();
  kfc::store_broker::Ps5HttpClient http;
  const auto reply = http.request("GET", std::string(origin) + "/api/health",
                                  {}, {}, 2048);
  return reply.reached && reply.status == 200 &&
      reply.body.find("\"ok\":true") != std::string::npos;
}

// The helper may still own an install or pairing on this boot. The editor only
// stages a replacement; a new boot isolates the complete old private runtime
// before binding the new origin and launching the helper.
bool stage_public_store_change(std::string_view origin) {
  if (mkdir("/system_tmp/HomebrewTab", 0755) != 0 && errno != EEXIST)
    return false;
  const int marker = open(kServerChangeBootMarker,
      O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (marker < 0 && errno != EEXIST) return false;
  if (marker >= 0 && close(marker) != 0) return false;
  return homebrew_tab::stage_next_public_store_origin(origin);
}

bool activate_staged_public_store_change() {
  STORE_STARTUP_TRACE("04a_pending_stat_begin");
  struct stat pending_file{};
  const int pending_stat = lstat(kPendingServerOrigin, &pending_file);
  const int pending_stat_errno = pending_stat == 0 ? 0 : errno;
  STORE_STARTUP_TRACE("04b_pending_stat_returned");
  if (pending_stat != 0) return pending_stat_errno == ENOENT;
  if (!S_ISREG(pending_file.st_mode) || pending_file.st_nlink != 1 ||
      !homebrew_tab::public_origin_detail::trusted_owner(pending_file) ||
      (pending_file.st_mode & 022) != 0)
    return false;
  STORE_STARTUP_TRACE("04c_pending_file_checked");
  const std::string pending = homebrew_tab::read_next_public_store_origin();
  STORE_STARTUP_TRACE("04d_pending_file_read");
  if (pending.empty()) return false;
  struct stat same_boot{};
  if (lstat(kServerChangeBootMarker, &same_boot) == 0) {
    status("server_change_waiting_for_reboot");
    return true;
  }
  if (errno != ENOENT) return false;
  const std::string current = homebrew_tab::read_public_store_origin();
  if (pending == current && homebrew_tab::ensure_native_store_origin(
          kPrivateStoreRuntime, pending)) {
    return unlink(kPendingServerOrigin) == 0;
  }
  // A dedicated 0700 backup holds the former runtime during rollback. After
  // successful binding we discard its pairing and identity files.
  char backup[] = "/user/data/KfcStoreRuntime.previous.XXXXXX";
  if (!mkdtemp(backup)) return false;
  if (rmdir(backup) != 0) return false;
  struct stat old{};
  bool moved = false;
  if (lstat(kPrivateStoreRuntime, &old) == 0) {
    if (!S_ISDIR(old.st_mode) || !homebrew_tab::public_origin_detail::trusted_owner(old) ||
        (old.st_mode & 077) != 0) return false;
    if (rename(kPrivateStoreRuntime, backup) != 0) return false;
    moved = true;
  } else if (errno != ENOENT) return false;
  if (homebrew_tab::ensure_native_store_origin(kPrivateStoreRuntime, pending) &&
      homebrew_tab::write_public_store_origin(pending)) {
    (void)unlink(kPendingServerOrigin);
    if (moved) {
      (void)unlink((std::string(backup) + "/pairing.json").c_str());
      (void)unlink((std::string(backup) + "/console-identity.json").c_str());
    }
    return true;
  }
  // Undo a newly created, unused private origin. Never delete the backup.
  (void)unlink("/user/data/KfcStoreRuntime/server-origin.txt");
  (void)rmdir(kPrivateStoreRuntime);
  if (moved) (void)rename(backup, kPrivateStoreRuntime);
  return false;
}

enum class ServerSetupResult { connected, staged, cancelled, failed };

ServerSetupResult save_public_store_choice(std::string_view origin,
                                           bool first_run) {
  if (!first_run && origin == g_store_origin) {
    if (!homebrew_tab::clear_next_public_store_origin()) {
      status("server_pending_change_could_not_be_cleared");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: could not cancel the staged server change.");
      return ServerSetupResult::failed;
    }
    status("server_change_cancelled; current_server_kept");
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: current server kept; staged change cleared.");
    return ServerSetupResult::connected;
  }
  if (first_run) {
    const char *failed_step = "unknown";
    int failed_errno = 0;
    if (!homebrew_tab::write_public_store_origin(origin,
            &failed_step, &failed_errno)) {
      char detail[160];
      std::snprintf(detail, sizeof(detail),
          "server_address_save_failed; step=%s errno=%d",
          failed_step, failed_errno);
      status(detail);
      LOG_ERROR("Store server address save failed: step=%s errno=%d",
                failed_step, failed_errno);
      if (g_store_notification_target) {
        char notice[180];
        std::snprintf(notice, sizeof(notice),
            "KFC Store: cannot save address (%s, error %d). Check /data/kfcstore.",
            failed_step, failed_errno);
        onion_notify(0, notice);
      }
      return ServerSetupResult::failed;
    }
    g_store_origin = origin;
    if (homebrew_tab::ensure_native_store_origin(kPrivateStoreRuntime, origin))
      return ServerSetupResult::connected;
  }
  if (stage_public_store_change(origin)) {
    status("server_change_saved; reboot_then_load_ELF");
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: server saved. Reboot, then load the ELF again.");
    return ServerSetupResult::staged;
  }
  status("server_change_save_failed");
  if (g_store_notification_target)
    onion_notify(0, "KFC Store: server change could not be saved.");
  return ServerSetupResult::failed;
}

ServerSetupResult prompt_public_store_server() {
  homebrew_tab::Ps5StoreImePlatform keyboard;
  homebrew_tab::NativeStoreLoginPrompt prompt(keyboard);
  for (;;) {
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: enter the backend IP and port in the PS5 keyboard.");
    if (!prompt.open("KFC Store server IP:port or HTTPS URL", false, 128)) {
      status("server_keyboard_unavailable; send_ELF_again_to_retry");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: keyboard unavailable. Send the ELF again to retry.");
      return ServerSetupResult::failed;
    }
    homebrew_tab::StorePromptResult outcome;
    const uint64_t opened_at = monotonic_ms();
    do {
      usleep(100000);
      outcome = prompt.poll();
      const uint64_t now = monotonic_ms();
      if (outcome == homebrew_tab::StorePromptResult::open && opened_at &&
          now >= opened_at && now - opened_at >= 120000) {
        prompt.close_and_clear();
        status("server_keyboard_timed_out; send_ELF_again_to_retry");
        if (g_store_notification_target)
          onion_notify(0, "KFC Store: keyboard timed out. Send ELF again to retry.");
        return ServerSetupResult::failed;
      }
    } while (outcome == homebrew_tab::StorePromptResult::open);
    if (outcome == homebrew_tab::StorePromptResult::cancelled) {
      status("server_setup_cancelled; send_ELF_again_to_retry");
      return ServerSetupResult::cancelled;
    }
    if (outcome != homebrew_tab::StorePromptResult::accepted) {
      status("server_keyboard_failed; send_ELF_again_to_retry");
      return ServerSetupResult::failed;
    }
    const std::string origin = homebrew_tab::normalize_public_store_origin_input(
        prompt.take_text_and_clear());
    if (origin.empty()) {
      status("invalid_server_address; retry_in_keyboard");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: invalid address. Use a LAN IP:port or HTTPS URL.");
      continue;
    }
    if (!probe_public_store_server(origin)) {
      status("server_connection_failed; retry_in_keyboard");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: server did not answer /api/health. Check IP and retry.");
      continue;
    }
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: server connected.");
    return save_public_store_choice(origin, true);
  }
}

// The editor runs one poll per normal worker tick, so an open PS5 keyboard
// cannot pause catalog refresh, install status, Search, or queue reconciliation.
class PublicStoreServerEditor {
public:
  PublicStoreServerEditor() : prompt_(keyboard_) {}

  void open() {
    if (active_) return;
    if (!prompt_.open("KFC Store server IP:port or HTTPS URL", false, 128)) {
      status("server_keyboard_unavailable; send_ELF_again_to_retry");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: keyboard unavailable. Close Store and send ELF again.");
      return;
    }
    active_ = true;
    opened_at_ = monotonic_ms();
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: enter a new backend address. Reboot after saving.");
  }

  void tick() {
    if (!active_) return;
    const uint64_t now = monotonic_ms();
    if (opened_at_ && now >= opened_at_ && now - opened_at_ >= 120000) {
      prompt_.close_and_clear();
      active_ = false;
      status("server_keyboard_timed_out; send_ELF_again_to_retry");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: keyboard timed out. Send ELF again to retry.");
      return;
    }
    const auto outcome = prompt_.poll();
    if (outcome == homebrew_tab::StorePromptResult::open) return;
    active_ = false;
    if (outcome == homebrew_tab::StorePromptResult::cancelled) {
      if (!homebrew_tab::clear_next_public_store_origin()) {
        status("server_pending_change_could_not_be_cleared");
        if (g_store_notification_target)
          onion_notify(0, "KFC Store: could not cancel the staged server change.");
        return;
      }
      status("server_change_cancelled; current_server_kept");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: current server kept; staged change cleared.");
      return;
    }
    if (outcome != homebrew_tab::StorePromptResult::accepted) {
      status("server_keyboard_failed; send_ELF_again_to_retry");
      return;
    }
    const std::string origin = homebrew_tab::normalize_public_store_origin_input(
        prompt_.take_text_and_clear());
    if (origin.empty()) {
      status("invalid_server_address; retry_in_keyboard");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: invalid address. Use a LAN IP:port or HTTPS URL.");
      open();
      return;
    }
    if (!probe_public_store_server(origin)) {
      status("server_connection_failed; retry_in_keyboard");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: server did not answer /api/health. Check IP and retry.");
      open();
      return;
    }
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: server connected.");
    (void)save_public_store_choice(origin, false);
  }

private:
  homebrew_tab::Ps5StoreImePlatform keyboard_;
  homebrew_tab::NativeStoreLoginPrompt prompt_;
  bool active_ = false;
  uint64_t opened_at_ = 0;
};
#endif

template <typename T> bool resolve(int handle, const char *name, T &out) {
  out = reinterpret_cast<T>(kernel_dynlib_dlsym(-1, handle, name));
  return out != nullptr;
}

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
void configure_store_notifications(pid_t pid) {
  const int kernel = get_module_handle(pid, "libkernel_sys.sprx");
  onion_notify_send_fn target = nullptr;
  if (kernel > 0 && resolve(kernel, "sceKernelSendNotificationRequest", target)) {
    g_store_notification_target = target;
    onion_notify_set_send(store_notification_send);
  } else {
    LOG_WARN("Store notifications unavailable: sender symbol missing");
  }
}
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
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
  (void)resolve(handle, "mono_object_to_string", g_mono.object_to_string);
  (void)resolve(handle, "mono_thread_current", g_mono.thread_current);
  (void)resolve(handle, "mono_thread_detach", g_mono.detach);
#endif
  (void)resolve(handle, "mono_class_from_mono_type", g_mono.class_from_type);
  (void)resolve(handle, "mono_class_is_enum", g_mono.class_is_enum);
  (void)resolve(handle, "mono_class_value_size", g_mono.class_value_size);
  (void)resolve(handle, "mono_gchandle_new", g_mono.gchandle_new);
  (void)resolve(handle, "mono_gchandle_get_target", g_mono.gchandle_get_target);
  (void)resolve(handle, "mono_gchandle_free", g_mono.gchandle_free);
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL && \
    (!defined(HBT_STORE_VISUAL_ONLY_BGS) || !HBT_STORE_VISUAL_ONLY_BGS || \
     (defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL))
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

bool resolve_methods(uint64_t &run_address) {
  MonoImage *react = dll_image("ReactNative.PUI.dll");
  if (!react) {
    LOG_ERROR("Mono shape: ReactNative.PUI.dll missing");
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
  std::string run_arg;
  if (!method_shape("get_Name/0", g_get_name, "System.String") ||
      !method_shape("EvalScript/2", g_eval, "System.Void", "System.String",
                    "System.String") ||
      !method_shape("RunScript/1", run, "System.Void", nullptr, nullptr,
                    &run_arg))
    return false;
  LOG_INFO("Mono RunScript bundle type: %s", run_arg.c_str());
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  g_store_run_arg = homebrew_tab::describe_store_run_arg(run_arg);
#endif
  run_address = g_mono.compile(run);
  return run_address != 0;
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
  // Handle known Store bridge markers before forwarding ordinary logs.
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
  if (!shape_probe_opted_in() && !store_visual_probe_opted_in()) return false;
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

#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE && \
    defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
bool read_current_nearest_app_scene(std::string &out);
#endif

// Called by PUI.Application.Update on ShellUI's managed UI thread, never by
// the injector worker or Home's JavaScript executor.
void update_hook(MonoObject *instance) {
  Update original = g_update_original.load(std::memory_order_acquire);
  if (original) original(instance);
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE && \
    defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
  // The managed scene getters have a main-thread contract. Capture only from
  // this PUI Update frame, then let all native workers consume the snapshot.
  // An unavailable result replaces a prior Store result and fails closed.
  if (g_store_ui_sampler_armed.load(std::memory_order_acquire) &&
      g_store_install_eval.load(std::memory_order_acquire)) {
    const uint64_t now = monotonic_ms();
    const uint64_t last = g_store_ui_last_sample_ms.load(
        std::memory_order_relaxed);
    if (now && (!last || now < last || now - last >= 100)) {
      g_store_ui_last_sample_ms.store(now, std::memory_order_relaxed);
      std::string scene;
      const auto kind = read_current_nearest_app_scene(scene)
          ? homebrew_tab::classify_store_native_scene(scene)
          : homebrew_tab::StoreNativeSceneKind::unavailable;
      g_store_ui_scene_foreground.publish_sample(
          kind, std::chrono::steady_clock::now());
      g_store_ui_last_kind.store(static_cast<unsigned>(kind),
                                std::memory_order_release);
      g_store_ui_sample_count.fetch_add(1, std::memory_order_release);
      if (kind == homebrew_tab::StoreNativeSceneKind::store)
        g_store_ui_store_samples.fetch_add(1, std::memory_order_release);
    }
  }
#endif
}


#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE && \
    defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
void trace_public_store_scene_sampler(const char *stage, unsigned value = 0) {
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
  (void)append_startup_trace(stage, value);
#else
  (void)stage;
  (void)value;
#endif
}

#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
// Read-only fallback diagnostic. Inspect the natural focus getter target when
// Update cannot be detoured; never call the getter or change install state.
void probe_public_focus_scene_target(pid_t pid) {
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  if (!pui) {
    trace_public_store_scene_sampler("ui.focus_pui_image_missing");
    return;
  }
  MonoClass *app = g_mono.klass(pui, "Sce.PlayStation.PUI", "Application");
  if (!app) {
    trace_public_store_scene_sampler("ui.focus_application_class_missing");
    return;
  }
  MonoMethod *getter = g_mono.method(app, "get_FocusActiveScene", 0);
  if (!getter) {
    trace_public_store_scene_sampler("ui.focus_method_missing");
    return;
  }
  MonoMethodSignature *signature = g_mono.method_signature(getter);
  if (!signature) {
    trace_public_store_scene_sampler("ui.focus_signature_missing");
    return;
  }
  const unsigned parameters = g_mono.param_count(signature);
  uint32_t implementation_flags = 0;
  const bool is_static =
      (g_mono.method_flags(getter, &implementation_flags) & 0x0010u) != 0;
  const std::string returns = type_name(g_mono.return_type(signature));
  // Preserve the observed signature shape in one bounded numeric field:
  // low byte=parameter count; bit 8=static; bit 9=void/unknown;
  // bit 10=return name contains Scene.
  const unsigned shape = (parameters & 0xffu) |
      (is_static ? 0x100u : 0u) |
      (returns.empty() || returns == "System.Void" ? 0x200u : 0u) |
      (returns.find("Scene") != std::string::npos ? 0x400u : 0u);
  trace_public_store_scene_sampler("ui.focus_signature", shape);
  if (parameters != 0 || is_static || returns.empty() ||
      returns == "System.Void") return;
  const uint64_t address = g_mono.compile(getter);
  if (!address) {
    trace_public_store_scene_sampler("ui.focus_compile_zero");
    return;
  }
  char address_stage[64]{};
  const int address_length = std::snprintf(address_stage,
      sizeof(address_stage), "ui.focus_address_%llx",
      static_cast<unsigned long long>(address));
  if (address_length > 0 &&
      address_length < static_cast<int>(sizeof(address_stage)))
    trace_public_store_scene_sampler(address_stage);
  uint8_t original[16] = {};
  TargetCheck target_check{};
  const bool safe = safe_target(pid, address, original, &target_check);
  trace_public_store_scene_sampler(safe ? "ui.focus_target_safe" :
      "ui.focus_target_reject", static_cast<unsigned>(target_check.reason));
  char target_meta[96]{};
  const int meta_length = std::snprintf(target_meta, sizeof(target_meta),
      "ui.focus_target_meta_%d_%d_%d",
      target_check.first_protection, target_check.last_protection,
      target_check.copy_result);
  if (meta_length > 0 && meta_length < static_cast<int>(sizeof(target_meta)))
    trace_public_store_scene_sampler(target_meta);
  if (target_check.copied) {
    char hex[33]{};
    char stage[64]{};
    target_bytes_hex(original, true, hex);
    const int length = std::snprintf(stage, sizeof(stage),
        "ui.focus_first16_%s", hex);
    if (length > 0 && length < static_cast<int>(sizeof(stage)))
      trace_public_store_scene_sampler(stage);
  }
}
#endif

// Public Install uses exact scene evidence from the PUI UI thread. Refuse a
// foreign Update patch instead of chaining an unknown HEN callback. The Store
// visual hook remains available, while the scene snapshot stays unavailable.
bool install_public_store_scene_sampler(pid_t pid) {
  MonoImage *pui = dll_image("Sce.PlayStation.PUI.dll");
  if (!pui) {
    trace_public_store_scene_sampler("ui.pui_image_missing");
    return false;
  }
  MonoClass *app = pui ? g_mono.klass(
      pui, "Sce.PlayStation.PUI", "Application") : nullptr;
  if (!app) {
    trace_public_store_scene_sampler("ui.application_class_missing");
    return false;
  }
  MonoMethod *update = app ? g_mono.method(app, "Update", 0) : nullptr;
  if (!update) {
    trace_public_store_scene_sampler("ui.update_method_missing");
    return false;
  }
  if (!method_shape("PUI.Application.Update/0", update, "System.Void")) {
    trace_public_store_scene_sampler("ui.update_shape_unknown");
    return false;
  }
  const uint64_t address = g_mono.compile(update);
  if (!address) {
    trace_public_store_scene_sampler("ui.update_compile_zero");
    return false;
  }
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
  char address_stage[64]{};
  const int address_length = std::snprintf(address_stage,
      sizeof(address_stage), "ui.update_address_%llx",
      static_cast<unsigned long long>(address));
  if (address_length > 0 &&
      address_length < static_cast<int>(sizeof(address_stage)))
    trace_public_store_scene_sampler(address_stage);
#endif
  uint8_t original[16] = {};
  TargetCheck target_check{};
  if (!safe_target(pid, address, original, &target_check)) {
    trace_public_store_scene_sampler("ui.update_target_reject",
        static_cast<unsigned>(target_check.reason));
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    char target_meta[96]{};
    const int meta_length = std::snprintf(target_meta, sizeof(target_meta),
        "ui.update_target_meta_%d_%d_%d",
        target_check.first_protection, target_check.last_protection,
        target_check.copy_result);
    if (meta_length > 0 && meta_length < static_cast<int>(sizeof(target_meta)))
      trace_public_store_scene_sampler(target_meta);
    if (target_check.copied) {
      char hex[33]{};
      char stage[64]{};
      target_bytes_hex(original, true, hex);
      const int length = std::snprintf(stage, sizeof(stage),
          "ui.update_first16_%s", hex);
      if (length > 0 && length < static_cast<int>(sizeof(stage)))
        trace_public_store_scene_sampler(stage);
    }
#endif
    LOG_WARN("Store scene sampler: PUI.Update occupied or unknown");
    return false;
  }
  trace_public_store_scene_sampler("ui.update_target_safe");
  if (!monotonic_ms()) {
    trace_public_store_scene_sampler("ui.clock_unavailable");
    return false;
  }
  if (!PrepareDetour(address, reinterpret_cast<void *>(&update_hook),
                     &g_update_hook, false)) {
    trace_public_store_scene_sampler("ui.detour_prepare_failed");
    return false;
  }
  if (std::memcmp(g_update_hook.patch.expected, original, sizeof(original))) {
    trace_public_store_scene_sampler("ui.update_target_changed");
    AbortDetour(&g_update_hook);
    return false;
  }
  g_update_original.store(reinterpret_cast<Update>(g_update_hook.trampoline),
                          std::memory_order_release);
  if (!g_update_original.load(std::memory_order_acquire)) {
    trace_public_store_scene_sampler("ui.update_trampoline_missing");
    AbortDetour(&g_update_hook);
    return false;
  }
  if (!CommitDetour(&g_update_hook, false)) {
    trace_public_store_scene_sampler("ui.detour_commit_failed");
    AbortDetour(&g_update_hook);
    g_update_original.store(nullptr, std::memory_order_release);
    return false;
  }
  trace_public_store_scene_sampler("ui.detour_committed");
  g_store_ui_sampler_armed.store(true, std::memory_order_release);
  LOG_INFO("Store scene sampler armed on PUI UI thread");
  return true;
}
#endif

std::string utf8(MonoString *s) {
  if (!s) return {};
  char *text = g_mono.utf8(s);
  if (!text) return {};
  std::string result(text);
  g_mono.free(text);
  return result;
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

#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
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
  MonoClass *klass = g_mono.class_name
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
#endif

void run_script_hook(MonoObject *executor, MonoObject *bundle) {
  // Trace on the native worker only. fsync from a managed UI callback can
  // stall the exact thread whose scene state we need to observe.
  const auto trace_script = [](const char *) {};
  trace_script("script.entry");
  MonoObject *exception = nullptr;
  MonoObject *name = g_mono.invoke(g_get_name, executor, nullptr, &exception);
  trace_script(exception ? "script.name_exception" : "script.name_returned");
  const std::string app =
      exception ? std::string() : utf8(reinterpret_cast<MonoString *>(name));
  trace_script("script.name_decoded");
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
  (void)g_executor_names.record(app);
  homebrew_tab::StoreExecutorPreludeLease store_lease(g_store_prelude_gate, app);
  const bool probe_store = store_lease.active();
  trace_script(probe_store ? "script.path_store" : "script.path_other");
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
              g_store_search_press_channel.arm(nonce);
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
          executor, kStoreInstallPressObserverScript.c_str(),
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
      // FocusActiveScene may still be Home while this Store Elysion bundle
      // starts. Record the recent UI-thread sample if available. Native
      // dispatch requires a fresh Store sample before install or consent.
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
      (void)eval_store_visual(executor,
                              kStoreInstallPressObserverScript.c_str(),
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
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
      // The first Store bundle often runs before the native helper finishes
      // activation. Keep its inert observer in this JS realm and let it read
      // the native-issued arm from the nonce-bound local status endpoint.
      // The relay only observes state; native foreground and press gates still
      // decide whether an install request can be dispatched.
      if (g_store_install_observer_eval.load(std::memory_order_acquire) == 1 &&
          g_store_bgs_adapter_eval.load(std::memory_order_relaxed) == 1) {
        char status_nonce[33]{};
        {
          std::lock_guard<std::mutex> lock(g_store_login_status_nonce_mutex);
          std::memcpy(status_nonce, g_store_login_status_nonce,
                      sizeof(status_nonce));
        }
        bool valid_nonce = status_nonce[32] == 0;
        for (std::size_t i = 0; i < 32; ++i)
          valid_nonce = valid_nonce &&
              ((status_nonce[i] >= '0' && status_nonce[i] <= '9') ||
               (status_nonce[i] >= 'a' && status_nonce[i] <= 'f'));
        if (valid_nonce) {
          char late_arm[192]{};
          const int count = std::snprintf(late_arm, sizeof(late_arm),
              "var o=globalThis.__kfcStoreInstallPressObserverV1;"
              "if(!o||!o.startLateArm('%s'))"
              "throw new Error('install-late-arm');", status_nonce);
          if (count > 0 && count < static_cast<int>(sizeof(late_arm)))
            (void)eval_store_visual(executor, late_arm,
                "kfc-store-install-late-arm.js");
        }
        sodium_memzero(status_nonce, sizeof(status_nonce));
      }
#endif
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
  trace_script("script.original_begin");
  g_script_original(executor, bundle);
  trace_script("script.original_return");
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
  trace_script("script.return");
}


bool write_shape_probe_report(const std::string &report) {
  if (report.empty() || report.size() > 32 * 1024 || !state_dir()) return false;
  char tmp[] = "/user/data/HomebrewTabRuntime/shape-probe.txt.XXXXXX";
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
  if (ok) ok = rename(tmp, kShapeProbeReport) == 0;
  if (!ok) unlink(tmp);
  return ok;
}

#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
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
      g_store_executor_ready.load(std::memory_order_acquire),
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
  if (ok) ok = fsync(fd) == 0;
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
  if (ok) ok = fsync(fd) == 0;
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
  if (ok) ok = fsync(fd) == 0;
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
#if defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
using ScenePins = homebrew_tab::MonoPinnedObjectSet<MonoObject, 9>;
using AppPin = homebrew_tab::MonoPinnedObjectSet<MonoObject, 1>;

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


// Only PUI.Application.Update may invoke this managed scene walk in a public
// build. The worker and install dispatcher consume its expiring snapshot.
[[maybe_unused]] bool read_current_nearest_app_scene(std::string &out) {
  // Refuse a concurrent read without waiting on another thread. A managed
  // getter may itself need the UI thread to progress.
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
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
int current_install_scene_code() {
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  // The first Store RunScript may precede the next PUI.Update frame. This is
  // diagnostic only; authorization requires a later fresh UI-thread sample.
  return g_store_ui_scene_foreground.is_current_store() ? 1 : 0;
#else
  std::string scene;
  if (!read_current_nearest_app_scene(scene)) return 0;
  if (homebrew_tab::classify_store_native_scene(scene) ==
      homebrew_tab::StoreNativeSceneKind::store) return 1;
  if (scene == "Render.NPXS40002 : AppScene") return 2;
  if (scene == "Render.NPXS40071 : AppScene") return 3;
  return 4;
#endif
}
#endif
#endif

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

void keep_alive(bool allow_store_helper = false) {
  STORE_STARTUP_TRACE("20_worker_entry");
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
  unsigned trace_slow_ticks = 0;
#endif
  (void)allow_store_helper;
  uint64_t last_probe_write = 0;
  uint32_t last_shape_count = 0;
#if defined(HBT_STORE_SEARCH_PROBE) && HBT_STORE_SEARCH_PROBE
  bool search_report_written = false;
  unsigned search_report_revision = 0;
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  const uint64_t helper_start_clock = allow_store_helper ? monotonic_ms() : 0;
  const uint64_t helper_start_due_ms = helper_start_clock ?
      helper_start_clock + 3000 : 0;
  bool helper_start_attempted = false;
  uint64_t last_account_refresh_ms = helper_start_clock;
  bool last_account_signed_in = false;
  homebrew_tab::StoreResidentResult last_account_result =
      homebrew_tab::StoreResidentResult::unavailable;
  homebrew_tab::StoreAccountState last_account_state =
      homebrew_tab::StoreAccountState::signed_out;
  std::string last_account_console_id;
  uint64_t last_helper_retry_ms = 0;
  homebrew_tab::StoreResidentHelperLiveness helper_liveness;
  homebrew_tab::Ps5StoreResidentIo periodic_io;
  homebrew_tab::StorePeriodicResidentReader periodic_reader(periodic_io);
  uint64_t last_visual_refresh_ms = 0;
  uint64_t last_visual_report_ms = 0;
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  bool notified_catalog_ready = false;
  bool notified_catalog_unavailable = false;
  bool notified_store_applied = false;
  bool notified_store_unapplied = false;
  uint64_t store_script_observed_ms = 0;
#endif
  uint64_t last_queue_refresh_ms = 0;
  homebrew_tab::StoreResidentStatus last_helper_status;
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
  auto &direct_install_foreground = g_store_ui_scene_foreground;
  auto &direct_install_dispatch_foreground = g_store_ui_scene_foreground;
  homebrew_tab::Ps5StoreImePlatform direct_install_ime;
  homebrew_tab::StoreInstallImeConsent direct_install_consent(
      direct_install_ime);
  homebrew_tab::StoreInstallRuntimeCoordinator direct_install(
      direct_install_io, direct_install_foreground, direct_install_consent,
      g_store_install_bridge, g_store_press_channel,
      &direct_install_dispatch_foreground);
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
      owner_.before_helper_stop();
      key_exhausted_ = true;
    }
    void after_helper_launch(
        homebrew_tab::StoreResidentLaunchKeyResult result,
        std::array<std::uint8_t, 32> &candidate) noexcept override {
      clear_ui();
      owner_.after_helper_launch(result, candidate);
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
    STORE_WORKER_TRACE("helper.ensure_enter");
    const auto result =
        homebrew_tab::ensure_store_resident_helper_with_private_key(
            io, candidate);
    STORE_WORKER_TRACE("helper.ensure_return");
    direct_install_lifecycle.after_helper_launch(result, candidate);
    return result != homebrew_tab::StoreResidentLaunchKeyResult::failed;
  };
  STORE_STARTUP_TRACE("21_install_core_constructed");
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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  PublicStoreServerEditor server_editor;
#endif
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
  STORE_STARTUP_TRACE("22_login_core_constructed");
#if (defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION) || \
    (defined(HBT_STORE_WORKER_EVAL_UNSAFE) && HBT_STORE_WORKER_EVAL_UNSAFE)
  std::array<char, 37> active_login_detail{};
#endif
  homebrew_tab::StoreLiveVisualLoopbackListener login_status_listener(
      g_store_live_visual);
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
      &last_account_console_id, &last_visual_refresh_ms,
      &last_queue_refresh_ms, &last_helper_status, &periodic_reader](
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
      periodic_reader.advance_generation();
      last_visual_refresh_ms = 0;
      last_queue_refresh_ms = 0;
      last_helper_status = {};
    }
    last_account_result = account.result;
    last_account_state = account.state;
    last_account_console_id = account.console_id;
    const std::string next = current_store_account_script(account);
    {
      std::lock_guard<std::mutex> lock(g_store_account_mutex);
      g_store_account_js = next;
    }
    last_account_signed_in =
        account.result == homebrew_tab::StoreResidentResult::ready &&
        account.state == homebrew_tab::StoreAccountState::signed_in;
    if (!last_account_signed_in) {
      // A later approval must not briefly expose another account's old queue
      // or saved list while its first fresh auxiliary request is pending.
      last_queue_refresh_ms = 0;
      {
        std::lock_guard<std::mutex> lock(g_store_queue_mutex);
        g_store_queue_js = "globalThis.__kfcStoreQueueStateV1=null;";
      }
      {
        std::lock_guard<std::mutex> lock(g_store_saved_mutex);
        g_store_saved_js = "globalThis.__kfcStoreSavedStateV1=null;";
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
  bool probe_written = false;
  bool shape_final_written = false;
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  bool store_executor_write_attempted = false;
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
  unsigned visual_samples_written = 0;
  bool visual_canary_written = false;
  bool visual_final_written = false;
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
#endif
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
  uint64_t last_keep_alive_slow_ms = 0;
#endif
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
  const uint64_t trace_worker_started_ms = monotonic_ms();
  bool trace_first_tick = false;
  bool trace_second_tick = false;
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
  unsigned trace_scene_iterations = 0;
  unsigned trace_scene_reads = 0;
#else
  bool trace_ui_first_sample = false;
  bool trace_ui_first_store = false;
#endif
#endif
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  bool trace_first_control_check = false;
#endif
  bool trace_ten_seconds = false;
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
  bool trace_helper_retry = false;
#endif
#endif
  STORE_STARTUP_TRACE("23_worker_loop_enter");
  for (;;) {
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
    // Publish the native focused-app result from the existing ShellUI worker.
    // The dedicated install dispatcher reads only this <=500 ms snapshot.
#endif
    usleep(250000);
#if !defined(HBT_STORE_PUBLIC_BUILD) || !HBT_STORE_PUBLIC_BUILD
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    const bool trace_scene_iteration = trace_scene_iterations < 16;
    if (trace_scene_iteration)
      (void)append_startup_trace("scene.iteration", ++trace_scene_iterations);
#endif
    // There is no Store install action before the Store script is installed.
    // Do not invoke managed PUI scene getters while ShellUI is at Home.
    if (g_store_install_eval.load(std::memory_order_acquire)) {
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
      const bool trace_scene_read = trace_scene_reads < 16;
      if (trace_scene_read)
        (void)append_startup_trace("scene.read_begin", ++trace_scene_reads);
#endif
      const auto focus_kind = direct_install_foreground.is_current_store()
          ? homebrew_tab::StoreNativeSceneKind::store
          : homebrew_tab::StoreNativeSceneKind::other;
      direct_install_dispatch_foreground.publish_sample(
          focus_kind, std::chrono::steady_clock::now());
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
      if (trace_scene_read)
        (void)append_startup_trace("scene.read_end", trace_scene_reads);
#endif
    }
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    else if (trace_scene_iteration)
      (void)append_startup_trace("scene.skip_before_store", trace_scene_iterations);
#endif
#else
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    // Sampling itself stays on PUI.Update. Only this native worker writes the
    // bounded trace, so there is no file I/O in the UI callback.
    const unsigned ui_samples = g_store_ui_sample_count.load(
        std::memory_order_acquire);
    if (ui_samples && !trace_ui_first_sample) {
      trace_ui_first_sample = true;
      (void)append_startup_trace("ui.first_sample", ui_samples);
      (void)append_startup_trace("ui.scene_kind",
          g_store_ui_last_kind.load(std::memory_order_acquire));
    }
    const unsigned ui_store_samples = g_store_ui_store_samples.load(
        std::memory_order_acquire);
    if (ui_store_samples && !trace_ui_first_store) {
      trace_ui_first_store = true;
      (void)append_startup_trace("ui.first_store", ui_store_samples);
    }
#endif
#endif
    const uint64_t keep_alive_now = monotonic_ms();
    if (keep_alive_now && last_keep_alive_slow_ms &&
        keep_alive_now >= last_keep_alive_slow_ms &&
        keep_alive_now - last_keep_alive_slow_ms < 1000)
      continue;
    last_keep_alive_slow_ms = keep_alive_now;
#else
    sleep(1);
#endif
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_slow_ticks <= 10) ++trace_slow_ticks;
    STORE_WORKER_TRACE("loop.begin");
    if (!trace_first_tick) {
      trace_first_tick = true;
      STORE_STARTUP_TRACE("24_first_worker_tick");
    } else if (!trace_second_tick) {
      trace_second_tick = true;
      STORE_STARTUP_TRACE("24j_second_worker_tick");
    }
    const uint64_t trace_now_ms = monotonic_ms();
    if (!trace_ten_seconds && trace_worker_started_ms && trace_now_ms &&
        trace_now_ms >= trace_worker_started_ms &&
        trace_now_ms - trace_worker_started_ms >= 10000) {
      trace_ten_seconds = true;
      STORE_STARTUP_TRACE("29_worker_ten_seconds");
    }
#endif
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
    STORE_WORKER_TRACE("control.begin");
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    const bool trace_control_check = !trace_first_control_check;
    trace_first_control_check = true;
    if (trace_control_check) STORE_STARTUP_TRACE("24a_editor_tick_begin");
#endif
    server_editor.tick();
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_control_check) STORE_STARTUP_TRACE("24b_editor_tick_returned");
    if (trace_control_check) STORE_STARTUP_TRACE("24c_request_check_begin");
#endif
    const bool setup_requested = server_setup_requested(getpid(), g_probe_generation);
    STORE_WORKER_TRACE("control.done");
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_control_check) STORE_STARTUP_TRACE("24d_request_check_returned");
#endif
    if (setup_requested) {
      const bool helper_install_active =
          last_helper_status.result == homebrew_tab::StoreResidentResult::ready &&
          (last_helper_status.state == "accepted" ||
           last_helper_status.state == "uncertain" ||
           last_helper_status.state == "busy");
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      if (helper_install_active || direct_install.has_active_install_or_queue()) {
#else
      if (helper_install_active) {
#endif
        status("server_editor_deferred; install_or_queue_active");
        if (g_store_notification_target)
          onion_notify(0, "KFC Store: wait for installs and queue to finish, then send ELF again.");
      } else
      if (login_ime.diagnostic().active
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
          || direct_install_ime.diagnostic().active
#endif
          ) {
        status("server_editor_deferred; another_keyboard_active");
        if (g_store_notification_target)
          onion_notify(0, "KFC Store: close the current keyboard, then send ELF again.");
      } else {
        server_editor.open();
      }
    }
#endif
#if defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
    const uint64_t account_now = monotonic_ms();
    if (!helper_start_attempted && helper_start_due_ms && account_now &&
        account_now >= helper_start_due_ms) {
      STORE_WORKER_TRACE("helper.due");
      STORE_STARTUP_TRACE("25_helper_launch_begin");
      // Start the embedded helper only after both mandatory detours and the
      // marker are live. The short delay lets the outer port-9021 load unwind.
      helper_start_attempted = true;
      last_helper_retry_ms = account_now;
      periodic_reader.advance_generation();
      g_store_helper_launch_attempted.store(true, std::memory_order_release);
      (void)sceNetCtlInit();
      (void)sceNetInit();
      STORE_WORKER_TRACE("helper.net_ready");
      homebrew_tab::Ps5StoreResidentIo helper_io;
      STORE_WORKER_TRACE("helper.call_begin");
      g_store_helper_control_ready.store(
          ensure_helper_for_worker(helper_io),
          std::memory_order_release);
      STORE_WORKER_TRACE("helper.call_return");
      STORE_STARTUP_TRACE("26_helper_launch_returned");
      STORE_WORKER_TRACE("helper.account_begin");
      publish_store_account(
          homebrew_tab::fetch_store_account_state(helper_io));
      STORE_WORKER_TRACE("helper.account_return");
      STORE_STARTUP_TRACE("27_account_state_published");
      last_account_refresh_ms = monotonic_ms();
      (void)write_store_visual_report(g_store_visual_load,
                                      g_store_visual_bytes);
      STORE_STARTUP_TRACE("28_initial_helper_block_done");
    }
    if (helper_start_attempted && account_now &&
        !g_store_helper_control_ready.load(std::memory_order_acquire) &&
        account_now >= last_helper_retry_ms &&
        account_now - last_helper_retry_ms >=
            (homebrew_tab::store_resident_helper_launch_pending() ?
                 3000u : 15000u)) {
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
      if (!trace_helper_retry) STORE_STARTUP_TRACE("30_helper_retry_begin");
#endif
      last_helper_retry_ms = account_now;
      periodic_reader.advance_generation();
      last_visual_refresh_ms = 0;
      last_queue_refresh_ms = 0;
      last_helper_status = {};
      homebrew_tab::Ps5StoreResidentIo helper_io;
      g_store_helper_control_ready.store(
          ensure_helper_for_worker(helper_io),
          std::memory_order_release);
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
      if (!trace_helper_retry) {
        trace_helper_retry = true;
        STORE_STARTUP_TRACE("31_helper_retry_returned");
      }
#endif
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
    if (account_now &&
        !login_status_listener.active() &&
        (!last_login_status_listener_start_ms ||
         (account_now >= last_login_status_listener_start_ms &&
          account_now - last_login_status_listener_start_ms >= 15000))) {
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
      bool status_listener_started = false;
      if (status_nonce[32] == 0) {
        STORE_WORKER_TRACE("status.start_begin");
        status_listener_started =
            login_status_listener.start(status_nonce, 19182, true);
        STORE_WORKER_TRACE("status.start_end");
      }
      if (status_listener_started) {
        if (login_status_listener_starts < 0xffffffffu)
          ++login_status_listener_starts;
      }
      sodium_memzero(status_nonce, sizeof(status_nonce));
    }
#endif
#if (defined(HBT_STORE_NATIVE_LOGIN_ACTION) && HBT_STORE_NATIVE_LOGIN_ACTION) || \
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
      const bool helper_launch_due_for_login = helper_start_due_ms &&
          account_now && account_now >= helper_start_due_ms;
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
          g_store_helper_launch_attempted.store(true,
                                                 std::memory_order_release);
          periodic_reader.advance_generation();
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
    auto poll_login_status_listener = [&] {
      if (!login_status_listener.active()) return;
      login_status_listener.set_form_status(native_login.form_status());
      if (!live_account_status_json.empty())
        login_status_listener.set_account_state_json(live_account_status_json);
#if defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE
      bool install_signed_in = false;
      {
        std::lock_guard<std::mutex> lock(g_store_account_mutex);
        install_signed_in = g_store_account_js.find("state:'signed_in'") !=
            std::string::npos;
      }
      last_install_status_signed_in = install_signed_in;
      // Until the Store script has run, there is no install action to
      // authorize. Keep the status unavailable before the UI-thread sampler
      // sees the Store, without invoking managed PUI getters on this worker.
      if (g_store_install_eval.load(std::memory_order_acquire)) {
        STORE_WORKER_TRACE("status.scene_begin");
        last_install_status_scene =
            direct_install_foreground.is_current_store();
        STORE_WORKER_TRACE("status.scene_end");
      } else {
        last_install_status_scene = false;
        STORE_WORKER_TRACE("status.scene_skipped");
      }
      login_status_listener.set_install_status_json(
          direct_install.status_only_json(install_signed_in,
              last_install_status_scene));
      const auto arm_epoch = g_store_install_ui_epoch.load(
          std::memory_order_acquire);
      login_status_listener.set_install_arm_available(
          install_signed_in && last_install_status_scene &&
          direct_install.observer_arm_delivery_ready(arm_epoch));
#endif
      STORE_WORKER_TRACE("status.poll_begin");
      login_status_listener_last_result =
          login_status_listener.poll_once(monotonic_ms());
      STORE_WORKER_TRACE("status.poll_end");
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
    if (g_store_search_press_channel.take_recent(&press_sequence,
                                                  &base_nonce)) {
      std::string executor_name;
      bool exact_store = false;
      {
        std::lock_guard<std::mutex> lock(g_store_search_executor_mutex);
        exact_store = g_store_search_executor_handle &&
            homebrew_tab::is_store_executor(g_store_search_executor_name);
        if (exact_store) executor_name = g_store_search_executor_name;
      }
      // The header Search icon can belong to an earlier, still-live Store
      // executor after a nested page launches another RunScript. The press
      // channel supplies that exact executor's nonce; the matching mailbox
      // client consumes the query in its own JS context.
      const bool action_armed = mailbox_revision != 0 && exact_store &&
          g_store_executor_ready.load(std::memory_order_acquire) &&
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
          search_action_executor_name = executor_name;
          search_request_nonce.swap(request_nonce);
          g_store_search_mailbox_action_revision.store(
              mailbox_revision, std::memory_order_release);
          g_store_search_ime_open.fetch_add(1,
                                            std::memory_order_relaxed);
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
      const bool armed = !query.empty() &&
          g_store_search_mailbox.arm(search_request_nonce);
      const bool published = armed && g_store_search_mailbox.publish(query);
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
        (void)sceNetInit();
        if (search_listener.start(g_store_search_mailbox,
                                  search_request_nonce,
                                  monotonic_ms(), 19180))
          g_store_search_mailbox_listen_started.fetch_add(
              1, std::memory_order_relaxed);
        else {
          g_store_search_mailbox_errors.fetch_add(1,
                                                  std::memory_order_relaxed);
          g_store_search_mailbox.disarm();
        }
      } else {
        g_store_search_mailbox_errors.fetch_add(1,
                                                std::memory_order_relaxed);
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
      g_store_search_mailbox.disarm();
      g_store_search_revision.fetch_add(1, std::memory_order_release);
    }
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
    // The exact Store observer reports readiness from the UI thread only
    // after module #1457 is decorated. Focus can still be transitioning when
    // that marker arrives, so keep the verified epoch briefly and complete
    // the fresh scene snapshot check on this worker. A stale helper epoch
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
        g_store_install_eval.load(std::memory_order_acquire) &&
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
    // Its authenticated KFCQR and KFS2 checks still require a recent exact
    // Store scene sample. A first Store open may finish
    // before this worker runs; the prepared observer catches the next open.
    if (helper_start_attempted &&
        g_store_helper_control_ready.load(std::memory_order_acquire) &&
        !direct_install_key_exhausted &&
        !g_store_install_ui_epoch.load(std::memory_order_acquire) &&
        account_now >= last_direct_install_attempt_ms &&
        (!last_direct_install_attempt_ms ||
         account_now - last_direct_install_attempt_ms >= 3000) &&
        g_store_install_eval.load(std::memory_order_acquire) &&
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
        }
      }
    }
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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_control_check) STORE_STARTUP_TRACE("24g_visual_block_returned");
#endif
    STORE_WORKER_TRACE("visual.done");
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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_FULL_VISUAL) && HBT_STORE_FULL_VISUAL
    if (allow_store_helper && g_store_notification_target && now) {
      // Keep toasts on this native worker, never inside the Store RunScript
      // callback. A ready marker only means hooks committed; these signals
      // describe later catalog and Store-script milestones separately.
      if (!notified_catalog_ready && g_store_resident_projection_valid &&
          g_store_visual_ready) {
        onion_notify(0, "KFC Store: catalog ready (%u packages). Open or reopen Store.",
                     g_store_resident_product_count);
        notified_catalog_ready = true;
      } else if (!notified_catalog_unavailable && !notified_catalog_ready &&
                 helper_start_attempted && helper_start_due_ms &&
                 now >= helper_start_due_ms &&
                 now - helper_start_due_ms >= 30000) {
        onion_notify(0, "KFC Store: still waiting for catalog. Check backend if it persists.");
        notified_catalog_unavailable = true;
      }
      if (g_store_executor_ready.load(std::memory_order_acquire)) {
        if (g_store_full_install_eval.load(std::memory_order_acquire) == 1) {
          if (!notified_store_applied) {
            onion_notify(0, "KFC Store: Store layout script applied.");
            notified_store_applied = true;
          }
        } else if (!notified_store_unapplied) {
          if (!store_script_observed_ms) store_script_observed_ms = now;
          if (now >= store_script_observed_ms &&
              now - store_script_observed_ms >= 5000) {
            onion_notify(0, "KFC Store: layout not applied. Reopen Store after catalog is ready.");
            notified_store_unapplied = true;
          }
        }
      }
    }
#endif
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
    const uint64_t visual_started =
        g_store_status_started_ms.load(std::memory_order_acquire);
    const unsigned visual_samples =
        g_store_status_samples.load(std::memory_order_acquire);
    const bool visual_canary =
        g_store_canary_response_received.load(std::memory_order_acquire);
    const bool visual_final =
        (visual_samples >= 2 && visual_canary) ||
        (visual_started && now && now >= visual_started &&
         now - visual_started >= 22000);
    const bool visual_due = visual_samples != visual_samples_written ||
                            visual_canary != visual_canary_written ||
                            (visual_final && !visual_final_written);
    if (visual_due) {
      if (visual_final)
        g_store_status_capture_armed.store(false, std::memory_order_release);
      if (write_store_visual_report(g_store_visual_load,
                                    g_store_visual_bytes)) {
        visual_samples_written = visual_samples;
        visual_canary_written = visual_canary;
        visual_final_written = visual_final;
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
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_control_check) STORE_STARTUP_TRACE("24h_session_block_returned");
#endif
    STORE_WORKER_TRACE("session.done");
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
    if (shape_probe_opted_in()) {
      const uint32_t shape_count = g_shape_probe.count();
      const bool due = now &&
          (!probe_written ||
           (shape_count != last_shape_count &&
            now - last_probe_write >= 5000) ||
           (shape_final && !shape_final_written));
      if (due && write_shape_probe_report(g_shape_probe.report(
              shape_final, g_console_original != nullptr))) {
        probe_written = true;
        shape_final_written = shape_final;
        last_probe_write = now;
        last_shape_count = shape_count;
      }
    }
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    if (trace_control_check) STORE_STARTUP_TRACE("24i_worker_loop_end");
#endif
    STORE_WORKER_TRACE("loop.end");
    continue;
  }
}

} // namespace

int main() {
  STORE_STARTUP_TRACE("00_entry");
  onion_log_configure("HomebrewTabShell", nullptr);
  STORE_STARTUP_TRACE("01_logging_ready");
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
  STORE_STARTUP_TRACE("02_generation_read");
  if (disabled()) { status("disabled"); return 0; }
  if (!generation) { status("process_generation_unavailable"); return 1; }
  if (marker_matches(pid, generation)) { status("already_armed"); return 0; }
  STORE_STARTUP_TRACE("03_preflight_passed");
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  configure_store_notifications(pid);
  STORE_STARTUP_TRACE("04_notifications_checked");
#endif
#if defined(HBT_STORE_NATIVE_LOGIN) && HBT_STORE_NATIVE_LOGIN
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  if (!activate_staged_public_store_change()) {
    status("server_change_activation_failed; check_data_kfcstore");
    if (g_store_notification_target)
      onion_notify(0, "KFC Store: cannot apply new server. Check /data/kfcstore.");
    return 1;
  }
  STORE_STARTUP_TRACE("05_staged_change_checked");
  g_store_origin = homebrew_tab::read_public_store_origin();
  STORE_STARTUP_TRACE("06_origin_read");
  if (g_store_origin.empty()) {
    STORE_STARTUP_TRACE("07_first_run_required");
    if (!write_server_setup_marker(pid, generation)) {
      status("server_setup_marker_failed");
      return 1;
    }
    STORE_STARTUP_TRACE("08_setup_marker_written");
    status("server_setup_waiting_for_address");
    for (;;) {
      STORE_STARTUP_TRACE("09_keyboard_starting");
      if (prompt_public_store_server() == ServerSetupResult::connected)
        break;
      while (!server_setup_requested(pid, generation)) sleep(1);
    }
    STORE_STARTUP_TRACE("10_keyboard_connected");
    (void)server_setup_requested(pid, generation);
    (void)unlink(kServerSetupMarker);
  }
  if (!homebrew_tab::ensure_native_store_origin(
          kPrivateStoreRuntime, g_store_origin)) {
    const bool already_staged =
        !homebrew_tab::read_next_public_store_origin().empty();
    if (!already_staged && !stage_public_store_change(g_store_origin)) {
      status("server_origin_mismatch; cannot_stage; check_data_kfcstore");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: origin mismatch. Could not stage repair; check /data/kfcstore via FTP.");
    } else {
      status("server_origin_mismatch; reboot_then_load_ELF");
      if (g_store_notification_target)
        onion_notify(0, "KFC Store: server repair staged. Reboot and load ELF.");
    }
    return 1;
  }
  STORE_STARTUP_TRACE("11_private_origin_bound");
#else
  g_store_origin = "http://127.0.0.1:4178";
#endif
#endif
  STORE_STARTUP_TRACE("12_catalog_state_ready");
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
  STORE_STARTUP_TRACE("13_login_state_ready");
#endif
#if defined(HBT_STORE_VISUAL_PROBE) && HBT_STORE_VISUAL_PROBE
#if defined(HBT_STORE_RESIDENT_VISUAL) && HBT_STORE_RESIDENT_VISUAL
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
  if (!resolve_mono(pid)) { status("mono_runtime_unavailable"); return 1; }
  STORE_STARTUP_TRACE("14_mono_resolved");
  const int kernel = get_module_handle(pid, "libkernel_sys.sprx");
  if (kernel > 0) (void)resolve(kernel, "sceKernelMprotect", sceKernelMprotect);
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
  if (!g_store_notification_target) configure_store_notifications(pid);
#endif
  uint64_t run = 0;
  if (!resolve_methods(run)) { status("required_mono_shape_missing"); return 1; }
  STORE_STARTUP_TRACE("15_methods_resolved");
  uint8_t run_code[16] = {};
  TargetCheck run_check{};
  unsigned run_attempts = 1;
#if defined(HBT_STORE_TARGET_RETRY) && HBT_STORE_TARGET_RETRY
  const bool run_safe = safe_target_bounded(pid, run, run_code,
                                            run_check, run_attempts);
#else
  const bool run_safe = safe_target(pid, run, run_code, &run_check);
#endif
  if (!run_safe) {
    char run_hex[33]{};
    target_bytes_hex(run_code, run_check.copied, run_hex);
    char report[512];
    const int length = std::snprintf(report, sizeof(report),
        "store_hook_target_unavailable\n"
        "RunScript reason=%s prot=%d,%d copy=%d first16=%s\n"
        "Hook target attempts=run:%u",
        target_reject_name(run_check.reason), run_check.first_protection,
        run_check.last_protection, run_check.copy_result, run_hex,
        run_attempts);
    status(length > 0 && length < static_cast<int>(sizeof(report)) ? report :
           "store_hook_target_unavailable; diagnostic_overflow");
    return 1;
  }
  if (!PrepareDetour(run, reinterpret_cast<void *>(&run_script_hook),
                     &g_script_hook, false)) {
    status("store_script_detour_prepare_failed");
    return 1;
  }
  if (std::memcmp(g_script_hook.patch.expected, run_code,
                  sizeof(run_code))) {
    status("store_script_target_changed_during_prepare");
    return 1;
  }
  g_script_original = reinterpret_cast<RunScript>(g_script_hook.trampoline);
  if (!CommitDetour(&g_script_hook, false)) {
    status("store_script_detour_commit_failed");
    return 1;
  }
  STORE_STARTUP_TRACE("16_script_hook_committed");
#if defined(HBT_STORE_SESSION_PROBE) && HBT_STORE_SESSION_PROBE
  g_run_script_armed.store(true, std::memory_order_release);
#endif
  // Native Store actions (including Search and Install) use ConsoleLog's
  // bounded marker channel. Public builds need this bridge as well; leaving
  // it out makes the visual catalog work while every native action stays
  // unarmed and Search falls back to the legacy browse page.
  const uint64_t shape_clock = monotonic_ms();
  if (shape_clock && install_optional_console_bridge(pid) &&
      shape_probe_opted_in())
    g_shape_install_ms.store(shape_clock, std::memory_order_release);
  STORE_STARTUP_TRACE("17_optional_bridge_checked");
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD && \
    defined(HBT_STORE_DIRECT_INSTALL_LIVE) && HBT_STORE_DIRECT_INSTALL_LIVE && \
    defined(HBT_STORE_NATIVE_SCENE_PROBE) && HBT_STORE_NATIVE_SCENE_PROBE
  if (install_public_store_scene_sampler(pid))
    STORE_STARTUP_TRACE("17a_ui_scene_sampler_armed");
  else {
    STORE_STARTUP_TRACE("17a_ui_scene_sampler_unavailable");
#if defined(HBT_STORE_STARTUP_TRACE) && HBT_STORE_STARTUP_TRACE
    probe_public_focus_scene_target(pid);
#endif
  }
#endif
  const bool marker_published = publish_marker(pid, generation);
  STORE_STARTUP_TRACE("18_hook_marker_published");
  if (!marker_published)
    status("store_script_hook_armed; marker_write_failed");
  else
    status("store_script_hook_armed");
  STORE_STARTUP_TRACE("19_before_worker");
  keep_alive(marker_published);
  return 0;
}
