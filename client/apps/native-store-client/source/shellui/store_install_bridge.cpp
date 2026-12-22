#include "store_install_bridge.hpp"
#include "store_press_message_channel.hpp"

#include "store_executor_name.hpp"
#if defined(HBT_STORE_PUBLIC_BUILD) && HBT_STORE_PUBLIC_BUILD
#include "store_hbc_identity.hpp"
#else
#include "../../../store-rnps-probe/active_hbc_identity.hpp"
#endif
#include "../../../kfc-shop/native/self-updater/self_update_sha256.h"

#include "onion_cjson.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>
#include <string>

namespace homebrew_tab {
namespace {

constexpr std::string_view product_prefix = "KF0000-KFCB00000_00-";
constexpr std::string_view kfc_namespace = "d3ba67aa9cdd4f2d87c952e78370e9e3";
constexpr auto max_press_age = std::chrono::seconds(5);
constexpr auto max_projection_age = std::chrono::minutes(10);

bool valid_product(std::string_view id) {
  if (id.size() != 36 || id.substr(0, product_prefix.size()) != product_prefix)
    return false;
  for (char ch : id.substr(product_prefix.size()))
    if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')))
      return false;
  return true;
}

bool valid_uuid(std::string_view value) {
  if (value.size() != 36) return false;
  for (std::size_t i = 0; i < value.size(); ++i) {
    const bool dash = i == 8 || i == 13 || i == 18 || i == 23;
    const char c = value[i];
    if ((dash && c != '-') || (!dash &&
        !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
          (c >= 'A' && c <= 'F')))) return false;
  }
  return true;
}

bool number(const cJSON *item, unsigned limit, unsigned &out) {
  if (!cJSON_IsNumber(item) || !std::isfinite(item->valuedouble) ||
      item->valuedouble < 0 || item->valuedouble > limit ||
      std::trunc(item->valuedouble) != item->valuedouble) return false;
  out = static_cast<unsigned>(item->valuedouble);
  return true;
}

std::string_view string_item(const cJSON *object, const char *key) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsString(item) && item->valuestring ?
      std::string_view(item->valuestring) : std::string_view{};
}

void append_hex8(std::string &out, std::uint32_t value) {
  static constexpr char hex[] = "0123456789abcdef";
  for (int shift = 28; shift >= 0; shift -= 4)
    out.push_back(hex[(value >> shift) & 15]);
}

std::string synthetic_uuid(std::string_view product, std::string_view role) {
  std::string input;
  input.reserve(kfc_namespace.size() + role.size() + product.size() + 2);
  input.append(kfc_namespace);
  input.push_back(':');
  input.append(role);
  input.push_back(':');
  input.append(product);
  std::string hex;
  hex.reserve(32);
  for (std::uint32_t seed : {0x811c9dc5u, 0x9e3779b9u,
                             0x85ebca6bu, 0xc2b2ae35u}) {
    std::uint32_t state = seed;
    for (unsigned char c : input) {
      state ^= c;
      state *= 16777619u;
    }
    append_hex8(hex, state);
  }
  std::string uuid;
  uuid.reserve(36);
  uuid.append(hex, 0, 8);
  uuid.push_back('-');
  uuid.append(hex, 8, 4);
  uuid.append("-5");
  uuid.append(hex, 13, 3);
  uuid.append("-8");
  uuid.append(hex, 17, 3);
  uuid.push_back('-');
  uuid.append(hex, 20, 12);
  return uuid;
}

bool active_ota_bundle(std::span<const std::uint8_t> bytes) {
  const auto candidate = store_hbc_identity::inspect(bytes.data(), bytes.size());
  if (candidate.variant != store_hbc_identity::Variant::ota_13_4_1)
    return false;
  self_update_sha256 hash{};
  std::uint8_t digest[32]{};
  self_update_sha256_start(&hash);
  self_update_sha256_add(&hash, candidate.payload, candidate.size);
  self_update_sha256_finish(&hash, digest);
  const bool verified = store_hbc_identity::confirm(candidate, digest);
  kfc_handoff_scrub(digest, sizeof(digest));
  kfc_handoff_scrub(&hash, sizeof(hash));
  return verified;
}

} // namespace

