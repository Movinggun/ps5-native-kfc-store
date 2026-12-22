#pragma once

#include "store_native_install_confirmation.hpp"
#include "store_native_scene_probe.hpp"

#include <chrono>
#include <mutex>
#include <string>

namespace homebrew_tab {

// Implemented by a fresh native FocusActiveScene/superScene walk. Return the
// nearest AppScene identity, not the generic focused ReactScene leaf or a
// farther Home ancestor. A cached Store string cannot authorize a press.
class StoreNativeSceneReader {
public:
  virtual ~StoreNativeSceneReader() = default;
  virtual bool read_nearest_app_scene(std::string &scene) = 0;
};

// Source-only adapter for the install candidate. Console validation must show
// that the exact scene string distinguishes Home, Store, and Game Library
// before a caller may opt in. The default always refuses installation.
class StoreExactSceneForeground final : public StoreInstallForeground {
public:
  explicit StoreExactSceneForeground(StoreNativeSceneReader &reader,
                                     bool console_validated = false)
      : reader_(reader), console_validated_(console_validated) {}

  bool is_current_store() override {
    if (!console_validated_) return false;
    std::string scene;
    return reader_.read_nearest_app_scene(scene) &&
        classify_store_native_scene(scene) == StoreNativeSceneKind::store;
  }

private:
  StoreNativeSceneReader &reader_;
  const bool console_validated_;
};

// The Store worker publishes fresh native scene reads. The install dispatcher
// only reads this bounded snapshot; it never invokes managed PUI methods from
// its own pthread while the Store action callback is on the stack.
class StoreRecentSceneForeground final : public StoreInstallForeground {
public:
  static constexpr auto max_age = std::chrono::milliseconds(500);

  void publish_from_reader(StoreNativeSceneReader &reader) {
    const auto sampled_at = std::chrono::steady_clock::now();
    std::string scene;
    const auto kind = reader.read_nearest_app_scene(scene) ?
        classify_store_native_scene(scene) :
        StoreNativeSceneKind::unavailable;
    publish_sample(kind, sampled_at);
  }

  void publish_sample(StoreNativeSceneKind kind,
      std::chrono::steady_clock::time_point sampled_at) {
    std::lock_guard<std::mutex> lock(mutex_);
    kind_ = kind;
    sampled_at_ = sampled_at;
  }

  bool is_current_store() override {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto now = std::chrono::steady_clock::now();
    return kind_ == StoreNativeSceneKind::store &&
        sampled_at_ != std::chrono::steady_clock::time_point{} &&
        sampled_at_ <= now && now - sampled_at_ <= max_age;
  }

private:
  std::mutex mutex_;
  StoreNativeSceneKind kind_ = StoreNativeSceneKind::unavailable;
  std::chrono::steady_clock::time_point sampled_at_{};
};

} // namespace homebrew_tab
