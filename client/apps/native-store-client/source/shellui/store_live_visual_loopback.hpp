// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "store_live_visual.hpp"
#include "store_native_login.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StoreLiveVisualLoopbackResult {
  disabled, waiting, served, unchanged, preflight, unavailable, rejected,
  io_error
};

struct StoreLiveVisualLoopbackBatch {
  unsigned processed = 0;
  unsigned served = 0;
  unsigned rejected = 0;
};

// The resident worker alone calls start, publish, invalidate, poll_once, and
// stop. StoreLiveVisual remains the source of truth: a reply is sent only when
// its current immutable projection is the one paired with the copied JSON and
// its five-second lease is still valid. The status-only listener can also
// return a bounded read-only install progress snapshot from native KFCQS.
// No credentials, helper key, URL, or package selection enters this listener.
class StoreLiveVisualLoopbackListener {
public:
  explicit StoreLiveVisualLoopbackListener(StoreLiveVisual &visual)
      : visual_(visual) {}
  ~StoreLiveVisualLoopbackListener();
  StoreLiveVisualLoopbackListener(const StoreLiveVisualLoopbackListener &) =
      delete;
  StoreLiveVisualLoopbackListener &operator=(
      const StoreLiveVisualLoopbackListener &) = delete;

  bool start(std::string_view nonce, std::uint16_t port = 19181,
             bool status_only = false,
             void (*checkpoint)(const char *) = nullptr,
             bool public_feed = false);
  StoreVisualLoad publish_validated(std::string_view body,
                                    std::string_view category_id,
                                    unsigned product_count,
                                    std::uint64_t fetched_ms);
  void invalidate();
  void set_form_status(StoreLoginFormStatus status) { form_status_ = status; }
  void set_account_state_json(std::string status);
  // ShellUI passes only the resident reader's validated public queue
  // projection. This remains read-only and follows the current nonce lease.
  void set_queue_state_json(std::string status);
  void set_saved_state_json(std::string status);
  void set_install_status_json(std::string status);
  // Validated native bridge material is exposed only while the worker's
  // signed-in Store scene, pad, epoch, and press channel gates are current.
  void set_install_arm_json(std::string arm);
  void set_install_arm_available(bool available) {
    install_arm_available_ = available;
  }
  StoreLiveVisualLoopbackResult poll_once(std::uint64_t now_ms,
                                          unsigned max_work_ms = 350);
  // Readiness is only a hint for the single worker. A caller must refresh
  // scene-gated response state before polling a pending client.
  bool has_pending_client() const;
  // Runtime-family public requests share one local port. Drain a small burst
  // without delaying the worker's next native Store scene sample.
  StoreLiveVisualLoopbackBatch drain_public_burst(std::uint64_t now_ms);
  void stop();

  bool active() const { return fd_ >= 0; }
  std::uint16_t port() const { return port_; }
  unsigned last_reject_reason() const { return last_reject_reason_; }

private:
  StoreLiveVisual &visual_;
  int fd_ = -1;
  char nonce_[33]{};
  std::uint16_t port_ = 0;
  bool status_only_ = false;
  bool public_feed_ = false;
  std::uint64_t revision_ = 0;
  unsigned last_reject_reason_ = 0;
  std::shared_ptr<const StoreLiveVisual::Projection> published_;
  std::shared_ptr<const std::string> body_;
  StoreLoginFormStatus form_status_{};
  std::string account_state_json_ = "null";
  std::string queue_state_json_ = "null";
  std::string saved_state_json_ = "null";
  std::string install_status_json_ =
      "{\"v\":1,\"state\":\"unavailable\",\"productId\":\"\","
      "\"progress\":0,\"bytes\":0,\"total\":0}";
  std::string install_arm_json_ = "null";
  bool install_arm_available_ = false;

  std::string response_for(std::string_view request, std::uint64_t now_ms,
                           StoreLiveVisualLoopbackResult &result);
};

} // namespace homebrew_tab