StoreInstallBridge::~StoreInstallBridge() { disarm(); }

std::string StoreInstallBridge::detail_view_id(std::string_view synthetic_id) {
  if (!valid_product(synthetic_id)) return {};
  std::string suffix(synthetic_id.substr(20));
  for (char &c : suffix)
    if (c >= 'A' && c <= 'F') c += 'a' - 'A';
  std::string id;
  id.reserve(36);
  id.append(suffix, 0, 8);
  id.push_back('-');
  id.append(suffix, 8, 4);
  id.append("-8");
  id.append(suffix, 12, 3);
  id.append("-8");
  id.append(suffix, 15, 1);
  id.append("00-4b4643444554");
  return id;
}

std::string StoreInstallBridge::confirmation_view_id(
    std::string_view synthetic_id) {
  std::string detail = detail_view_id(synthetic_id);
  if (detail.empty()) return {};
  detail.resize(24);
  detail.append("4b4643494e53");
  return detail;
}

std::string StoreInstallBridge::install_component_id(
    std::string_view synthetic_id) {
  if (!valid_product(synthetic_id)) return {};
  return synthetic_uuid(synthetic_id, "install-cta-component") +
         "-001-en-GB";
}

bool StoreInstallBridge::parse_native_projection(
    const StoreResidentReply &reply, std::vector<std::string> &ids) {
  ids.clear();
  if (reply.result != StoreResidentResult::ready ||
      reply.projection.empty() || reply.projection.size() > 2 * 1024 * 1024 ||
      reply.product_count < 1 || reply.product_count > 1000 ||
      !valid_uuid(reply.category_id)) return false;
  onion_cjson::Root root(reply.projection);
  if (!root || !cJSON_IsObject(root.get())) return false;
  const cJSON *category = cJSON_GetObjectItemCaseSensitive(root.get(),
                                                           "categoryResponse");
  const cJSON *pages = cJSON_GetObjectItemCaseSensitive(root.get(),
                                                        "categoryPages");
  if (!cJSON_IsObject(category) || !cJSON_IsArray(pages) ||
      cJSON_GetArraySize(pages) < 1 || cJSON_GetArraySize(pages) > 50 ||
      string_item(category, "categoryId") != reply.category_id) return false;
  unsigned total = 0;
  if (!number(cJSON_GetObjectItemCaseSensitive(category, "totalNumProducts"),
              1000, total) || total != reply.product_count) return false;
  std::vector<std::string> positions(total);
  std::set<std::string> distinct;
  for (const cJSON *page = pages->child; page; page = page->next) {
    if (!cJSON_IsObject(page) ||
        string_item(page, "categoryId") != reply.category_id) return false;
    unsigned page_total = 0, offset = 0, count = 0;
    const cJSON *products = cJSON_GetObjectItemCaseSensitive(page, "products");
    if (!number(cJSON_GetObjectItemCaseSensitive(page, "totalNumProducts"),
                1000, page_total) || page_total != total ||
        !number(cJSON_GetObjectItemCaseSensitive(page, "offset"),
                total, offset) ||
        !number(cJSON_GetObjectItemCaseSensitive(page, "numProducts"),
                total, count) || !cJSON_IsArray(products) ||
        cJSON_GetArraySize(products) != static_cast<int>(count) ||
        offset + count > total) return false;
    unsigned position = offset;
    for (const cJSON *product = products->child; product;
         product = product->next, ++position) {
      if (!cJSON_IsObject(product)) return false;
      const std::string_view id = string_item(product, "id");
      if (!valid_product(id) || !positions[position].empty() ||
          !distinct.insert(std::string(id)).second) return false;
      positions[position] = id;
    }
  }
  for (const std::string &id : positions)
    if (id.empty()) return false;
  const cJSON *first_products = cJSON_GetObjectItemCaseSensitive(category,
                                                                 "products");
  unsigned first_offset = 0, first_count = 0;
  if (!number(cJSON_GetObjectItemCaseSensitive(category, "offset"),
              total, first_offset) ||
      !number(cJSON_GetObjectItemCaseSensitive(category, "numProducts"),
              total, first_count) || !cJSON_IsArray(first_products) ||
      cJSON_GetArraySize(first_products) != static_cast<int>(first_count) ||
      first_offset + first_count > total) return false;
  unsigned position = first_offset;
  for (const cJSON *product = first_products->child; product;
       product = product->next, ++position)
    if (string_item(product, "id") != positions[position]) return false;
  ids = std::move(positions);
  return true;
}

