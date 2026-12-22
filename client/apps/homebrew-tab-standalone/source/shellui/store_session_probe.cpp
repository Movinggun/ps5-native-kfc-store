#include "store_session_probe.hpp"

#include "ps5_transport.hpp"

#include <algorithm>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace homebrew_tab {
namespace {

bool slot_name(std::string_view name) {
  constexpr std::string_view prefix = "PPSA99550_";
  if (!name.starts_with(prefix) || name.size() <= prefix.size() ||
      name.size() > prefix.size() + 6) return false;
  return std::all_of(name.begin() + prefix.size(), name.end(), [](char c) {
    return c >= '0' && c <= '9';
  });
}

bool openable_regular(const std::string &path, unsigned max_size) {
  const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW);
  if (fd < 0) return false;
  struct stat info{};
  const bool okay = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                     info.st_size > 0 &&
                     static_cast<unsigned long long>(info.st_size) <= max_size;
  (void)close(fd);
  return okay;
}

} // namespace

StoreSessionProbeResult run_store_session_probe() {
  StoreSessionProbeResult result;
  kfc::store_broker::Ps5SessionFiles files;
  std::vector<std::string> names;
  if (!files.list_sandbox(names)) return result;
  result.sandbox_listed = true;
  std::string slot;
  for (const std::string &name : names) {
    if (!slot_name(name)) continue;
    ++result.kfc_slots;
    if (result.kfc_slots == 1) slot = name;
  }
  if (result.kfc_slots != 1) return result;
  const std::string base = "/mnt/sandbox/" + slot + "/download0/";
  result.config_openable = openable_regular(base + "kfc-shop-server.json", 1024);
  result.session_openable = openable_regular(base + "kfc-shop-session.json", 8192);
  if (!result.config_openable || !result.session_openable) return result;

  kfc::store_broker::Ps5HttpClient http;
  kfc::store_broker::Ps5JsonCodec json;
  kfc::store_broker::Ps5HelperClient helper;
  kfc::store_broker::HttpBackend backend(http, json);
  kfc::store_broker::LoopbackInstaller installer(helper);
  kfc::store_broker::Broker broker(backend, installer);
  result.authenticated = kfc::store_broker::discover_and_bind_session(
      broker, files, http, json);
  if (result.authenticated) {
    std::string store_safe_json;
    result.projection_valid = broker.refresh_store_projection(store_safe_json);
    if (result.projection_valid)
      result.store_safe_bytes = static_cast<unsigned>(store_safe_json.size());
    // The Store-safe subtree stays native until the Store executor path is
    // verified. Neither the mapping nor this JSON is written to the report.
  }
  broker.clear_session();
  return result;
}

} // namespace homebrew_tab
