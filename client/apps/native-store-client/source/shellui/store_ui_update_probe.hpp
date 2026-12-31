#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

// Stage one observes only whether PUI.Application.Update runs. The separately
// opted-in stage two samples scene identity on that UI thread. Neither stage
// is an Install foreground authorization.
enum class StoreUiUpdateHookStatus : std::uint32_t {
  not_attempted = 0,
  armed = 1,
  firmware_unavailable = 2,
  wrong_firmware = 3,
  pui_image_missing = 4,
  pui_class_missing = 5,
  update_shape_unknown = 6,
  target_unsafe = 7,
  detour_prepare_failed = 8,
  target_changed = 9,
  detour_commit_failed = 10,
};

enum class StoreUiSceneKind : std::uint32_t {
  unknown = 0,
  store_app = 1,
  home_app = 2,
  other_app = 3,
  react = 4,
  modal = 5,
  other = 6,
  store_main_react = 7,
  store_standalone_react = 8,
};

enum class StoreUiSceneStatus : std::uint32_t {
  not_sampled = 0,
  ok = 1,
  api_missing = 2,
  getter_shape = 3,
  pin_failed = 4,
  null_scene = 5,
  managed_exception = 6,
  invalid_text = 7,
  missing_parent = 8,
  unsafe_parent = 9,
  cycle = 10,
  depth_limit = 11,
};

inline StoreUiSceneKind classify_store_ui_scene_text(
    std::string_view shown) {
  if (shown == "Render.NPXS40047 : AppScene")
    return StoreUiSceneKind::store_app;
  if (shown == "Render.NPXS40002 : AppScene")
    return StoreUiSceneKind::home_app;
  if (shown.ends_with(" : AppScene"))
    return StoreUiSceneKind::other_app;
  if (shown.find("IME") != std::string_view::npos ||
      shown.find("Ime") != std::string_view::npos ||
      shown.find("Keyboard") != std::string_view::npos)
    return StoreUiSceneKind::modal;
  if (shown == "Main : ReactScene")
    return StoreUiSceneKind::store_main_react;
  if (shown == "StandaloneView : ReactScene")
    return StoreUiSceneKind::store_standalone_react;
  if (shown.ends_with(" : ReactScene"))
    return StoreUiSceneKind::react;
  return StoreUiSceneKind::other;
}

struct StoreUiSceneObservation {
  StoreUiSceneStatus status = StoreUiSceneStatus::not_sampled;
  StoreUiSceneKind leaf = StoreUiSceneKind::unknown;
  StoreUiSceneKind nearest_app = StoreUiSceneKind::unknown;
  std::uint32_t app_depth = 0;
};

inline bool store_ui_scene_enable_request(std::string_view body,
                                          std::uint32_t pid,
                                          std::uint64_t generation) {
  return pid != 0 && generation != 0 &&
      body == "pid=" + std::to_string(pid) + "\ngeneration=" +
          std::to_string(generation) + "\nenable=1\n";
}

struct StoreUiUpdateProbeSnapshot {
  StoreUiUpdateHookStatus hook_status =
      StoreUiUpdateHookStatus::not_attempted;
  std::uint32_t callback_count = 0;
  std::uint64_t first_callback_ms = 0;
  std::uint64_t last_callback_ms = 0;
  std::uint32_t scene_probe_enabled = 0;
  StoreUiSceneStatus scene_metadata_status = StoreUiSceneStatus::not_sampled;
  std::uint32_t scene_samples = 0;
  std::uint32_t scene_ok = 0;
  std::uint32_t scene_store_app = 0;
  std::uint32_t scene_home_app = 0;
  std::uint32_t scene_other_app = 0;
  std::uint32_t scene_modal_leaf = 0;
  std::uint32_t scene_store_main = 0;
  std::uint32_t scene_store_detail = 0;
  StoreUiSceneObservation last_scene{};
  std::uint64_t last_scene_ms = 0;
};

// This is only a boot-local prerequisite for arming the fresh UI callback
// challenge. It does not authorize an Install press or replace its scene,
// account, product, pad, and helper checks.
inline bool store_ui_scene_auto_latch_ready(
    const StoreUiUpdateProbeSnapshot &scene,
    std::uint64_t hook_generation, std::uint64_t current_generation) {
  return hook_generation != 0 && hook_generation == current_generation &&
      scene.hook_status == StoreUiUpdateHookStatus::armed &&
      scene.scene_probe_enabled == 1 &&
      scene.scene_metadata_status == StoreUiSceneStatus::ok &&
      scene.scene_home_app > 0 && scene.scene_store_main > 0;
}

