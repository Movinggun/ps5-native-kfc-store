#pragma once

#include "store_native_login.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

enum class StoreSearchState { idle, keyboard, ready, cancelled, failed };

// The prompt uses the system keyboard in ordinary (unmasked) text mode.
// Calling code owns Store-thread delivery of the resulting script. It must
// never log that script or the query, and must not evaluate it on a worker.
class StoreNativeSearch final {
public:
  explicit StoreNativeSearch(StoreLoginPrompt &prompt);
  ~StoreNativeSearch();
  StoreNativeSearch(const StoreNativeSearch &) = delete;
  StoreNativeSearch &operator=(const StoreNativeSearch &) = delete;

  // A genuine Search action in the exact original Store executor starts one
  // keyboard request. This does not contact Sony or the KFC native app.
  bool begin_after_store_search_press(std::string_view executor_name,
                                      bool overlay_ready,
                                      bool press_observed);
  // Call on the native dialog worker, never inside ConsoleLog or RunScript.
  void tick();
  // Call on the Store JavaScript thread, with the same executor instance.
  // The returned code is ASCII and contains percent-encoded UTF-8 query data.
  std::string take_submission_script(std::string_view executor_name);
  // Alternative delivery through a one-shot loopback mailbox. The caller
  // must pass the returned string directly to StoreSearchMailbox::publish,
  // which clears it even on failure. Never log or persist this value.
  std::string take_mailbox_query(std::string_view executor_name);
  void cancel();
  StoreSearchState state() const { return state_; }

private:
  StoreLoginPrompt &prompt_;
  StoreSearchState state_ = StoreSearchState::idle;
  std::string executor_name_;
  std::string query_;

  void clear_query();
};

// Public for host tests and future native callback adapters. Rejects invalid
// UTF-8 and control characters before any query reaches the Store renderer.
bool valid_native_search_query(std::string_view query);
std::string store_search_submission_script(std::string_view query);

} // namespace homebrew_tab
