#include "store_native_install_confirmation.hpp"
#include "store_install_phase_journal.hpp"

#include "onion_cjson.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

namespace homebrew_tab {
namespace {

constexpr auto max_press_age = std::chrono::seconds(5);
constexpr auto max_dialog_age = std::chrono::seconds(45);
constexpr auto max_cross_to_action = std::chrono::milliseconds(750);
// The pad sampler may observe the same physical Cross a tick after the Store
// callback. This is a scheduling allowance, not a second user action.
constexpr auto max_action_to_cross = std::chrono::milliseconds(30);
constexpr auto max_pad_sample_gap = std::chrono::milliseconds(200);
constexpr std::uint32_t cross_button = 0x00004000u;
constexpr std::uint32_t other_face_buttons = 0x0000b000u;

bool append_utf16(std::string_view input, std::u16string &output) {
  for (std::size_t i = 0; i < input.size();) {
    const auto a = static_cast<unsigned char>(input[i++]);
    std::uint32_t code = a;
    unsigned following = 0;
    if (a >= 0xc2 && a <= 0xdf) { code = a & 0x1f; following = 1; }
    else if (a >= 0xe0 && a <= 0xef) { code = a & 0x0f; following = 2; }
    else if (a >= 0xf0 && a <= 0xf4) { code = a & 0x07; following = 3; }
    else if (a >= 0x80) return false;
    if (i + following > input.size()) return false;
    while (following--) {
      const auto b = static_cast<unsigned char>(input[i++]);
      if ((b & 0xc0) != 0x80) return false;
      code = (code << 6) | (b & 0x3f);
    }
    if (code < 0x20 || code == 0x7f ||
        (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff ||
        (a >= 0xe0 && code < 0x800) ||
        (a >= 0xf0 && code < 0x10000) ||
        (a >= 0xc2 && a <= 0xdf && code < 0x80)) return false;
    if (code <= 0xffff) output.push_back(static_cast<char16_t>(code));
    else {
      code -= 0x10000;
      output.push_back(static_cast<char16_t>(0xd800 + (code >> 10)));
      output.push_back(static_cast<char16_t>(0xdc00 + (code & 0x3ff)));
    }
    if (output.size() > 90) return false;
  }
  return !output.empty();
}

bool valid_title(std::string_view title) {
  return !title.empty() && title.size() <= 160 &&
      title.find_first_of("\r\n\t") == std::string_view::npos;
}

bool title_from_projection(const StoreResidentReply &reply,
                           std::string_view id, std::string &out) {
  std::vector<std::string> ids;
  if (!StoreInstallBridge::parse_native_projection(reply, ids) ||
      std::find(ids.begin(), ids.end(), id) == ids.end()) return false;
  onion_cjson::Root root(reply.projection);
  if (!root) return false;
  const cJSON *pages = cJSON_GetObjectItemCaseSensitive(root.get(),
                                                       "categoryPages");
  if (!cJSON_IsArray(pages)) return false;
  unsigned matches = 0;
  for (const cJSON *page = pages->child; page; page = page->next) {
    const cJSON *products = cJSON_GetObjectItemCaseSensitive(page, "products");
    for (const cJSON *product = products ? products->child : nullptr;
         product; product = product->next) {
      const cJSON *product_id = cJSON_GetObjectItemCaseSensitive(product, "id");
      if (!cJSON_IsString(product_id) || !product_id->valuestring ||
          id != product_id->valuestring) continue;
      const cJSON *name = cJSON_GetObjectItemCaseSensitive(product, "name");
      if (++matches != 1 || !cJSON_IsString(name) || !name->valuestring ||
          !valid_title(name->valuestring)) return false;
      out = name->valuestring;
    }
  }
  if (matches != 1) return false;
  // The first category page is also repeated in categoryResponse. Require
  // the same title there, so the prompt cannot silently identify another
  // game when the two projection copies disagree.
  const cJSON *category = cJSON_GetObjectItemCaseSensitive(root.get(),
                                                           "categoryResponse");
  const cJSON *products = cJSON_GetObjectItemCaseSensitive(category, "products");
  for (const cJSON *product = products ? products->child : nullptr;
       product; product = product->next) {
    const cJSON *product_id = cJSON_GetObjectItemCaseSensitive(product, "id");
    if (!cJSON_IsString(product_id) || !product_id->valuestring ||
        id != product_id->valuestring) continue;
    const cJSON *name = cJSON_GetObjectItemCaseSensitive(product, "name");
    if (!cJSON_IsString(name) || !name->valuestring || out != name->valuestring)
      return false;
  }
  return true;
}

struct PendingGuard {
  std::atomic_flag &flag;
  ~PendingGuard() { flag.clear(); }
};

} // namespace

bool StoreNativeCrossPressTracker::observe(
    int user, bool connected, std::uint32_t buttons,
    std::chrono::steady_clock::time_point sampled_at) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!connected || user < 0 || sampled_at ==
          std::chrono::steady_clock::time_point{} ||
      (last_sample_ != std::chrono::steady_clock::time_point{} &&
       sampled_at <= last_sample_)) {
    ready_ = false;
    edge_pending_ = false;
    cross_held_ = false;
    user_ = -1;
    last_sample_ = {};
    return false;
  }
  const bool cross = (buttons & cross_button) != 0;
  if (!ready_ || user_ != user || sampled_at - last_sample_ >
          max_pad_sample_gap) {
    // The first sample is a baseline, never a newly pressed Cross.
    ready_ = true;
    user_ = user;
    cross_held_ = cross;
    edge_pending_ = false;
    last_sample_ = sampled_at;
    return false;
  }
  last_sample_ = sampled_at;
  const bool edge = cross && !cross_held_ &&
      (buttons & other_face_buttons) == 0;
  cross_held_ = cross;
  if (edge) {
    edge_at_ = sampled_at;
    edge_pending_ = true;
  } else if (buttons & other_face_buttons) {
    // Another face action after Cross invalidates its association with a
    // subsequent Store Install action.
    edge_pending_ = false;
  }
  return edge;
}