class StoreUiUpdateProbe {
public:
  static constexpr std::uint32_t max_callback_count = 1000000000u;

  // A KFCHen reinjection removes the old callbacks while ShellUI can keep
  // the same PID and native generation. Require fresh Home and Store samples
  // from the newly registered broker before arming Install again.
  void reset_for_new_hook_owner() {
    hook_status_.store(StoreUiUpdateHookStatus::not_attempted,
                       std::memory_order_release);
    callback_count_.store(0, std::memory_order_release);
    first_callback_ms_.store(0, std::memory_order_release);
    last_callback_ms_.store(0, std::memory_order_release);
    scene_probe_enabled_.store(0, std::memory_order_release);
    scene_metadata_status_.store(StoreUiSceneStatus::not_sampled,
                                 std::memory_order_release);
    last_scene_attempt_ms_.store(0, std::memory_order_release);
    scene_samples_.store(0, std::memory_order_release);
    scene_ok_.store(0, std::memory_order_release);
    scene_store_app_.store(0, std::memory_order_release);
    scene_home_app_.store(0, std::memory_order_release);
    scene_other_app_.store(0, std::memory_order_release);
    scene_modal_leaf_.store(0, std::memory_order_release);
    scene_store_main_.store(0, std::memory_order_release);
    scene_store_detail_.store(0, std::memory_order_release);
    last_scene_revision_.fetch_add(1, std::memory_order_acq_rel);
    last_scene_status_.store(StoreUiSceneStatus::not_sampled,
                             std::memory_order_relaxed);
    last_scene_leaf_.store(StoreUiSceneKind::unknown,
                           std::memory_order_relaxed);
    last_scene_app_.store(StoreUiSceneKind::unknown,
                          std::memory_order_relaxed);
    last_scene_depth_.store(0, std::memory_order_relaxed);
    last_scene_ms_.store(0, std::memory_order_relaxed);
    last_scene_revision_.fetch_add(1, std::memory_order_release);
  }

  void set_hook_status(StoreUiUpdateHookStatus status) {
    hook_status_.store(status, std::memory_order_release);
  }

  void set_scene_probe_enabled(bool enabled) {
    scene_probe_enabled_.store(enabled ? 1u : 0u,
                               std::memory_order_release);
  }

  void set_scene_metadata_status(StoreUiSceneStatus status) {
    scene_metadata_status_.store(status, std::memory_order_release);
  }

  // Stage one performs only this counter update and the original PUI call.
  // Stage two opts into the separate, bounded scene sampler on that thread.
  void record_callback(std::uint64_t monotonic_ms) {
    if (monotonic_ms == 0) return;
    std::uint64_t empty = 0;
    (void)first_callback_ms_.compare_exchange_strong(
        empty, monotonic_ms, std::memory_order_relaxed);
    std::uint32_t count = callback_count_.load(std::memory_order_relaxed);
    while (count < max_callback_count &&
           !callback_count_.compare_exchange_weak(
               count, count + 1, std::memory_order_relaxed)) {}
    last_callback_ms_.store(monotonic_ms, std::memory_order_release);
  }

  // The caller has already verified that this is the UI callback. A failed
  // or reentrant attempt does not authorize anything and does not block it.
  bool begin_scene_sample(std::uint64_t now_ms,
                          bool allow_periodic = true) {
    if (!allow_periodic || !now_ms ||
        scene_metadata_status_.load(std::memory_order_acquire) !=
            StoreUiSceneStatus::ok) return false;
    std::uint64_t previous = last_scene_attempt_ms_.load(
        std::memory_order_relaxed);
    while (!previous ||
           (now_ms >= previous && now_ms - previous >= 500)) {
      if (last_scene_attempt_ms_.compare_exchange_weak(
              previous, now_ms, std::memory_order_acq_rel)) return true;
    }
    return false;
  }

