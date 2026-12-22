// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string_view>

namespace homebrew_tab {

// Diagnostic-only RunScript name capture. The hook never performs file I/O;
// its worker copies this bounded snapshot and publishes the report.
class ExecutorNameProbe {
public:
  static constexpr std::size_t kMaxNames = 64;
  static constexpr std::size_t kMaxDisplayBytes = 80;

  struct Entry {
    std::array<char, kMaxDisplayBytes + 1> display{};
    std::uint64_t hash = 0;
    std::size_t byte_count = 0;
  };

  struct Snapshot {
    std::array<Entry, kMaxNames> entries{};
    std::size_t count = 0;
    std::uint32_t revision = 0;
  };

  bool record(std::string_view name) {
    if (name.empty()) return false;
    const std::uint64_t hash = hash_name(name);
    std::lock_guard<std::mutex> lock(mutex_);
    for (std::size_t i = 0; i < count_; ++i) {
      if (entries_[i].hash == hash && entries_[i].byte_count == name.size())
        return false;
    }
    if (count_ == kMaxNames) return false;

    Entry &entry = entries_[count_++];
    entry.hash = hash;
    entry.byte_count = name.size();
    const std::size_t shown = name.size() < kMaxDisplayBytes
                                  ? name.size() : kMaxDisplayBytes;
    for (std::size_t i = 0; i < shown; ++i) {
      const unsigned char c = static_cast<unsigned char>(name[i]);
      entry.display[i] = c >= 32 && c <= 126 ? static_cast<char>(c) : '?';
    }
    if (name.size() > kMaxDisplayBytes) {
      entry.display[kMaxDisplayBytes - 3] = '.';
      entry.display[kMaxDisplayBytes - 2] = '.';
      entry.display[kMaxDisplayBytes - 1] = '.';
    }
    entry.display[shown] = '\0';
    revision_.store(static_cast<std::uint32_t>(count_),
                    std::memory_order_release);
    return true;
  }

  std::uint32_t revision() const {
    return revision_.load(std::memory_order_acquire);
  }

  Snapshot snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    Snapshot result;
    result.entries = entries_;
    result.count = count_;
    result.revision = static_cast<std::uint32_t>(count_);
    return result;
  }

private:
  static std::uint64_t hash_name(std::string_view name) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char c : name) {
      hash ^= c;
      hash *= 1099511628211ull;
    }
    return hash;
  }

  mutable std::mutex mutex_;
  std::array<Entry, kMaxNames> entries_{};
  std::size_t count_ = 0;
  std::atomic<std::uint32_t> revision_{0};
};

} // namespace homebrew_tab