StoreBridgeArmResult StoreInstallBridge::arm(StoreResidentIo &io,
    std::span<char, action_slot_bytes> writable_action_slot,
    std::string_view executor_name,
    std::span<const std::uint8_t> active_run_script_bytes) {
  disarm();
  const bool epoch_available =
      epoch_ != std::numeric_limits<std::uint64_t>::max();
  if (epoch_available) ++epoch_;
  std::array<std::uint8_t, 32> parsed{};
  const bool valid_slot = writable_action_slot.back() == '\0' &&
      kfc_handoff_read_action_key_slot(
          writable_action_slot.data(), parsed.data()) != 0;
  kfc_handoff_scrub(writable_action_slot.data(), writable_action_slot.size());
  if (!epoch_available || !valid_slot) {
    kfc_handoff_scrub(parsed.data(), parsed.size());
    return StoreBridgeArmResult::invalid_slot;
  }
  action_key_ = parsed;
  kfc_handoff_scrub(parsed.data(), parsed.size());
  if (!is_store_executor(executor_name)) {
    disarm();
    return StoreBridgeArmResult::invalid_executor;
  }
  if (!active_ota_bundle(active_run_script_bytes)) {
    disarm();
    return StoreBridgeArmResult::unverified_bundle;
  }
  const StoreResidentStatus status = fetch_store_resident_status(io);
  if (status.result != StoreResidentResult::ready) {
    disarm();
    return StoreBridgeArmResult::helper_unavailable;
  }
  if (!status.ready || !status.install_enabled) {
    disarm();
    return StoreBridgeArmResult::helper_disabled;
  }
  const StoreResidentReply projection = fetch_store_authenticated_projection(io);
  std::vector<std::string> ids;
  if (!parse_native_projection(projection, ids)) {
    disarm();
    return StoreBridgeArmResult::unsafe_projection;
  }
  product_ids_ = std::move(ids);
  executor_name_ = executor_name;
  projection_at_ = std::chrono::steady_clock::now();
  last_press_sequence_ = 0;
  pending_ = false;
  armed_ = true;
  return StoreBridgeArmResult::ready;
}

StoreBridgeArmResult StoreInstallBridge::arm_from_native_device_key(
    StoreResidentIo &io, std::span<const std::uint8_t, 32> action_key,
    std::string_view executor_name,
    const StoreDeviceEnableEvidence &evidence) {
  disarm();
  const bool epoch_available =
      epoch_ != std::numeric_limits<std::uint64_t>::max();
  if (epoch_available) ++epoch_;
  std::uint8_t key_any = 0;
  for (std::uint8_t byte : action_key) key_any |= byte;
  if (!epoch_available || !key_any)
    return StoreBridgeArmResult::invalid_slot;
  if (!is_store_executor(executor_name))
    return StoreBridgeArmResult::invalid_executor;
  if (!valid_store_device_enable_evidence(evidence))
    return StoreBridgeArmResult::unverified_native_context;
  const StoreResidentStatus status = fetch_store_resident_status(io);
  if (status.result != StoreResidentResult::ready)
    return StoreBridgeArmResult::helper_unavailable;
  if (!status.ready || !status.install_enabled)
    return StoreBridgeArmResult::helper_disabled;
  const StoreResidentReply projection = fetch_store_authenticated_projection(io);
  std::vector<std::string> ids;
  if (!parse_native_projection(projection, ids))
    return StoreBridgeArmResult::unsafe_projection;
  std::memcpy(action_key_.data(), action_key.data(), action_key_.size());
  product_ids_ = std::move(ids);
  executor_name_ = executor_name;
  projection_at_ = std::chrono::steady_clock::now();
  last_press_sequence_ = 0;
  pending_ = false;
  armed_ = true;
  return StoreBridgeArmResult::ready;
}