  void record_scene(StoreUiSceneObservation observation,
                    std::uint64_t monotonic_ms) {
    if (!monotonic_ms || !scene_probe_enabled_.load(
                             std::memory_order_acquire)) return;
    auto increment = [](std::atomic<std::uint32_t> &counter) {
      std::uint32_t count = counter.load(std::memory_order_relaxed);
      while (count < max_callback_count &&
             !counter.compare_exchange_weak(
                 count, count + 1, std::memory_order_relaxed)) {}
    };
    increment(scene_samples_);
    if (observation.status == StoreUiSceneStatus::ok) increment(scene_ok_);
    if (observation.nearest_app == StoreUiSceneKind::store_app)
      increment(scene_store_app_);
    if (observation.status == StoreUiSceneStatus::ok &&
        observation.nearest_app == StoreUiSceneKind::home_app &&
        observation.app_depth <= 8)
      increment(scene_home_app_);
    if (observation.nearest_app == StoreUiSceneKind::other_app)
      increment(scene_other_app_);
    // A system keyboard can have no AppScene parent. Its classified modal
    // leaf is still useful negative evidence for the phase check; the
    // foreground gate separately requires status=ok and an exact Store app.
    if ((observation.status == StoreUiSceneStatus::ok ||
         observation.status == StoreUiSceneStatus::missing_parent) &&
        observation.leaf == StoreUiSceneKind::modal)
      increment(scene_modal_leaf_);
    if (observation.status == StoreUiSceneStatus::ok &&
        observation.nearest_app == StoreUiSceneKind::store_app &&
        observation.app_depth > 0 && observation.app_depth <= 8) {
      if (observation.leaf == StoreUiSceneKind::store_main_react)
        increment(scene_store_main_);
      if (observation.leaf == StoreUiSceneKind::store_standalone_react)
        increment(scene_store_detail_);
    }
    // A UI callback is the sole writer. The worker accepts only an even,
    // unchanged revision so one report cannot mix two scene observations.
    last_scene_revision_.fetch_add(1, std::memory_order_acq_rel);
    last_scene_status_.store(observation.status, std::memory_order_relaxed);
    last_scene_leaf_.store(observation.leaf, std::memory_order_relaxed);
    last_scene_app_.store(observation.nearest_app, std::memory_order_relaxed);
    last_scene_depth_.store(observation.app_depth, std::memory_order_relaxed);
    last_scene_ms_.store(monotonic_ms, std::memory_order_relaxed);
    last_scene_revision_.fetch_add(1, std::memory_order_release);
  }

  StoreUiUpdateProbeSnapshot snapshot() const {
    StoreUiUpdateProbeSnapshot sample{
        hook_status_.load(std::memory_order_acquire),
        callback_count_.load(std::memory_order_acquire),
        first_callback_ms_.load(std::memory_order_acquire),
        last_callback_ms_.load(std::memory_order_acquire),
        scene_probe_enabled_.load(std::memory_order_acquire),
        scene_metadata_status_.load(std::memory_order_acquire),
        scene_samples_.load(std::memory_order_acquire),
        scene_ok_.load(std::memory_order_acquire),
        scene_store_app_.load(std::memory_order_acquire),
        scene_home_app_.load(std::memory_order_acquire),
        scene_other_app_.load(std::memory_order_acquire),
        scene_modal_leaf_.load(std::memory_order_acquire),
        scene_store_main_.load(std::memory_order_acquire),
        scene_store_detail_.load(std::memory_order_acquire),
        {},
        0,
    };
    for (unsigned attempt = 0; attempt < 3; ++attempt) {
      const auto before = last_scene_revision_.load(std::memory_order_acquire);
      if (before & 1u) continue;
      const StoreUiSceneObservation last{
          last_scene_status_.load(std::memory_order_relaxed),
          last_scene_leaf_.load(std::memory_order_relaxed),
          last_scene_app_.load(std::memory_order_relaxed),
          last_scene_depth_.load(std::memory_order_relaxed)};
      const auto last_ms = last_scene_ms_.load(std::memory_order_relaxed);
      const auto after = last_scene_revision_.load(std::memory_order_acquire);
      if (before == after && !(after & 1u)) {
        sample.last_scene = last;
        sample.last_scene_ms = last_ms;
        break;
      }
    }
    return sample;
  }

private:
  std::atomic<StoreUiUpdateHookStatus> hook_status_{
      StoreUiUpdateHookStatus::not_attempted};
  std::atomic<std::uint32_t> callback_count_{0};
  std::atomic<std::uint64_t> first_callback_ms_{0};
  std::atomic<std::uint64_t> last_callback_ms_{0};
  std::atomic<std::uint32_t> scene_probe_enabled_{0};
  std::atomic<StoreUiSceneStatus> scene_metadata_status_{
      StoreUiSceneStatus::not_sampled};
  std::atomic<std::uint64_t> last_scene_attempt_ms_{0};
  std::atomic<std::uint32_t> scene_samples_{0};
  std::atomic<std::uint32_t> scene_ok_{0};
  std::atomic<std::uint32_t> scene_store_app_{0};
  std::atomic<std::uint32_t> scene_home_app_{0};
  std::atomic<std::uint32_t> scene_other_app_{0};
  std::atomic<std::uint32_t> scene_modal_leaf_{0};
  std::atomic<std::uint32_t> scene_store_main_{0};
  std::atomic<std::uint32_t> scene_store_detail_{0};
  std::atomic<std::uint32_t> last_scene_revision_{0};
  std::atomic<StoreUiSceneStatus> last_scene_status_{
      StoreUiSceneStatus::not_sampled};
  std::atomic<StoreUiSceneKind> last_scene_leaf_{StoreUiSceneKind::unknown};
  std::atomic<StoreUiSceneKind> last_scene_app_{StoreUiSceneKind::unknown};
  std::atomic<std::uint32_t> last_scene_depth_{0};
  std::atomic<std::uint64_t> last_scene_ms_{0};
};

