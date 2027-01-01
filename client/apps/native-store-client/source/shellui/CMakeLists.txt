option(HOMEBREW_TAB_STORE_PUBLIC_BUILD
  "Build the native Store without Home row hooks or credential submission" OFF)
option(HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY
  "Delegate Store unchanged and collect bounded firmware support facts" OFF)
add_executable(HomebrewTabShell main.cpp query_rewrite.cpp)
option(HOMEBREW_TAB_STORE_DIAGNOSTICS
  "Record bounded Store adapter state and redacted JS errors locally" OFF)
if(HOMEBREW_TAB_STORE_DIAGNOSTICS)
  set(_diag_js "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/diagnostics.js")
  set(_diag_inc "${CMAKE_CURRENT_BINARY_DIR}/store_diagnostics_js.inc")
  add_custom_command(OUTPUT "${_diag_inc}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${_diag_js}" "-DOUTPUT=${_diag_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_diag_js}" "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_diag_inc}")
  target_include_directories(HomebrewTabShell PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD)
  target_sources(HomebrewTabShell PRIVATE homebrew_catalog.cpp)
endif()
if(HOMEBREW_TAB_STORE_PUBLIC_BUILD)
  target_compile_definitions(HomebrewTabShell PRIVATE HBT_STORE_PUBLIC_BUILD=1)
endif()
option(HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE
  "Build a read-only UID0 KFC app-session probe in the ShellUI worker" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE
  "Observe the exact 10.20 Store experience shape without changing responses" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE
  "Try a private, action-free 10.20 Store scene on the Store JS thread" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE
  "Try a private, action-free 10.20 scene from the live backend projection" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL
  "Try bounded base-card focus and display-only local detail on 10.20" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED
  "Private 10.20 diagnostic: seed the native EMS client with two action-free views" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL
  "Private 10.20 candidate: transport the complete bounded Store-safe projection to the native EMS model" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_1360_NATIVE_CANDIDATE
  "Private 13.60 candidate: use structurally discovered native Store modules; Install remains disabled" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE
  "Private native-only trial on any live firmware; discover Store roles and fail closed" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE
  "Opt in to a fresh UI-scene challenged native Install action on the generic Store route" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE
  "Opt-in runtime-discovered Store family visual trial; Install disabled" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE
  "Opt in to nonce-bound native Search for a discovered legacy BGS Store family" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE
  "Opt in to scene-challenged Install for a discovered legacy BGS Store family" OFF)
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
    NOT HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE))
  message(FATAL_ERROR "Runtime-family Install requires the Search, native, and fresh scene-challenge stack")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX))
  message(FATAL_ERROR "Runtime-family Search requires the visual candidate and native IME mailbox")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE AND
   (NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD OR
    HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY OR
    NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL OR
    NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS OR
    NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL OR
    HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE OR
    HOMEBREW_TAB_ENABLE_STORE_1360_NATIVE_CANDIDATE OR
    (HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    (HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL OR
    HOMEBREW_TAB_ENABLE_STORE_TEN20_LIFECYCLE_TRACE OR
    (HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) OR
    HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION OR
    (HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE) OR
    HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK OR
    HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK OR
    HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_WORKER_EVAL_UNSAFE))
  message(FATAL_ERROR "Runtime-family visual trial requires the live full visual model and excludes Install and other Store actions")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE AND
   HOMEBREW_TAB_ENABLE_STORE_1360_NATIVE_CANDIDATE)
  message(FATAL_ERROR "Select only one opt-in native firmware trial per ELF")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE OR
   HOMEBREW_TAB_ENABLE_STORE_1360_NATIVE_CANDIDATE)
  set(HOMEBREW_TAB_ENABLE_STORE_NATIVE_DYNAMIC_CANDIDATE ON)
else()
  set(HOMEBREW_TAB_ENABLE_STORE_NATIVE_DYNAMIC_CANDIDATE OFF)
endif()
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_ACCOUNT_PRIME
  "Prime the validated public account state before the 10.20 native detail model" ON)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_LIFECYCLE_TRACE
  "Private numeric 10.20 native Store callback-boundary trace" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE
  "Private 10.20 diagnostic: count PUI UI-thread Update callbacks; never authorize installs" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE
  "Private 10.20 UI-thread scene sampler; does not enable Install by itself" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE
  "Private 10.20 direct Install candidate using fresh UI-thread scene challenges" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH
  "Opt-in 10.20 Install latch after exact current-run Home and Store Main samples" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT
  "On unsupported native Store shapes, write a bounded support report" OFF)
if(HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT AND
   NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED)
  message(FATAL_ERROR "Unsupported Store bundle export requires the native capability probe")
endif()
if(HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY)
  if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD OR
     NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE OR
     NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE OR
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE OR
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED OR
     NOT HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT)
    message(FATAL_ERROR "Diagnostic-only Store requires public build, session/visual/native probes, and support export")
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL OR
     HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE OR
      HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH OR
     HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
     HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
     HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
     HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION OR
     HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX OR
     HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE OR
     HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE OR
     HOMEBREW_TAB_ENABLE_SHAPE_PROBE)
    message(FATAL_ERROR "Diagnostic-only Store excludes backend, Store JS, UI, Home, and action adapters")
  endif()
