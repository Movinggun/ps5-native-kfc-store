#include "store_visual_probe.hpp"

#include "../../../kfc-shop/native/self-updater/self_update_sha256.h"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <utility>
#include <sys/stat.h>
#include <unistd.h>

namespace homebrew_tab {
namespace {

// The broker opts in to this capacity when it requests the backend projection.
// Individual EvalScript appends stay at their existing 4 KiB/8 KiB bounds.
constexpr std::size_t kMaxSnapshot = 256 * 1024;
// Static Store modules already pass through the same EvalScript path at tens
// of kilobytes. Keep each catalog append bounded, while avoiding hundreds of
// synchronous calls on every Store route transition.
constexpr std::size_t kRawChunk = 4096;
constexpr std::size_t kMaxEvalStage = 8192;

void append_hex4(std::string &out, std::uint32_t value) {
  static constexpr char hex[] = "0123456789abcdef";
  out += "\\u";
  for (int shift = 12; shift >= 0; shift -= 4)
    out.push_back(hex[(value >> shift) & 15]);
}

// Encode one UTF-8 scalar as ASCII-only JavaScript string-literal content.
// Invalid UTF-8 is rejected before any Store script is exposed.
bool js_unit(std::string_view input, std::size_t offset,
             std::size_t &bytes, std::string &unit) {
  unit.clear();
  const unsigned char first = static_cast<unsigned char>(input[offset]);
  std::uint32_t codepoint = 0;
  if (first < 0x80) {
    bytes = 1;
    codepoint = first;
  } else if (first >= 0xc2 && first <= 0xdf) {
    bytes = 2;
    codepoint = first & 0x1f;
  } else if (first >= 0xe0 && first <= 0xef) {
    bytes = 3;
    codepoint = first & 0x0f;
  } else if (first >= 0xf0 && first <= 0xf4) {
    bytes = 4;
    codepoint = first & 0x07;
  } else {
    return false;
  }
  if (offset + bytes > input.size()) return false;
  for (std::size_t i = 1; i < bytes; ++i) {
    const unsigned char next = static_cast<unsigned char>(input[offset + i]);
    if ((next & 0xc0) != 0x80) return false;
    codepoint = (codepoint << 6) | (next & 0x3f);
  }
  if ((bytes == 2 && codepoint < 0x80) ||
      (bytes == 3 && codepoint < 0x800) ||
      (bytes == 4 && codepoint < 0x10000) ||
      (codepoint >= 0xd800 && codepoint <= 0xdfff) ||
      codepoint > 0x10ffff)
    return false;
  if (codepoint == '"' || codepoint == '\\') {
    unit.push_back('\\');
    unit.push_back(static_cast<char>(codepoint));
  } else if (codepoint < 0x20 || codepoint == 0x7f || codepoint >= 0x80) {
    if (codepoint <= 0xffff) {
      append_hex4(unit, codepoint);
    } else {
      const std::uint32_t reduced = codepoint - 0x10000;
      append_hex4(unit, 0xd800 + (reduced >> 10));
      append_hex4(unit, 0xdc00 + (reduced & 0x3ff));
    }
  } else {
    unit.push_back(static_cast<char>(codepoint));
  }
  return true;
}

bool forbidden_field(std::string_view body) {
  // A hash-pinned file is the primary gate. These field checks make a build
  // mistake fail closed if the full native projection is pinned accidentally.
  static constexpr const char *keys[] = {
      "\"packageSelections\"", "\"packageId\"", "\"downloadUrl\"",
      "\"ticket\"", "\"bearer\"", "\"token\"", "\"Authorization\""};
  for (const char *key : keys)
    if (body.find(key) != std::string::npos) return true;
  return false;
}

} // namespace

const char *store_visual_load_name(StoreVisualLoad result) {
  switch (result) {
    case StoreVisualLoad::ready: return "ready";
    case StoreVisualLoad::directory_unavailable: return "directory_unavailable";
    case StoreVisualLoad::file_unavailable: return "file_unavailable";
    case StoreVisualLoad::invalid_file: return "invalid_file";
    case StoreVisualLoad::hash_mismatch: return "hash_mismatch";
    case StoreVisualLoad::unsafe_shape: return "unsafe_shape";
    case StoreVisualLoad::resident_unavailable: return "resident_unavailable";
  }
  return "unknown";
}

StoreVisualLoad load_store_visual_snapshot(const char *directory,
                                           const char *path,
                                           const char *expected_sha256,
                                           std::vector<std::string> &stage_scripts,
                                           std::string &install_script,
                                           std::size_t &snapshot_bytes) {
  stage_scripts.clear();
  install_script.clear();
  snapshot_bytes = 0;
  if (!directory || !path || !expected_sha256) return StoreVisualLoad::invalid_file;
  struct stat dir{};
#if defined(_WIN32)
  // The host fixture test runs on Windows; the PS5 path below refuses links.
  if (stat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode))
    return StoreVisualLoad::directory_unavailable;
  const int fd = open(path, O_RDONLY);
#else
  if (lstat(directory, &dir) != 0 || !S_ISDIR(dir.st_mode))
    return StoreVisualLoad::directory_unavailable;
  const int fd = open(path, O_RDONLY | O_NOFOLLOW);
#endif
  if (fd < 0) return StoreVisualLoad::file_unavailable;
  struct stat info{};
  const bool valid = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                     info.st_size > 0 &&
                     static_cast<std::uint64_t>(info.st_size) <= kMaxSnapshot;
  if (!valid) {
    (void)close(fd);
    return StoreVisualLoad::invalid_file;
  }
  std::string body(static_cast<std::size_t>(info.st_size), '\0');
  std::size_t used = 0;
  while (used < body.size()) {
    const ssize_t got = read(fd, body.data() + used, body.size() - used);
    if (got <= 0) {
      (void)close(fd);
      return StoreVisualLoad::invalid_file;
    }
    used += static_cast<std::size_t>(got);
  }
  (void)close(fd);
  self_update_sha256 state{};
  unsigned char digest[32]{};
  self_update_sha256_start(&state);
  self_update_sha256_add(&state, body.data(), body.size());
  self_update_sha256_finish(&state, digest);
  if (!self_update_sha256_matches(digest, expected_sha256))
    return StoreVisualLoad::hash_mismatch;
  return prepare_store_visual_json(body, stage_scripts, install_script,
                                   snapshot_bytes);
}