StoreCrossPressResult StoreNativeCrossPressTracker::consume(
    int user, std::chrono::steady_clock::time_point action_at,
    std::chrono::steady_clock::time_point checked_at) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!ready_ || user < 0 || user != user_ ||
      (checked_at >= last_sample_ &&
       checked_at - last_sample_ > max_pad_sample_gap)) {
    edge_pending_ = false;
    return StoreCrossPressResult::unavailable;
  }
  if (!edge_pending_ || action_at > checked_at ||
      (edge_at_ <= action_at &&
       action_at - edge_at_ > max_cross_to_action) ||
      (edge_at_ > action_at &&
       edge_at_ - action_at > max_action_to_cross))
    return StoreCrossPressResult::unmatched;
  edge_pending_ = false;
  return StoreCrossPressResult::matched;
}

void StoreNativeCrossPressTracker::reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  last_sample_ = {};
  edge_at_ = {};
  user_ = -1;
  ready_ = false;
  cross_held_ = false;
  edge_pending_ = false;
}

bool StoreNativeCrossPressTracker::ready() const {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto now = std::chrono::steady_clock::now();
  return ready_ && last_sample_ <= now &&
      now - last_sample_ <= max_pad_sample_gap;
}

#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
namespace {
struct RawPadSample {
  std::uint32_t buttons;
  std::uint8_t left_x, left_y, right_x, right_y, l2, r2;
  std::uint8_t reserved0[66];
  std::int32_t connected;
  std::uint64_t timestamp_us;
  std::uint8_t extension[16];
  std::uint8_t connected_count;
  std::uint8_t reserved1[15];
};
static_assert(sizeof(RawPadSample) == 120);
static_assert(offsetof(RawPadSample, connected) == 0x4c);
static_assert(offsetof(RawPadSample, timestamp_us) == 0x50);
static_assert(offsetof(RawPadSample, connected_count) == 0x68);

extern "C" {
int sceUserServiceGetForegroundUser(int *);
int scePadInit();
int scePadOpen(int, int, int, const void *);
int scePadReadState(int, RawPadSample *);
int scePadClose(int);
}

} // namespace
#endif