endif()
option(HOMEBREW_TAB_TEN20_DISABLE_CONSOLE_BRIDGE
  "Private differential: skip ConsoleLog detour in 10.20 focus/detail" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE
  "Build an opt-in hash-pinned original Store visual adapter probe" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL
  "Read Store-safe visual data from the authenticated resident helper" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LAYOUT_V2_TRANSPORT
  "Accept the published native Store v2 layout through the resident helper" OFF)
set(HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF "" CACHE FILEPATH
  "Candidate-only resident helper ELF; empty uses the pinned recovery helper")
set(HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER "" CACHE FILEPATH
  "Candidate-only digest header paired with the resident helper ELF")
set(HOMEBREW_TAB_STORE_BROKER_ARCHIVE "" CACHE FILEPATH
  "Isolated Store broker archive; empty uses the existing local build")
set(HOMEBREW_TAB_STORE_COMMON_DIALOG_STUB "" CACHE FILEPATH
  "Isolated CommonDialog import stub; empty uses the native KFC build")
option(HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS
  "Allow exact-loader-shape, visual-only BGS/Catalog overlays" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL
  "Build a complete original-Store visual catalog candidate, without install actions" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK
  "Opt in to the read-only live Store projection loopback and Store JS poll" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK
  "Opt in to verified Store Search-results Back handling" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_TARGET_RETRY
  "Retry transient Store hook protection lookups, with strict target checks" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE
  "Capture read-only native Search request and response shapes" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE
  "Observe Store system EMS navigation through shared native OpenURL; read-only" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE
  "Inspect the Store system Navigator ref shape; read-only, count-only" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT
  "Compile the fail-closed Store install bridge; no active-HBC provider is wired" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE
  "Enable the Store-native direct install worker with a separately pinned helper" OFF)
option(HOMEBREW_TAB_BUILD_STORE_DIRECT_INSTALL_CANDIDATE
  "Build the isolated native install coordinator without linking it into ShellUI" OFF)
option(HOMEBREW_TAB_BUILD_STORE_NATIVE_LOGIN_SEAM
  "Build isolated native Store sign-in code without linking it into ShellUI" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN
  "Enable native Store sign-in from a fixed synthetic Sign in action" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION
  "Allow nonce-bound Store Sign in action to open native IME without worker EvalScript" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX
  "Deliver native Search text through an on-demand loopback mailbox" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_WORKER_EVAL_UNSAFE
  "Experimental Store EvalScript from a native worker; may crash ShellUI" OFF)
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION AND
   NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN)
  message(FATAL_ERROR "Native Store login action requires the login adapter")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX AND
   NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN)
  message(FATAL_ERROR "Native Search mailbox requires the native IME adapter")
endif()
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE
  "Sample read-only PS5 focused app status; never authorize installs" OFF)
option(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE
  "Sample read-only managed foreground scene in five operator-labeled phases" OFF)
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE)
  message(FATAL_ERROR "Native focus probe requires the Store session probe")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE)
  message(FATAL_ERROR "Native scene probe requires the five-phase focus probe")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Native Store sign-in requires the full visual build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Store install experiment requires the full visual build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
    NOT HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF OR
    NOT HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER))
  message(FATAL_ERROR "Live direct install requires the install experiment, native scene probe, native login, and candidate helper ELF/digest overrides")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Store system OpenURL probe requires the full visual build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Store system navigation shape probe requires the full visual build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL AND
   NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS)
  message(FATAL_ERROR "Full Store visual mode requires the visual-only BGS gate")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Live Store loopback feed requires full visual mode")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Store Search Back adapter requires full visual mode")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TARGET_RETRY AND
   NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
  message(FATAL_ERROR "Store target retry requires full visual mode")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK AND
   NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN)
  message(FATAL_ERROR "Store Search Back diagnostics require native login mode")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS AND
   NOT HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL)
  message(FATAL_ERROR "Visual-only BGS mode requires resident visual data")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LAYOUT_V2_TRANSPORT AND
   NOT HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL)
  message(FATAL_ERROR "Native Store v2 layout transport requires resident visual data")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL AND
   NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE)
  message(FATAL_ERROR "Resident visual mode requires Store visual probe")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE)
  message(FATAL_ERROR "Store visual probe requires Store session probe build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE)
  message(FATAL_ERROR "10.20 experience probe requires Store session probe build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE OR
    HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL OR
    HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
    HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
    HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN))
  message(FATAL_ERROR "10.20 visual smoke requires session probe and excludes other Store adapters and install/login modes")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE OR
    (NOT HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY AND
     (NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE OR
      NOT HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL OR
      NOT HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS OR
      NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)) OR
    HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE OR
    (HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL) OR
    (HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL) OR
    (HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL)))
  message(FATAL_ERROR "10.20 dynamic scene requires live visual data and excludes other Store actions")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL AND
   NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE)
  message(FATAL_ERROR "10.20 focus/detail requires the private dynamic scene")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE OR
    HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL OR
    (HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL) OR
    (HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL) OR
    (HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL)))
  message(FATAL_ERROR "10.20 native seed requires the private dynamic data path and excludes Store actions")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL AND
   NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED)
  message(FATAL_ERROR "10.20 full native model requires the native EMS seed path")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_DYNAMIC_CANDIDATE AND
   (HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL OR
    NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL OR
    NOT HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT OR
    ((HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
      HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
      HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE OR
      HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION OR
      HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX) AND
     NOT HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE)))
  message(FATAL_ERROR "Native dynamic candidate requires the full visual model and report; actions require the separate generic Install opt-in")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE AND
   ((NOT HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    NOT HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
    NOT HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE OR
    (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
    (NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION AND
     NOT HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE) OR
    NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX))
  message(FATAL_ERROR "Generic native Install requires the verified UI scene challenge and native action stack")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_LIFECYCLE_TRACE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL OR
    NOT HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL OR
    HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY))
  message(FATAL_ERROR "10.20 lifecycle trace requires the full native visual Store")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL OR
    (HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE)))
  message(FATAL_ERROR "10.20 UI Update probe requires the full native model; live Install requires the explicit UI scene candidate")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE OR
    ((HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
      HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT) AND
     NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE)))
  message(FATAL_ERROR "10.20 UI scene sampler requires the UI Update probe; Install requires the explicit UI scene candidate")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE AND
   (NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT OR
    NOT HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE OR
    NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL))
  message(FATAL_ERROR "10.20 UI scene Install candidate requires scene and Update probes, full native model, and both Install options")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH AND
   NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE)
  message(FATAL_ERROR "10.20 automatic Install latch requires the explicit UI scene Install candidate")
