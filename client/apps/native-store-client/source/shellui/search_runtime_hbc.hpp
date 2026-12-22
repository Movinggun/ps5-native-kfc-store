#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace homebrew_tab {

struct SearchRuntimeHbc {
  const unsigned char *data = nullptr;
  std::size_t size = 0;
  const unsigned char *source_hash = nullptr; // 20 bytes within data
};

inline std::uint32_t search_hbc_le32(const unsigned char *p) {
  return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
         (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

// Inspect only a pinned Mono System.Byte[] from the exact Search RunScript
// invocation. An encrypted on-disk RNPSHEDR container returns empty. The
// caller computes SHA-256 over [data, data + size] before releasing its pin.
inline SearchRuntimeHbc inspect_search_runtime_hbc(const void *buffer,
                                                    std::size_t size) {
  SearchRuntimeHbc out;
  if (!buffer || size < 36 || size > 16 * 1024 * 1024) return out;
  const auto *p = static_cast<const unsigned char *>(buffer);
  if (size >= 0x28 && std::memcmp(p, "RNPSHEDR", 8) == 0) {
    const std::size_t offset = search_hbc_le32(p + 0x1c);
    const std::size_t plain_size = search_hbc_le32(p + 0x24);
    if (offset < 0x28 || offset > size || plain_size < 36 ||
        plain_size > size - offset) return out;
    p += offset;
    size = plain_size;
  }
  static constexpr unsigned char magic[8] = {
      0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f};
  if (std::memcmp(p, magic, sizeof(magic)) != 0 ||
      search_hbc_le32(p + 8) != 89 || search_hbc_le32(p + 32) != size)
    return out;
  out.data = p;
  out.size = size;
  out.source_hash = p + 12;
  return out;
}

} // namespace homebrew_tab
