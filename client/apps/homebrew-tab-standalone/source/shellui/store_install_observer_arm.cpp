#include "store_install_observer_arm.hpp"

#include <algorithm>
#include <array>
#include <string_view>
#include <vector>

namespace homebrew_tab {
namespace {

bool synthetic_id(std::string_view id) {
  constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
  return id.size() == 36 && id.starts_with(prefix) &&
      std::all_of(id.begin() + prefix.size(), id.end(), [](char ch) {
        return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F');
      });
}

bool capability_hex(std::string_view value) {
  return value.size() == 32 &&
      std::all_of(value.begin(), value.end(), [](char ch) {
        return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
      });
}

std::string epoch_hex(std::uint64_t epoch) {
  static constexpr char digits[] = "0123456789abcdef";
  std::string result(16, '0');
  for (unsigned i = 0; i < 16; ++i)
    result[i] = digits[(epoch >> ((15 - i) * 4)) & 15];
  return result;
}

} // namespace

StoreInstallObserverArmScript make_store_install_observer_arm_script(
    const StoreInstallBridge &bridge, const StorePressMessageChannel &channel,
    StoreInstallForeground &foreground) {
  StoreInstallObserverArmScript result;
  const auto epoch = bridge.epoch();
  if (!epoch || bridge.pending_reconciliation() ||
      !channel.armed_for_epoch(epoch) || !foreground.is_current_store())
    return result;
  std::array<char, 33> capability{};
  std::vector<std::string> products;
  if (!bridge.observer_arm_material(capability, products) ||
      !capability_hex(std::string_view(capability.data(), 32)))
    return result;
  for (const auto &product : products)
    if (!synthetic_id(product)) return result;

  // All variable bytes are checked ASCII hex or a fixed synthetic-ID prefix.
  // No user text, URL, bearer, ticket, or package ID can enter this script.
  std::string js =
      "(function(){var o=globalThis.__kfcStoreInstallPressObserverV1;"
      "if(!o||!o.armShapeAndNativeConfirmation({"
      "shapeAndNativeConfirmationVerified:true,capability:'";
  js.append(capability.data(), 32);
  js += "',epochHex:'";
  js += epoch_hex(epoch);
  js += "',productIds:[";
  for (std::size_t i = 0; i < products.size(); ++i) {
    if (i) js += ',';
    js += '\'';
    js += products[i];
    js += '\'';
  }
  js += "]}))throw new Error('kfc-install-observer-arm');})();";
  std::string json = "{\"v\":1,\"epochHex\":\"" + epoch_hex(epoch) +
      "\",\"capability\":\"";
  json.append(capability.data(), 32);
  json += "\",\"productIds\":[";
  for (std::size_t i = 0; i < products.size(); ++i) {
    if (i) json += ',';
    json += '"';
    json += products[i];
    json += '"';
  }
  json += "]}";
  std::fill(capability.begin(), capability.end(), 0);
  if (js.size() > 65536 || json.size() > 65536 ||
      !foreground.is_current_store() ||
      bridge.epoch() != epoch || !channel.armed_for_epoch(epoch)) return result;
  result.bridge_epoch = epoch;
  result.js = std::move(js);
  result.json = std::move(json);
  return result;
}

} // namespace homebrew_tab