inline std::string store_ui_update_probe_report(
    std::uint32_t pid, std::uint64_t generation, std::uint32_t firmware,
    std::uint64_t report_ms, StoreUiUpdateProbeSnapshot sample,
    std::uint32_t install_latch_status = 0) {
  const std::uint64_t age_ms =
      sample.last_callback_ms && report_ms >= sample.last_callback_ms
          ? report_ms - sample.last_callback_ms
          : 0;
  return "pid=" + std::to_string(pid) +
      "\ngeneration=" + std::to_string(generation) +
      "\nfirmware=" + std::to_string(firmware) +
      "\nhook_status=" +
      std::to_string(static_cast<std::uint32_t>(sample.hook_status)) +
      "\ncallback_count=" + std::to_string(sample.callback_count) +
      "\nfirst_callback_ms=" + std::to_string(sample.first_callback_ms) +
      "\nlast_callback_ms=" + std::to_string(sample.last_callback_ms) +
      "\nreport_ms=" + std::to_string(report_ms) +
      "\nlast_age_ms=" + std::to_string(age_ms) +
      "\nscene_probe_enabled=" +
      std::to_string(sample.scene_probe_enabled) +
      "\nscene_metadata_status=" +
      std::to_string(static_cast<std::uint32_t>(
          sample.scene_metadata_status)) +
      "\nscene_samples=" + std::to_string(sample.scene_samples) +
      "\nscene_ok=" + std::to_string(sample.scene_ok) +
      "\nscene_store_app=" + std::to_string(sample.scene_store_app) +
      "\nscene_home_app=" + std::to_string(sample.scene_home_app) +
      "\nscene_other_app=" + std::to_string(sample.scene_other_app) +
      "\nscene_modal_leaf=" + std::to_string(sample.scene_modal_leaf) +
      "\nscene_store_main=" + std::to_string(sample.scene_store_main) +
      "\nscene_store_detail=" + std::to_string(sample.scene_store_detail) +
      "\nlast_scene_status=" +
      std::to_string(static_cast<std::uint32_t>(sample.last_scene.status)) +
      "\nlast_scene_leaf=" +
      std::to_string(static_cast<std::uint32_t>(sample.last_scene.leaf)) +
      "\nlast_scene_app=" +
      std::to_string(static_cast<std::uint32_t>(sample.last_scene.nearest_app)) +
      "\nlast_scene_depth=" +
      std::to_string(sample.last_scene.app_depth) +
      "\nlast_scene_ms=" + std::to_string(sample.last_scene_ms) +
      "\ninstall_latch_status=" + std::to_string(install_latch_status) +
      "\ninstall_enabled=" +
      std::to_string(install_latch_status == 1 ? 1u : 0u) + "\n";
}

} // namespace homebrew_tab
