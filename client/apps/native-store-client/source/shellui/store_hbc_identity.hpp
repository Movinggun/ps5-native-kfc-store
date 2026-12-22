#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// Read-only identification of the two captured NPXS40047 Hermes bundles.
// This accepts either a plain HBC or an already-decrypted RNPSHEDR buffer.
// A header match is only a candidate; exact identity requires SHA-256 below.
namespace store_hbc_identity {

enum class Variant { unknown, system_13_0, ota_13_4_1 };

struct Candidate {
  Variant variant = Variant::unknown;
  const unsigned char *payload = nullptr;
  std::size_t size = 0;
};

inline std::uint32_t le32(const unsigned char *p) {
  return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
         (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

inline Candidate inspect(const void *buffer, std::size_t size) {
  Candidate out;
  if (!buffer || size < 36 || size > 16 * 1024 * 1024) return out;
  const auto *p = static_cast<const unsigned char *>(buffer);
  if (size >= 0x28 && std::memcmp(p, "RNPSHEDR", 8) == 0) {
    const std::size_t offset = le32(p + 0x1c);
    const std::size_t plain_size = le32(p + 0x24);
    if (offset < 0x28 || offset > size || plain_size < 36 ||
        plain_size > size - offset) return out;
    p += offset;
    size = plain_size;
  }
  static constexpr unsigned char magic[8] = {
      0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f};
  if (std::memcmp(p, magic, sizeof(magic)) != 0 || le32(p + 8) != 89 ||
      le32(p + 32) != size) return out;

  static constexpr unsigned char system_source_hash[20] = {
      0x41, 0xf6, 0x21, 0x02, 0x36, 0xb5, 0x3f, 0x86, 0x39, 0x73,
      0x8c, 0x9e, 0x2b, 0x77, 0x78, 0xfe, 0x4f, 0x95, 0xe9, 0xe8};
  static constexpr unsigned char ota_source_hash[20] = {
      0x93, 0xfe, 0x21, 0x3a, 0xb5, 0x02, 0xe5, 0x9e, 0x7a, 0xb3,
      0x17, 0xbc, 0x0c, 0x7f, 0x44, 0x1b, 0xc4, 0x60, 0xe6, 0xf9};
  if (size == 3088812 &&
      std::memcmp(p + 12, system_source_hash, 20) == 0)
    out.variant = Variant::system_13_0;
  else if (size == 2775896 &&
           std::memcmp(p + 12, ota_source_hash, 20) == 0)
    out.variant = Variant::ota_13_4_1;
  if (out.variant != Variant::unknown) {
    out.payload = p;
    out.size = size;
  }
  return out;
}

// Call only after hashing exactly candidate.payload[0..size) with SHA-256.
inline bool confirm(const Candidate &candidate, const unsigned char digest[32]) {
  if (!digest || !candidate.payload || !candidate.size) return false;
  static constexpr unsigned char system_digest[32] = {
      0xd9, 0xc2, 0x60, 0xcb, 0xab, 0xb9, 0xf2, 0x20, 0xb8, 0x1f, 0x33,
      0xb2, 0xb7, 0xdf, 0x81, 0x1c, 0x3e, 0xc8, 0x37, 0x4c, 0x48, 0x45,
      0x92, 0x5d, 0x6a, 0x36, 0x2e, 0xb7, 0xd1, 0xf6, 0xe7, 0x74};
  static constexpr unsigned char ota_digest[32] = {
      0x88, 0xde, 0xdc, 0xf2, 0x3c, 0x9a, 0xd6, 0x01, 0xa6, 0x5b, 0xa4,
      0xe7, 0xaa, 0xbc, 0xee, 0x8b, 0x10, 0xad, 0x5c, 0x1a, 0xbe, 0xf0,
      0x75, 0x1d, 0xba, 0x48, 0x26, 0x1e, 0x53, 0x4f, 0x31, 0xfb};
  if (candidate.variant == Variant::system_13_0)
    return std::memcmp(digest, system_digest, 32) == 0;
  if (candidate.variant == Variant::ota_13_4_1)
    return std::memcmp(digest, ota_digest, 32) == 0;
  return false;
}

} // namespace store_hbc_identity