endif()
if(HOMEBREW_TAB_TEN20_DISABLE_CONSOLE_BRIDGE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL)
  message(FATAL_ERROR "ConsoleLog differential requires 10.20 focus/detail")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE)
  message(FATAL_ERROR "Store Search probe requires the Store session probe build")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE)
  set(_broker_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-store-broker")
  if(HOMEBREW_TAB_STORE_BROKER_ARCHIVE)
    set(_broker_archive "${HOMEBREW_TAB_STORE_BROKER_ARCHIVE}")
  else()
    set(_broker_archive "${_broker_dir}/build/ps5/libkfc-store-broker.a")
  endif()
  set(_jansson_archive
    "${PS5_PAYLOAD_SDK}/target/user/homebrew/lib/libjansson.a")
  if(NOT EXISTS "${_broker_archive}" OR NOT EXISTS "${_jansson_archive}")
    message(FATAL_ERROR "Build the PS5 KFC Store broker before enabling the session probe")
  endif()
  target_sources(HomebrewTabShell PRIVATE store_session_probe.cpp)
  target_include_directories(HomebrewTabShell PRIVATE "${_broker_dir}/include")
  target_link_libraries(HomebrewTabShell PRIVATE
    "${_broker_archive}" "${_jansson_archive}"
    SceHttp SceSsl SceNet SceAppInstUtil)
endif()
if(HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE)
  if(NOT HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL AND
     NOT HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY)
    string(LENGTH "${HBT_STORE_SAFE_SHA256}" _store_hash_length)
    if(NOT _store_hash_length EQUAL 64 OR
       NOT HBT_STORE_SAFE_SHA256 MATCHES "^[0-9A-Fa-f]+$")
      message(FATAL_ERROR "Store visual probe requires 64-character snapshot SHA-256")
    endif()
    configure_file(store_visual_hash.hpp.in
      "${CMAKE_CURRENT_BINARY_DIR}/store_visual_hash.hpp" @ONLY)
  endif()
  set(_adapter_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/adapter.js")
  set(_adapter_inc "${CMAKE_CURRENT_BINARY_DIR}/store_adapter_js.inc")
  add_custom_command(
    OUTPUT "${_adapter_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_adapter_js}"
      "-DOUTPUT=${_adapter_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_adapter_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE
    store_visual_probe.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-shop/native/self-updater/self_update_sha256.c"
    "${_adapter_inc}")
  if(HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT)
    target_sources(HomebrewTabShell PRIVATE
      store_bundle_support_report.cpp)
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE)
    target_sources(HomebrewTabShell PRIVATE ten20_compact_visual.cpp)
  endif()
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE)
  set(_ten20_experience_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/ten20-experience-shape-probe.js")
  set(_ten20_experience_inc "${CMAKE_CURRENT_BINARY_DIR}/ten20_experience_probe_js.inc")
  add_custom_command(
    OUTPUT "${_ten20_experience_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_ten20_experience_js}"
      "-DOUTPUT=${_ten20_experience_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_ten20_experience_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_ten20_experience_inc}")
  target_include_directories(HomebrewTabShell PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE OR
   HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE)
  if(HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE)
    set(_ten20_smoke_model_js
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/ten20-visual-smoke-model.js")
    set(_ten20_smoke_model_inc "${CMAKE_CURRENT_BINARY_DIR}/ten20_visual_smoke_model_js.inc")
    add_custom_command(
      OUTPUT "${_ten20_smoke_model_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_ten20_smoke_model_js}"
        "-DOUTPUT=${_ten20_smoke_model_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_ten20_smoke_model_js}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_ten20_smoke_model_inc}")
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE)
    set(_ten20_dynamic_js
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/ten20-dynamic-scene.js")
    set(_ten20_dynamic_inc
      "${CMAKE_CURRENT_BINARY_DIR}/ten20_dynamic_scene_js.inc")
    add_custom_command(
      OUTPUT "${_ten20_dynamic_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_ten20_dynamic_js}"
        "-DOUTPUT=${_ten20_dynamic_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_ten20_dynamic_js}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_ten20_dynamic_inc}")
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL)
    foreach(_name IN ITEMS ten20-focus-detail-plan ten20-local-detail-route
        ten20-local-client-route)
      string(REPLACE "-" "_" _symbol "${_name}")
      set(_script
        "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
      set(_inc "${CMAKE_CURRENT_BINARY_DIR}/${_symbol}_js.inc")
      add_custom_command(
        OUTPUT "${_inc}"
        COMMAND "${CMAKE_COMMAND}"
          "-DINPUT=${_script}"
          "-DOUTPUT=${_inc}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        DEPENDS "${_script}"
          "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        VERBATIM)
      target_sources(HomebrewTabShell PRIVATE "${_inc}")
    endforeach()
  endif()
  set(_ten20_smoke_hook_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/ten20-visual-smoke-hook.js")
  set(_ten20_smoke_hook_inc "${CMAKE_CURRENT_BINARY_DIR}/ten20_visual_smoke_hook_js.inc")
  add_custom_command(
    OUTPUT "${_ten20_smoke_hook_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_ten20_smoke_hook_js}"
      "-DOUTPUT=${_ten20_smoke_hook_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_ten20_smoke_hook_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_ten20_smoke_hook_inc}")
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED)
  if(HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY)
    set(_ten20_native_scripts
      native-capability-classifier
      system-experience-shape-probe
      store-firmware-diagnostic-observer)
  else()
    set(_ten20_native_scripts
      ten20-native-seed-hook
      native-capability-classifier)
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL)
    list(APPEND _ten20_native_scripts
      ten20-native-full-model ten20-native-routes
      ten20-native-search ten20-native-account ten20-native-cart
      ten20-native-install ten20-native-full-bridge
      ten20-native-late-factory)
    if(HOMEBREW_TAB_ENABLE_STORE_TEN20_LIFECYCLE_TRACE)
      list(APPEND _ten20_native_scripts ten20-native-lifecycle-trace)
    endif()
    if(HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
      list(APPEND _ten20_native_scripts
        ten20-native-stock-template ten20-native-stock-template-part2
        ten20-native-stock-template-part3 ten20-native-stock-template-part4
        ten20-native-stock-experience
        ten20-native-stock-refresh ten20-native-stock-catalog)
    endif()
  else()
    list(APPEND _ten20_native_scripts ten20-native-seed-model)
  endif()
  foreach(_name IN LISTS _ten20_native_scripts)
    string(REPLACE "-" "_" _symbol "${_name}")
    set(_script
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
    set(_inc "${CMAKE_CURRENT_BINARY_DIR}/${_symbol}_js.inc")
    add_custom_command(
      OUTPUT "${_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_script}"
        "-DOUTPUT=${_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_script}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_inc}")
  endforeach()
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE)
  foreach(_name IN ITEMS
      legacy-bgs-capability-classifier legacy-bgs-role-resolver
      store-runtime-family-selector dynamic-bgs-experience
      cold-inline-first-view cold-stock-shape-template cold-bgs-seed
      native-delivery-captured legacy-runtime-companions legacy-runtime-search
      legacy-runtime-status-feed
      store-family-bootstrap store-runtime-family-status)
    string(REPLACE "-" "_" _symbol "${_name}")
    set(_script
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
    set(_inc "${CMAKE_CURRENT_BINARY_DIR}/${_symbol}_js.inc")
    add_custom_command(
      OUTPUT "${_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_script}"
        "-DOUTPUT=${_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_script}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_inc}")
  endforeach()
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE)
  set(_legacy_install_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/legacy-runtime-install.js")
  set(_legacy_install_inc
    "${CMAKE_CURRENT_BINARY_DIR}/legacy_runtime_install_js.inc")
  add_custom_command(
    OUTPUT "${_legacy_install_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_legacy_install_js}"
      "-DOUTPUT=${_legacy_install_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_legacy_install_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_legacy_install_inc}")
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
  set(_legacy_account_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/legacy-runtime-account.js")
  set(_legacy_account_inc
    "${CMAKE_CURRENT_BINARY_DIR}/legacy_runtime_account_js.inc")
  add_custom_command(
    OUTPUT "${_legacy_account_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_legacy_account_js}"
      "-DOUTPUT=${_legacy_account_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_legacy_account_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_legacy_account_inc}")
endif()
option(HOMEBREW_TAB_ENABLE_SHAPE_PROBE
  "Build the one-off Library/Home response-shape diagnostic" OFF)
target_compile_definitions(HomebrewTabShell PRIVATE
  HBT_STORE_DIAGNOSTICS=$<BOOL:${HOMEBREW_TAB_STORE_DIAGNOSTICS}>
  HBT_STORE_DIAGNOSTIC_ONLY=$<BOOL:${HOMEBREW_TAB_STORE_DIAGNOSTIC_ONLY}>
  KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_LAYOUT_V2_TRANSPORT}>
  HBT_SHAPE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_SHAPE_PROBE}>
  HBT_STORE_SESSION_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_SESSION_PROBE}>
  HBT_STORE_TEN20_EXPERIENCE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_EXPERIENCE_PROBE}>
  HBT_STORE_TEN20_VISUAL_SMOKE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_VISUAL_SMOKE}>
  HBT_STORE_TEN20_DYNAMIC_SCENE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_DYNAMIC_SCENE}>
  HBT_STORE_TEN20_FOCUS_DETAIL=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_FOCUS_DETAIL}>
  HBT_STORE_TEN20_NATIVE_SEED=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_NATIVE_SEED}>
  HBT_STORE_TEN20_FULL_NATIVE_MODEL=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_FULL_NATIVE_MODEL}>
  HBT_STORE_NATIVE_DYNAMIC_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_DYNAMIC_CANDIDATE}>
  HBT_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE}>
  HBT_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_SEARCH_CANDIDATE}>
  HBT_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_ACTION_CANDIDATE}>
  HBT_STORE_GENERIC_NATIVE_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_CANDIDATE}>
  HBT_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_GENERIC_NATIVE_INSTALL_CANDIDATE}>
  HBT_STORE_1360_NATIVE_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_1360_NATIVE_CANDIDATE}>
  HBT_STORE_TEN20_ACCOUNT_PRIME=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_ACCOUNT_PRIME}>
  HBT_STORE_TEN20_LIFECYCLE_TRACE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_LIFECYCLE_TRACE}>
  HBT_STORE_TEN20_UI_UPDATE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_UPDATE_PROBE}>
  HBT_STORE_TEN20_UI_SCENE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_PROBE}>
  HBT_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_INSTALL_CANDIDATE}>
  HBT_STORE_TEN20_UI_SCENE_AUTO_LATCH=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TEN20_UI_SCENE_AUTO_LATCH}>
  HBT_STORE_UNSUPPORTED_BUNDLE_EXPORT=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_UNSUPPORTED_BUNDLE_EXPORT}>
  HBT_TEN20_DISABLE_CONSOLE_BRIDGE=$<BOOL:${HOMEBREW_TAB_TEN20_DISABLE_CONSOLE_BRIDGE}>
  HBT_STORE_VISUAL_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_VISUAL_PROBE}>
  HBT_STORE_RESIDENT_VISUAL=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL}>
  HBT_STORE_VISUAL_ONLY_BGS=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_VISUAL_ONLY_BGS}>
  HBT_STORE_FULL_VISUAL=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL}>
  HBT_STORE_LIVE_VISUAL_LOOPBACK=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK}>
  HBT_STORE_SEARCH_BACK=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK}>
  HBT_STORE_TARGET_RETRY=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_TARGET_RETRY}>
  HBT_STORE_SEARCH_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE}>
  HBT_STORE_SYSTEM_OPENURL_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE}>
  HBT_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE}>
  HBT_STORE_INSTALL_EXPERIMENT=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT}>
  HBT_STORE_DIRECT_INSTALL_LIVE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE}>
  HBT_STORE_NATIVE_LOGIN=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN}>
  HBT_STORE_NATIVE_LOGIN_ACTION=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN_ACTION}>
  HBT_STORE_NATIVE_SEARCH_MAILBOX=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX}>
  HBT_STORE_WORKER_EVAL_UNSAFE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_WORKER_EVAL_UNSAFE}>
  HBT_STORE_NATIVE_FOCUS_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE}>
  HBT_STORE_NATIVE_SCENE_PROBE=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE}>)