bool StoreInstallBridge::matches_press(const StoreInstallPress &press,
                                      bool allow_pending) const {
  if (!armed_ || (!allow_pending && pending_) ||
      press.source != StorePressSource::pinned_store_content_on_action ||
      press.executor_name != executor_name_ ||
      press.bridge_epoch != epoch_ ||
      !press.native_press_sequence ||
      press.native_press_sequence <= last_press_sequence_ ||
      press.model_type != "BUTTON_OR_TEXT" ||
      press.layout_type != "BUTTON" ||
      press.action_count != 1 || press.action_type != "NAVIGATE" ||
      press.action_target_type != "EMS_VIEW" ||
      !valid_product(press.synthetic_product_id)) return false;
  const auto now = std::chrono::steady_clock::now();
  if (press.observed_at > now || now - press.observed_at > max_press_age ||
      projection_at_ > now || now - projection_at_ > max_projection_age)
    return false;
  const auto found = std::find(product_ids_.begin(), product_ids_.end(),
                               press.synthetic_product_id);
  return found != product_ids_.end() &&
         press.active_view_id == detail_view_id(press.synthetic_product_id) &&
         press.component_id == install_component_id(press.synthetic_product_id) &&
         press.action_target == confirmation_view_id(press.synthetic_product_id);
}

bool StoreInstallBridge::press_message_capability(
    std::array<char, 33> &out) const {
  out.fill('\0');
  if (!armed_) return false;
  static constexpr char domain[] = "KFC-STORE-PRESS-CHANNEL-V1";
  self_update_sha256 hash{};
  std::uint8_t digest[32]{};
  std::uint8_t generation[8]{};
  for (unsigned i = 0; i < 8; ++i)
    generation[i] = static_cast<std::uint8_t>(epoch_ >> (i * 8));
  self_update_sha256_start(&hash);
  self_update_sha256_add(&hash, domain, sizeof(domain) - 1);
  self_update_sha256_add(&hash, action_key_.data(), action_key_.size());
  self_update_sha256_add(&hash, generation, sizeof(generation));
  self_update_sha256_add(&hash, executor_name_.data(), executor_name_.size());
  self_update_sha256_finish(&hash, digest);
  static constexpr char hex[] = "0123456789abcdef";
  for (unsigned i = 0; i < 16; ++i) {
    out[i * 2] = hex[digest[i] >> 4];
    out[i * 2 + 1] = hex[digest[i] & 15];
  }
  kfc_handoff_scrub(&hash, sizeof(hash));
  kfc_handoff_scrub(digest, sizeof(digest));
  kfc_handoff_scrub(generation, sizeof(generation));
  return true;
}

bool StoreInstallBridge::observer_arm_material(
    std::array<char, 33> &capability,
    std::vector<std::string> &product_ids) const {
  capability.fill('\0');
  product_ids.clear();
  if (!armed_ || product_ids_.empty() || product_ids_.size() > 1000 ||
      !press_message_capability(capability)) return false;
  product_ids = product_ids_;
  return true;
}