StoreNativePadCrossEvidence::StoreNativePadCrossEvidence() {
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE && \
    (!defined(HBT_STORE_DIAG_SKIP_PAD) || !HBT_STORE_DIAG_SKIP_PAD)
  started_ = pthread_create(&thread_, nullptr, &thread_entry, this) == 0;
#endif
}

StoreNativePadCrossEvidence::~StoreNativePadCrossEvidence() {
  stop_.store(true, std::memory_order_release);
  if (started_) (void)pthread_join(thread_, nullptr);
}

void *StoreNativePadCrossEvidence::thread_entry(void *self) noexcept {
  static_cast<StoreNativePadCrossEvidence *>(self)->sample_loop();
  return nullptr;
}

void StoreNativePadCrossEvidence::sample_loop() noexcept {
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  (void)scePadInit(); // Already-initialized is usable; the read decides.
  int handle = -1;
  int handle_user = -1;
  int pending_user = -1;
  unsigned pending_user_samples = 0;
  unsigned consecutive_read_errors = 0;
  // A single failed read can occur while ShellUI changes scenes. Closing the
  // owned handle immediately can leave scePadOpen returning UNKNOWN_USER on
  // that transition, even though the original handle remains usable.
  constexpr unsigned max_transient_read_errors = 5;
  const auto open_for_user = [this](int user) {
    const int candidate = scePadOpen(user, 0, 0, nullptr);
    if (candidate < 0) {
      last_open_error_.store(candidate, std::memory_order_release);
      open_fail_.fetch_add(1, std::memory_order_relaxed);
    } else {
      last_open_error_.store(0, std::memory_order_release);
      open_ok_.fetch_add(1, std::memory_order_relaxed);
    }
    return candidate;
  };
  while (!stop_.load(std::memory_order_acquire)) {
    int user = -1;
    if (sceUserServiceGetForegroundUser(&user) < 0 || user < 0) {
      foreground_query_fail_.fetch_add(1, std::memory_order_relaxed);
      last_foreground_user_.store(-1, std::memory_order_release);
      {
        std::lock_guard<std::mutex> lock(pad_mutex_);
        tracker_.reset();
        matched_user_.store(-1, std::memory_order_release);
      }
      // The query does not establish a different user. Retain our own handle,
      // but do not read it or accept a Cross edge until the same foreground
      // user is proved again by a fresh sample.
      unavailable_.fetch_add(1, std::memory_order_relaxed);
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      continue;
    }
    last_foreground_user_.store(user, std::memory_order_release);
    if (handle >= 0 && user != handle_user) {
      if (pending_user != user) {
        pending_user = user;
        pending_user_samples = 0;
        foreground_user_change_.fetch_add(1, std::memory_order_relaxed);
      }
      {
        std::lock_guard<std::mutex> lock(pad_mutex_);
        tracker_.reset();
        matched_user_.store(-1, std::memory_order_release);
      }
      // One transient foreground-user sample must not replace an owned
      // handle. No Cross is eligible while the user identity is unsettled.
      if (++pending_user_samples < 3) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        continue;
      }
      // A foreground query may temporarily name a user for whom pad open is
      // refused. Try an independently owned replacement before closing the
      // working handle; while users disagree, both handles are ineligible.
      const int replacement = open_for_user(user);
      if (replacement < 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        continue;
      }
      owned_handle_.store(0, std::memory_order_release);
      owned_user_.store(-1, std::memory_order_release);
      (void)scePadClose(handle);
      close_user_change_.fetch_add(1, std::memory_order_relaxed);
      handle = replacement;
      handle_user = user;
      consecutive_read_errors = 0;
      owned_user_.store(user, std::memory_order_release);
      owned_handle_.store(1, std::memory_order_release);
    }
    pending_user = -1;
    pending_user_samples = 0;
    if (handle < 0) {
      // A borrowed ShellUI handle may share its pad read path with the UI.
      // The install gate must not risk competing for controller records.
      handle = open_for_user(user);
      if (handle < 0) {
        {
          std::lock_guard<std::mutex> lock(pad_mutex_);
          tracker_.reset();
          matched_user_.store(-1, std::memory_order_release);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        continue;
      }
      handle_user = user;
      consecutive_read_errors = 0;
      owned_user_.store(user, std::memory_order_release);
      owned_handle_.store(1, std::memory_order_release);
    }
    RawPadSample raw{};
    const int code = scePadReadState(handle, &raw);
    if (code < 0 || raw.connected == 0) {
      read_fail_.fetch_add(1, std::memory_order_relaxed);
      if (code < 0) last_read_error_.store(code, std::memory_order_release);
      else last_read_error_.store(0, std::memory_order_release);
      {
        std::lock_guard<std::mutex> lock(pad_mutex_);
        tracker_.reset();
        matched_user_.store(-1, std::memory_order_release);
      }
      if (code < 0) {
        if (++consecutive_read_errors >= max_transient_read_errors) {
          owned_handle_.store(0, std::memory_order_release);
          owned_user_.store(-1, std::memory_order_release);
          (void)scePadClose(handle);
          close_read_error_.fetch_add(1, std::memory_order_relaxed);
          handle = -1;
          handle_user = -1;
          consecutive_read_errors = 0;
        }
      } else {
        consecutive_read_errors = 0;
      }
    } else {
      consecutive_read_errors = 0;
      last_read_error_.store(0, std::memory_order_release);
      read_ok_.fetch_add(1, std::memory_order_relaxed);
      std::lock_guard<std::mutex> lock(pad_mutex_);
      if (tracker_.observe(user, true, raw.buttons,
              std::chrono::steady_clock::now()))
        edges_.fetch_add(1, std::memory_order_relaxed);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  owned_handle_.store(0, std::memory_order_release);
  owned_user_.store(-1, std::memory_order_release);
  if (handle >= 0) (void)scePadClose(handle);
#endif
}

StoreCrossPressResult StoreNativePadCrossEvidence::consume_recent_cross(
    std::chrono::steady_clock::time_point action_at) {
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  int user = -1;
  if (!ready() || !started_ ||
      sceUserServiceGetForegroundUser(&user) < 0 || user < 0 ||
      user != owned_user_.load(std::memory_order_acquire)) {
    {
      std::lock_guard<std::mutex> lock(pad_mutex_);
      matched_user_.store(-1, std::memory_order_release);
    }
    unavailable_.fetch_add(1, std::memory_order_relaxed);
    return StoreCrossPressResult::unavailable;
  }
  StoreCrossPressResult result = StoreCrossPressResult::unmatched;
  // The 10 ms sampler and Store callback run on separate threads. Check for
  // one additional sampler tick before deciding there was no Cross edge.
  const auto deadline = action_at + max_action_to_cross;
  do {
    {
      std::lock_guard<std::mutex> lock(pad_mutex_);
      result = tracker_.consume(user, action_at,
          std::chrono::steady_clock::now());
      if (result == StoreCrossPressResult::matched)
        matched_user_.store(user, std::memory_order_release);
    }
    if (result != StoreCrossPressResult::unmatched ||
        std::chrono::steady_clock::now() >= deadline) break;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  } while (true);
  if (result == StoreCrossPressResult::matched)
    matched_.fetch_add(1, std::memory_order_relaxed);
  else if (result == StoreCrossPressResult::unmatched)
    unmatched_.fetch_add(1, std::memory_order_relaxed);
  else unavailable_.fetch_add(1, std::memory_order_relaxed);
  if (result != StoreCrossPressResult::matched) {
    std::lock_guard<std::mutex> lock(pad_mutex_);
    matched_user_.store(-1, std::memory_order_release);
  }
  return result;
#else
  (void)action_at;
  unavailable_.fetch_add(1, std::memory_order_relaxed);
  return StoreCrossPressResult::unavailable;
#endif
}

bool StoreNativePadCrossEvidence::matched_user_still_current() {
#if defined(HBT_STORE_PS5_PAD_EDGE) && HBT_STORE_PS5_PAD_EDGE
  int user = -1;
  if (!ready() || !started_ ||
      sceUserServiceGetForegroundUser(&user) < 0 || user < 0 ||
      user != owned_user_.load(std::memory_order_acquire))
    return false;
  std::lock_guard<std::mutex> lock(pad_mutex_);
  return matched_user_.load(std::memory_order_acquire) == user &&
      ready();
#else
  return false;
#endif
}

std::string StoreNativePadCrossEvidence::numeric_report() const {
  return "pad_sampler_active=" + std::to_string(started_) +
      "\npad_ready=" + std::to_string(ready()) +
      "\npad_open_ok=" + std::to_string(open_ok_.load()) +
      "\npad_open_fail=" + std::to_string(open_fail_.load()) +
      "\npad_owned_handle=" + std::to_string(owned_handle_.load()) +
      "\npad_owned_user=" + std::to_string(owned_user_.load()) +
      "\npad_last_foreground_user=" +
          std::to_string(last_foreground_user_.load()) +
      "\npad_last_open_error=" + std::to_string(last_open_error_.load()) +
      "\npad_last_read_error=" + std::to_string(last_read_error_.load()) +
      "\npad_foreground_query_fail=" +
          std::to_string(foreground_query_fail_.load()) +
      "\npad_foreground_user_change=" +
          std::to_string(foreground_user_change_.load()) +
      "\npad_close_user_change=" +
          std::to_string(close_user_change_.load()) +
      "\npad_close_read_error=" +
          std::to_string(close_read_error_.load()) +
      "\npad_read_ok=" + std::to_string(read_ok_.load()) +
      "\npad_read_fail=" + std::to_string(read_fail_.load()) +
      "\npad_cross_edges=" + std::to_string(edges_.load()) +
      "\npad_cross_matched=" + std::to_string(matched_.load()) +
      "\npad_cross_unmatched=" + std::to_string(unmatched_.load()) +
      "\npad_unavailable=" + std::to_string(unavailable_.load()) + "\n";
}

StoreInstallImeConsent::StoreInstallImeConsent(StoreImePlatform &platform)
    : platform_(platform) {}

StoreInstallImeConsent::~StoreInstallImeConsent() {
  platform_.close();
  std::fill(input_.begin(), input_.end(), 0);
}

bool StoreInstallImeConsent::confirm_exact_title(std::string_view title) {
  if (!valid_title(title)) return false;
  std::u16string prompt = u"Install ";
  if (!append_utf16(title, prompt)) return false;
  prompt.append(u"? Type INSTALL");
  if (prompt.size() >= 96) return false;
  std::fill(input_.begin(), input_.end(), 0);
  if (!platform_.open(prompt, input_.data(), 15, false)) return false;
  const auto opened = std::chrono::steady_clock::now();
  StorePromptResult result = StorePromptResult::open;
  while (result == StorePromptResult::open &&
         std::chrono::steady_clock::now() - opened <= max_dialog_age) {
    result = platform_.poll();
    if (result == StorePromptResult::open)
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  const bool confirmed = result == StorePromptResult::accepted &&
      std::equal(input_.begin(), input_.begin() + 7, u"INSTALL") &&
      input_[7] == 0;
  platform_.close();
  std::fill(input_.begin(), input_.end(), 0);
  return confirmed;
}

StoreNativeInstallCorroborator::StoreNativeInstallCorroborator(
    StoreResidentIo &io, StoreInstallForeground &foreground,
    StoreInstallConsentDialog &dialog)
    : io_(io), foreground_(foreground), dialog_(dialog) {}

StoreNativeInstallCorroborator::StoreNativeInstallCorroborator(
    StoreResidentIo &io, StoreInstallForeground &foreground,
    StoreInstallConsentDialog &dialog, StorePhysicalCrossEvidence &physical)
    : io_(io), foreground_(foreground), dialog_(dialog),
      physical_(&physical) {}

bool StoreNativeInstallCorroborator::corroborate(
    std::string_view synthetic_product_id, std::uint64_t epoch,
    std::uint64_t sequence,
    std::chrono::steady_clock::time_point observed_at) {
  std::string title;
  int user_id = -1;
  return corroborate_queued_intent(synthetic_product_id, epoch, sequence,
                                   observed_at, title, user_id);
}

bool StoreNativeInstallCorroborator::corroborate_queued_intent(
    std::string_view synthetic_product_id, std::uint64_t epoch,
    std::uint64_t sequence,
    std::chrono::steady_clock::time_point observed_at,
    std::string &verified_title, int &verified_user) {
  verified_title.clear();
  verified_user = -1;
  if (pending_.test_and_set()) {
    last_result_code_.store(2, std::memory_order_release); // already pending
    return false;
  }
  PendingGuard pending{pending_};
  const auto now = std::chrono::steady_clock::now();
  if (!epoch || !sequence || observed_at > now ||
      now - observed_at > max_press_age) {
    last_result_code_.store(3, std::memory_order_release); // stale marker
    return false;
  }
  if (!foreground_.is_current_store()) {
    last_result_code_.store(4, std::memory_order_release); // wrong scene
    return false;
  }
  write_store_install_phase(2); // recent native Store scene corroborated
  // In direct mode a JS callback cannot replace the native Cross edge. The
  // pad must be readable and its edge must predate this exact action marker.
  // An unavailable or unmatched pad never falls back to a second prompt.
  if (physical_) {
    const auto cross = physical_->consume_recent_cross(observed_at);
    if (cross != StoreCrossPressResult::matched) {
      last_result_code_.store(
          cross == StoreCrossPressResult::unavailable ? 5u : 6u,
          std::memory_order_release); // pad absent or no matching edge
      return false;
    }
    write_store_install_phase(3); // physical Cross matched
  }
  const StoreResidentReply projection = fetch_store_authenticated_projection(io_);
  std::string title;
  if (!title_from_projection(projection, synthetic_product_id, title) ||
      !foreground_.is_current_store()) {
    last_result_code_.store(7, std::memory_order_release); // product/scene
    return false;
  }
  write_store_install_phase(4); // first authenticated projection matched
  const bool consented = physical_ || dialog_.confirm_exact_title(title);
  if (!consented || !foreground_.is_current_store()) {
    last_result_code_.store(8, std::memory_order_release); // consent/scene
    return false;
  }
  // The catalog may change while the system keyboard is open. Require the
  // same authenticated product and title immediately before KFCQI dispatch;
  // a changed title must never inherit an earlier user's consent.
  const StoreResidentReply latest = fetch_store_authenticated_projection(io_);
  std::string latest_title;
  const bool accepted =
      title_from_projection(latest, synthetic_product_id, latest_title) &&
      latest_title == title && foreground_.is_current_store() &&
      (!physical_ || physical_->matched_user_still_current());
  last_result_code_.store(accepted ? 1u : 9u,
      std::memory_order_release); // accepted or changed catalog/scene
  if (accepted) {
    verified_user = physical_ ? physical_->matched_user_id() : -1;
    if (physical_ && verified_user < 0) return false;
    verified_title = std::move(title);
    write_store_install_phase(5); // second projection/user/scene matched
  }
  return accepted;
}

bool StoreNativeInstallCorroborator::revalidate_queued_intent(
    std::string_view synthetic_product_id, std::string_view title,
    int user_id) {
  if (!valid_title(title) || !foreground_.is_current_store()) return false;
  if (physical_ && (user_id < 0 ||
      physical_->matched_user_id() != user_id ||
      !physical_->matched_user_still_current())) return false;
  const StoreResidentReply projection = fetch_store_authenticated_projection(io_);
  std::string current_title;
  return title_from_projection(projection, synthetic_product_id,
      current_title) && current_title == title &&
      foreground_.is_current_store() &&
      (!physical_ || (physical_->matched_user_id() == user_id &&
                     physical_->matched_user_still_current()));
}

bool StoreNativeInstallCorroborator::recheck_current_store() {
  return foreground_.is_current_store() &&
      (!physical_ || physical_->matched_user_still_current());
}

} // namespace homebrew_tab