onion_configure_executable(HomebrewTabShell CXX_STANDARD 20
  OUTPUT_NAME "HomebrewTabShell.elf")
target_include_directories(HomebrewTabShell PRIVATE
  "${ONIONHEN_SOURCE_DIR}/libonion_detour/include"
  "${ONIONHEN_SOURCE_DIR}/libonion_proc/include")
target_link_libraries(HomebrewTabShell PRIVATE
  onion_cjson
  onion_detour
  onion_proc
  onion_platform
  onion_ipc
  kernel_sys)

# Compiled independently until the Store executor and safe JS handoff are
# verified. Building this target does not alter HomebrewTabShell or its hooks.
add_library(StoreResidentClient STATIC
  store_resident_client.cpp
  store_resident_client_ps5.cpp
  store_periodic_resident_reader.cpp)
onion_configure_library(StoreResidentClient CXX_STANDARD 20 NO_EXCEPTIONS)
target_compile_definitions(StoreResidentClient PRIVATE
  KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT=$<BOOL:${HOMEBREW_TAB_ENABLE_STORE_NATIVE_LAYOUT_V2_TRANSPORT}>)
target_include_directories(StoreResidentClient PRIVATE
  "${ONIONHEN_THIRD_PARTY_DIR}/cjson")
target_link_libraries(StoreResidentClient PUBLIC onion_cjson SceNet)
if(HOMEBREW_TAB_ENABLE_STORE_RESIDENT_VISUAL)
  if(HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF AND
     NOT HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER OR
     HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER AND
     NOT HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF)
    message(FATAL_ERROR "A resident helper candidate requires both its ELF and digest header")
  endif()
  if(HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF)
    set(_resident_elf "${HOMEBREW_TAB_STORE_RESIDENT_HELPER_ELF}")
    set(_resident_digest
      "${HOMEBREW_TAB_STORE_RESIDENT_HELPER_DIGEST_HEADER}")
  else()
    set(_resident_elf
      "${_broker_dir}/resident-helper/build/kfc-resident-store-broker.elf")
    set(_resident_digest
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-shop/native/src/store_broker_helper_digest.hpp")
  endif()
  if(NOT EXISTS "${_resident_elf}" OR NOT EXISTS "${_resident_digest}")
    message(FATAL_ERROR "Build the selected resident helper and its digest header before Store visual mode")
  endif()
  file(SHA256 "${_resident_elf}" _resident_actual_sha256)
  file(READ "${_resident_digest}" _resident_digest_contents)
  string(REGEX MATCHALL "0x[0-9A-Fa-f][0-9A-Fa-f]" _resident_digest_bytes
    "${_resident_digest_contents}")
  list(LENGTH _resident_digest_bytes _resident_digest_length)
  if(NOT _resident_digest_length EQUAL 32)
    message(FATAL_ERROR "Resident helper digest header must contain 32 bytes")
  endif()
  set(_resident_expected_sha256 "")
  foreach(_resident_digest_byte IN LISTS _resident_digest_bytes)
    string(SUBSTRING "${_resident_digest_byte}" 2 2 _resident_digest_hex)
    string(APPEND _resident_expected_sha256 "${_resident_digest_hex}")
  endforeach()
  string(TOLOWER "${_resident_expected_sha256}" _resident_expected_sha256)
  if(NOT _resident_actual_sha256 STREQUAL _resident_expected_sha256)
    message(FATAL_ERROR "Resident helper ELF and digest header do not match")
  endif()
  string(REPLACE "\\" "/" _resident_elf_asm "${_resident_elf}")
  string(REPLACE "\\" "/" _resident_digest_asm "${_resident_digest}")
  set(_resident_digest_selection
    "${CMAKE_CURRENT_BINARY_DIR}/store_resident_helper_digest_selection.hpp")
  file(WRITE "${_resident_digest_selection}"
    "#pragma once\n#include \"${_resident_digest_asm}\"\n")
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}")
  set(_resident_blob "${CMAKE_CURRENT_BINARY_DIR}/store_resident_blob.S")
  file(WRITE "${_resident_blob}"
    ".section .rodata\n.balign 16\n.global kfc_resident_store_broker_elf\n.global kfc_resident_store_broker_elf_end\nkfc_resident_store_broker_elf:\n.incbin \"${_resident_elf_asm}\"\nkfc_resident_store_broker_elf_end:\n")
  # The assembly text contains only an .incbin path. Track the ELF bytes too,
  # otherwise a rebuilt helper can leave an older blob in the linked ShellUI.
  set_source_files_properties("${_resident_blob}" PROPERTIES
    OBJECT_DEPENDS "${_resident_elf}")
  target_sources(HomebrewTabShell PRIVATE
    store_resident_launcher.cpp
    "${_resident_blob}"
    "${_broker_dir}/src/session_handoff_protocol.c")
  target_include_directories(HomebrewTabShell PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-shop/native/src"
    "${PS5_PAYLOAD_SDK}/target/user/homebrew/include")
  target_link_libraries(HomebrewTabShell PRIVATE
    "${PS5_PAYLOAD_SDK}/target/user/homebrew/lib/libsodium.a")
  set(_bgs_observer_js "${CMAKE_CURRENT_SOURCE_DIR}/store_bgs_observer.js")
  set(_bgs_observer_inc "${CMAKE_CURRENT_BINARY_DIR}/store_bgs_observer_js.inc")
  add_custom_command(
    OUTPUT "${_bgs_observer_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_bgs_observer_js}"
      "-DOUTPUT=${_bgs_observer_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_bgs_observer_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_bgs_observer_inc}")
  set(_bgs_adapter_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/bgs-adapter.js")
  set(_bgs_adapter_inc "${CMAKE_CURRENT_BINARY_DIR}/store_bgs_adapter_js.inc")
  add_custom_command(
    OUTPUT "${_bgs_adapter_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_bgs_adapter_js}"
      "-DOUTPUT=${_bgs_adapter_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_bgs_adapter_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_bgs_adapter_inc}")
  set(_catalog_adapter_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/catalog-adapter.js")
  set(_catalog_adapter_inc
    "${CMAKE_CURRENT_BINARY_DIR}/store_catalog_adapter_js.inc")
  add_custom_command(
    OUTPUT "${_catalog_adapter_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_catalog_adapter_js}"
      "-DOUTPUT=${_catalog_adapter_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_catalog_adapter_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_catalog_adapter_inc}")
  if(HOMEBREW_TAB_ENABLE_STORE_FULL_VISUAL)
    set(_full_overlay_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-store-ems")
    set(_full_overlay_es5 "${CMAKE_CURRENT_BINARY_DIR}/full-overlay.es5.js")
    find_program(_store_node_executable NAMES node node.exe REQUIRED)
    add_custom_command(
      OUTPUT "${_full_overlay_es5}"
      COMMAND "${_store_node_executable}"
        "${_full_overlay_dir}/build-runtime.js"
        "--output=${_full_overlay_es5}"
      DEPENDS "${_full_overlay_dir}/full-overlay.js"
        "${_full_overlay_dir}/build-runtime.js"
        "${_full_overlay_dir}/package-lock.json"
      VERBATIM)
    set(_store_full_scripts full-overlay navigation-adapter image-adapter
      utility-adapter)
    if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD)
      list(APPEND _store_full_scripts install-cta-probe)
    endif()
    foreach(_name IN LISTS _store_full_scripts)
      string(REPLACE "-" "_" _embedded_name "${_name}")
      if(_name STREQUAL "full-overlay")
        set(_script "${_full_overlay_es5}")
      else()
        set(_script "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
      endif()
      set(_inc "${CMAKE_CURRENT_BINARY_DIR}/store_${_embedded_name}_js.inc")
      add_custom_command(
        OUTPUT "${_inc}"
        COMMAND "${CMAKE_COMMAND}"
          "-DINPUT=${_script}"
          "-DOUTPUT=${_inc}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        DEPENDS "${_script}"
          "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        VERBATIM)
      target_sources(HomebrewTabShell PRIVATE "${_inc}")
    endforeach()
    if(HOMEBREW_TAB_ENABLE_STORE_SEARCH_BACK)
      set(_search_back_js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/search-back-adapter.js")
      set(_search_back_inc
        "${CMAKE_CURRENT_BINARY_DIR}/store_search_back_adapter_js.inc")
      add_custom_command(
        OUTPUT "${_search_back_inc}"
        COMMAND "${CMAKE_COMMAND}"
          "-DINPUT=${_search_back_js}"
          "-DOUTPUT=${_search_back_inc}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        DEPENDS "${_search_back_js}"
          "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        VERBATIM)
      target_sources(HomebrewTabShell PRIVATE "${_search_back_inc}")
    endif()
    if(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_OPENURL_PROBE)
      set(_system_openurl_js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/system-openurl-probe.js")
      set(_system_openurl_inc
        "${CMAKE_CURRENT_BINARY_DIR}/store_system_openurl_probe_js.inc")
      add_custom_command(
        OUTPUT "${_system_openurl_inc}"
        COMMAND "${CMAKE_COMMAND}"
          "-DINPUT=${_system_openurl_js}"
          "-DOUTPUT=${_system_openurl_inc}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        DEPENDS "${_system_openurl_js}"
          "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        VERBATIM)
      target_sources(HomebrewTabShell PRIVATE
        store_system_openurl_telemetry.cpp "${_system_openurl_inc}")
    endif()
    if(HOMEBREW_TAB_ENABLE_STORE_SYSTEM_NAVIGATION_SHAPE_PROBE)
      set(_system_nav_shape_js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/system-navigation-shape-probe.js")
      set(_system_nav_shape_inc
        "${CMAKE_CURRENT_BINARY_DIR}/store_system_navigation_shape_probe_js.inc")
      add_custom_command(
        OUTPUT "${_system_nav_shape_inc}"
        COMMAND "${CMAKE_COMMAND}"
          "-DINPUT=${_system_nav_shape_js}"
          "-DOUTPUT=${_system_nav_shape_inc}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        DEPENDS "${_system_nav_shape_js}"
          "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
        VERBATIM)
      target_sources(HomebrewTabShell PRIVATE
        store_system_navigation_shape_telemetry.cpp "${_system_nav_shape_inc}")
    endif()
  endif()
  target_link_libraries(HomebrewTabShell PRIVATE StoreResidentClient SceNetCtl)
endif()
if(HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK OR
   HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN OR
   HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE)
  target_sources(HomebrewTabShell PRIVATE store_live_visual_loopback.cpp)
  target_link_libraries(HomebrewTabShell PRIVATE SceNet)
endif()
if(HOMEBREW_TAB_ENABLE_STORE_LIVE_VISUAL_LOOPBACK)
  foreach(_name IN ITEMS live-visual-client live-visual-wiring)
    string(REPLACE "-" "_" _embedded_name "${_name}")
    set(_script
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
    set(_inc "${CMAKE_CURRENT_BINARY_DIR}/store_${_embedded_name}_js.inc")
    add_custom_command(
      OUTPUT "${_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_script}"
        "-DOUTPUT=${_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_script}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_inc}")
  endforeach()
endif()
if(HOMEBREW_TAB_ENABLE_STORE_SEARCH_PROBE)
  set(_search_probe_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/search-transport-probe.js")
  set(_search_probe_inc
    "${CMAKE_CURRENT_BINARY_DIR}/store_search_transport_probe_js.inc")
  add_custom_command(
    OUTPUT "${_search_probe_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_search_probe_js}"
      "-DOUTPUT=${_search_probe_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_search_probe_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_search_probe_inc}")
endif()
if(HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT)
  target_sources(HomebrewTabShell PRIVATE
    store_install_client.cpp
    store_install_bridge.cpp
    store_press_message_channel.cpp
    store_device_install_enable.cpp
    store_native_install_confirmation.cpp
    store_install_activation.cpp
    store_install_dispatch_loop.cpp
    store_install_observer_arm.cpp
    store_install_status_model.cpp)
  if(HOMEBREW_TAB_ENABLE_STORE_DIRECT_INSTALL_LIVE)
    target_sources(HomebrewTabShell PRIVATE
      store_install_runtime_coordinator.cpp)
    target_compile_definitions(HomebrewTabShell PRIVATE
      HBT_STORE_PS5_PAD_EDGE=1)
    target_link_libraries(HomebrewTabShell PRIVATE ScePad SceUserService)
  endif()
  set(_install_press_js
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/install-press-observer.js")
  set(_install_press_inc
    "${CMAKE_CURRENT_BINARY_DIR}/store_install_press_observer_js.inc")
  add_custom_command(
    OUTPUT "${_install_press_inc}"
    COMMAND "${CMAKE_COMMAND}"
      "-DINPUT=${_install_press_js}"
      "-DOUTPUT=${_install_press_inc}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    DEPENDS "${_install_press_js}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
    VERBATIM)
  target_sources(HomebrewTabShell PRIVATE "${_install_press_inc}")
endif()

# This archive is an opt-in compile check. It cannot enable the default
# helper or ShellUI payload; a measured native foreground predicate and
# console-verified consent route are still required for a later integration.
if(HOMEBREW_TAB_BUILD_STORE_DIRECT_INSTALL_CANDIDATE)
  add_library(StoreDirectInstallCandidate STATIC
    store_install_activation.cpp
    store_device_install_enable.cpp
    store_install_bridge.cpp
    store_press_message_channel.cpp
    store_native_install_confirmation.cpp
    store_install_client.cpp
    store_install_dispatch_loop.cpp
    store_install_observer_arm.cpp
    store_install_status_model.cpp
    store_native_scene_probe.cpp
    store_resident_client.cpp)
  onion_configure_library(StoreDirectInstallCandidate CXX_STANDARD 20
    NO_EXCEPTIONS)
  target_include_directories(StoreDirectInstallCandidate PRIVATE
    "${ONIONHEN_THIRD_PARTY_DIR}/cjson")
  target_link_libraries(StoreDirectInstallCandidate PUBLIC onion_cjson)
endif()

# Compiled separately until the exact Store sign-in action is corroborated.
# Building this archive does not add a button, prompt, or account session to
# HomebrewTabShell. The final payload link also needs the PS5 CommonDialog
# import facade used by the native KFC app.
if(HOMEBREW_TAB_BUILD_STORE_NATIVE_LOGIN_SEAM)
  add_library(StoreNativeLoginSeam STATIC
    store_native_login.cpp
    store_native_login_adapters.cpp
    store_native_login_ime_ps5.cpp
    store_native_login_helper.cpp
    store_native_login_helper_ps5.cpp)
  onion_configure_library(StoreNativeLoginSeam CXX_STANDARD 20 NO_EXCEPTIONS)
  target_include_directories(StoreNativeLoginSeam PRIVATE
    "${ONIONHEN_THIRD_PARTY_DIR}/cjson")
  target_link_libraries(StoreNativeLoginSeam PUBLIC
    onion_cjson SceImeDialog SceSysmodule SceUserService SceNet)
endif()

if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN)
  if(HOMEBREW_TAB_STORE_COMMON_DIALOG_STUB)
    set(_common_dialog_stub "${HOMEBREW_TAB_STORE_COMMON_DIALOG_STUB}")
  else()
    set(_common_dialog_stub
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../kfc-shop/native/build/stubs/libSceCommonDialog.so")
  endif()
  if(NOT EXISTS "${_common_dialog_stub}")
    message(FATAL_ERROR "Build the native KFC CommonDialog import stub first")
  endif()
  target_sources(HomebrewTabShell PRIVATE
    store_native_login.cpp
    store_native_login_adapters.cpp
    store_native_login_ime_ps5.cpp
    store_native_login_helper.cpp
    store_native_login_helper_ps5.cpp
    store_native_login_press.cpp
    store_native_search.cpp
    store_native_search_press.cpp
    store_search_diagnostic.cpp)
  if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD)
    target_sources(HomebrewTabShell PRIVATE
      store_install_navigation_telemetry.cpp)
  endif()
  if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX)
    target_sources(HomebrewTabShell PRIVATE
      store_search_mailbox.cpp
      store_search_loopback.cpp
      store_search_mailbox_status.cpp)
    target_link_libraries(HomebrewTabShell PRIVATE SceNet)
  endif()
  target_link_libraries(HomebrewTabShell PRIVATE
    "${_common_dialog_stub}" SceImeDialog SceSysmodule SceUserService)
  set(_store_login_scripts search-action-observer)
  if(NOT HOMEBREW_TAB_STORE_PUBLIC_BUILD)
    list(APPEND _store_login_scripts login-action-observer
      install-navigation-probe install-navigation-telemetry)
  endif()
  foreach(_name IN LISTS _store_login_scripts)
    string(REPLACE "-" "_" _embedded_name "${_name}")
    set(_script "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/${_name}.js")
    set(_inc "${CMAKE_CURRENT_BINARY_DIR}/store_${_embedded_name}_js.inc")
    add_custom_command(
      OUTPUT "${_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_script}"
        "-DOUTPUT=${_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_script}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_inc}")
  endforeach()
  if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SEARCH_MAILBOX)
    set(_mailbox_script
      "${CMAKE_CURRENT_SOURCE_DIR}/../../../store-rnps-js-hook/search-mailbox-client.js")
    set(_mailbox_inc "${CMAKE_CURRENT_BINARY_DIR}/store_search_mailbox_client_js.inc")
    add_custom_command(
      OUTPUT "${_mailbox_inc}"
      COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${_mailbox_script}"
        "-DOUTPUT=${_mailbox_inc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      DEPENDS "${_mailbox_script}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EmbedStoreScript.cmake"
      VERBATIM)
    target_sources(HomebrewTabShell PRIVATE "${_mailbox_inc}")
  endif()
endif()

# The visual-only runtime-family trial still needs the administrator-selected
# backend origin copied into the resident helper's private directory. It does
# not compile native login, its IME, or any Store action channel.
if(HOMEBREW_TAB_ENABLE_STORE_RUNTIME_FAMILY_VISUAL_CANDIDATE AND
   NOT HOMEBREW_TAB_ENABLE_STORE_NATIVE_LOGIN)
  target_sources(HomebrewTabShell PRIVATE store_native_login_adapters.cpp)
endif()

if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_FOCUS_PROBE)
  target_sources(HomebrewTabShell PRIVATE
    store_native_focus_probe.cpp
    store_native_focus_probe_ps5.cpp
    store_native_focus_relation.cpp)
  target_link_libraries(HomebrewTabShell PRIVATE SceSystemService)
endif()
if(HOMEBREW_TAB_ENABLE_STORE_NATIVE_SCENE_PROBE OR
   HOMEBREW_TAB_ENABLE_STORE_INSTALL_EXPERIMENT)
  target_sources(HomebrewTabShell PRIVATE store_native_scene_probe.cpp)
endif()