StoreInstallOutcome StoreInstallBridge::request_from_native_press(
    StoreResidentIo &io, const StoreInstallPress &press) {
  if (!matches_press(press)) return StoreInstallOutcome::unauthorized_action;
  last_press_sequence_ = press.native_press_sequence;
  const StoreInstallOutcome outcome =
      request_store_install_from_verified_action(io, {true, true},
          press.synthetic_product_id, action_key_.data());
  if (outcome == StoreInstallOutcome::accepted ||
      outcome == StoreInstallOutcome::busy ||
      outcome == StoreInstallOutcome::uncertain) pending_ = true;
  if (outcome == StoreInstallOutcome::helper_unavailable ||
      outcome == StoreInstallOutcome::helper_disabled ||
      outcome == StoreInstallOutcome::io_error ||
      outcome == StoreInstallOutcome::invalid_frame ||
      outcome == StoreInstallOutcome::helper_refused) disarm();
  return outcome;
}

bool StoreInstallBridge::admit_verified_press(const StoreInstallPress &press) {
  // At most one active job and 64 waiting intents can be authorized by the
  // session. Each requires its own fresh marker and native Cross evidence.
  if (admitted_.size() >= 65 || !matches_press(press, true)) return false;
  last_press_sequence_ = press.native_press_sequence;
  admitted_.push_back({std::string(press.synthetic_product_id),
                       press.native_press_sequence});
  return true;
}

bool StoreInstallBridge::refresh_authenticated_projection(
    StoreResidentIo &io) {
  if (!armed_) return false;
  const StoreResidentReply projection = fetch_store_authenticated_projection(io);
  std::vector<std::string> ids;
  if (!parse_native_projection(projection, ids)) return false;
  product_ids_ = std::move(ids);
  projection_at_ = std::chrono::steady_clock::now();
  return true;
}

void StoreInstallBridge::forget_admitted(std::uint64_t sequence) {
  const auto found = std::find_if(admitted_.begin(), admitted_.end(),
      [sequence](const AdmittedPress &item) {
        return item.sequence == sequence;
      });
  if (found != admitted_.end()) admitted_.erase(found);
}

StoreInstallOutcome StoreInstallBridge::request_admitted_install(
    StoreResidentIo &io, const StoreVerifiedInstallIntent &intent,
    StorePressNativeCorroborator &native,
    StoreInstallDiagnostic *diagnostic) {
  if (diagnostic) *diagnostic = {};
  if (!armed_ || pending_ || intent.bridge_epoch != epoch_ ||
      !valid_product(intent.product_id))
    return StoreInstallOutcome::unauthorized_action;
  const auto found = std::find_if(admitted_.begin(), admitted_.end(),
      [&intent](const AdmittedPress &item) {
        return item.sequence == intent.sequence &&
               item.product_id == intent.product_id;
      });
  if (found == admitted_.end() ||
      !native.revalidate_queued_intent(intent.product_id, intent.title,
                                       intent.user_id) ||
      !refresh_authenticated_projection(io) ||
      std::find(product_ids_.begin(), product_ids_.end(),
                intent.product_id) == product_ids_.end())
    return StoreInstallOutcome::unauthorized_action;
  admitted_.erase(found); // a failed/uncertain submission is never retried
  const StoreInstallOutcome outcome =
      request_store_install_from_verified_action(io, {true, true},
          intent.product_id, action_key_.data(), diagnostic);
  if (outcome == StoreInstallOutcome::accepted ||
      outcome == StoreInstallOutcome::busy ||
      outcome == StoreInstallOutcome::uncertain) pending_ = true;
  if (outcome == StoreInstallOutcome::helper_unavailable ||
      outcome == StoreInstallOutcome::helper_disabled ||
      outcome == StoreInstallOutcome::io_error ||
      outcome == StoreInstallOutcome::invalid_frame ||
      outcome == StoreInstallOutcome::helper_refused) disarm();
  return outcome;
}

void StoreInstallBridge::release_after_native_reconciliation() {
  pending_ = false;
}

void StoreInstallBridge::disarm() {
  kfc_handoff_scrub(action_key_.data(), action_key_.size());
  executor_name_.clear();
  product_ids_.clear();
  projection_at_ = {};
  last_press_sequence_ = 0;
  pending_ = false;
  armed_ = false;
  admitted_.clear();
}

} // namespace homebrew_tab