StoreVisualLoad prepare_store_visual_json(
    std::string_view body, std::vector<std::string> &stage_scripts,
    std::string &install_script, std::size_t &snapshot_bytes) {
  stage_scripts.clear();
  install_script.clear();
  snapshot_bytes = 0;
  if (body.empty() || body.size() > kMaxSnapshot ||
      body.front() != '{' || body.back() != '}' || forbidden_field(body) ||
      body.find("\"categoryPages\"") == std::string::npos ||
      body.find("\"categoryResponse\"") == std::string::npos ||
      body.find("\"view\"") == std::string::npos)
    return StoreVisualLoad::unsafe_shape;
  std::vector<std::string> stages;
  stages.emplace_back("globalThis.__kfcStoreVisualJsonV1='';");
  // A one-byte append isolates the += operation from payload length/encoding
  // when a Store-thread EvalScript stage fails. The next stage removes it.
  stages.emplace_back("globalThis.__kfcStoreVisualJsonV1+='x';");
  stages.emplace_back("globalThis.__kfcStoreVisualJsonV1='';");
  constexpr const char *prefix = "globalThis.__kfcStoreVisualJsonV1+=";
  const std::size_t stage_overhead = std::strlen(prefix) + 3;
  std::string encoded;
  std::size_t raw_bytes = 0;
  for (std::size_t offset = 0; offset < body.size();) {
    std::size_t next_bytes = 0;
    std::string unit;
    if (!js_unit(body, offset, next_bytes, unit))
      return StoreVisualLoad::unsafe_shape;
    if (!encoded.empty() &&
        (raw_bytes + next_bytes > kRawChunk ||
         stage_overhead + encoded.size() + unit.size() > kMaxEvalStage)) {
      stages.emplace_back(std::string(prefix) + '"' + encoded + "\";");
      encoded.clear();
      raw_bytes = 0;
    }
    if (stage_overhead + unit.size() > kMaxEvalStage)
      return StoreVisualLoad::unsafe_shape;
    encoded += unit;
    raw_bytes += next_bytes;
    offset += next_bytes;
  }
  if (!encoded.empty())
    stages.emplace_back(std::string(prefix) + '"' + encoded + "\";");
  // Rich catalog descriptions can exceed the original one-shelf transport.
  // Each individual EvalScript call remains bounded to 8192 ASCII bytes.
  if (stages.size() > 256) return StoreVisualLoad::unsafe_shape;
  install_script =
      "(function(){var a=globalThis.__kfcStoreFetchAdapterV1;"
      "if(!a)throw new Error('kfc-store-visual-adapter-missing');"
      "if(!a.install(JSON.parse(globalThis.__kfcStoreVisualJsonV1),"
#if defined(KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT) && KFC_NATIVE_STORE_LAYOUT_V2_TRANSPORT
      "{forceSyntheticEms:true,allowNativeLayoutV2:true}))"
#else
      "{forceSyntheticEms:true}))"
#endif
      "throw new Error('kfc-store-visual-install-failed');"
      "globalThis.__kfcStoreVisualFetchV1=globalThis.fetch;"
      "delete globalThis.__kfcStoreVisualJsonV1;})()";
  stage_scripts.swap(stages);
  snapshot_bytes = body.size();
  return StoreVisualLoad::ready;
}

} // namespace homebrew_tab
