#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>

namespace homebrew_tab {

// mono_field_get_value copies the entire value type into the caller's buffer.
// The optional raw-field probe may only target a verified, bounded enum.
constexpr bool probe_enum_fits_raw64(int mono_type_code, bool is_enum,
                                     int value_size) {
  return mono_type_code == 0x11 && is_enum &&
         (value_size == 1 || value_size == 2 || value_size == 4 ||
          value_size == 8);
}

// A diagnostic trace of query metadata. The query path only writes fixed POD
// slots; report formatting and file I/O belong to the background worker.
class QueryProbe {
public:
  static constexpr uint32_t kMaxSamples = 64;
  enum class Kind : uint8_t { Home = 'H', Library = 'L', MediaHub = 'M', Query = 'Q' };
  struct Query {
    int32_t content_limit = 0;
    int32_t sql_chars = -1;
    uint64_t space_raw = 0;
    uint64_t switcher_raw = 0;
    uint8_t fields = 0; // bit 0: space, bit 1: experience switcher
  };

  QueryProbe() {
    for (auto &ready : ready_) ready.store(0, std::memory_order_relaxed);
  }

  void start(Kind kind, uint64_t now_ms, uint64_t window_ms) {
    if (!now_ms || !window_ms || kind == Kind::Query) return;
    uint64_t zero = 0;
    (void)origin_.compare_exchange_strong(zero, now_ms,
                                          std::memory_order_acq_rel);
    const uint64_t proposed = now_ms + window_ms;
    uint64_t end = deadline_.load(std::memory_order_relaxed);
    while (end < proposed &&
           !deadline_.compare_exchange_weak(end, proposed,
                                            std::memory_order_release,
                                            std::memory_order_relaxed)) {}
    last_query_signature_.store(0, std::memory_order_relaxed);
    append({now_ms, kind, {}});
  }

  bool active(uint64_t now_ms) const {
    return now_ms && now_ms <= deadline_.load(std::memory_order_acquire) &&
           next_.load(std::memory_order_relaxed) < kMaxSamples;
  }

  bool armed() const {
    return deadline_.load(std::memory_order_acquire) != 0 &&
           next_.load(std::memory_order_relaxed) < kMaxSamples;
  }

  void stop() { deadline_.store(0, std::memory_order_release); }

  void query(uint64_t now_ms, const Query &query) {
    if (!active(now_ms)) return;
    const uint64_t signature = query_signature(query);
    const uint64_t previous = last_query_signature_.load(std::memory_order_relaxed);
    const uint64_t previous_ms = last_query_ms_.load(std::memory_order_relaxed);
    if (signature == previous && now_ms >= previous_ms &&
        now_ms - previous_ms < 2000)
      return;
    last_query_signature_.store(signature, std::memory_order_relaxed);
    last_query_ms_.store(now_ms, std::memory_order_relaxed);
    append({now_ms, Kind::Query, query});
  }

  uint32_t count() const {
    return std::min(next_.load(std::memory_order_acquire), kMaxSamples);
  }

  bool finished(uint64_t now_ms) const {
    const uint64_t end = deadline_.load(std::memory_order_acquire);
    return end && (now_ms >= end || count() >= kMaxSamples);
  }

  std::string report(uint64_t now_ms, int pid, uint64_t generation,
                     int space_type_code, int switcher_type_code,
                     bool has_sql_length) const {
    char line[256];
    const uint64_t origin = origin_.load(std::memory_order_acquire);
    const uint32_t total = count();
    const int n = std::snprintf(
        line, sizeof(line),
        "HBTQP1 pid=%d gen=%llu entries=%u final=%d space_type=%d switch_type=%d sql_chars=%d\n",
        pid, static_cast<unsigned long long>(generation), total,
        finished(now_ms) ? 1 : 0, space_type_code, switcher_type_code,
        has_sql_length ? 1 : 0);
    std::string out;
    if (n > 0 && n < static_cast<int>(sizeof(line)))
      out.append(line, static_cast<size_t>(n));
    for (uint32_t i = 0; i < total; ++i) {
      if (!ready_[i].load(std::memory_order_acquire)) continue;
      const Sample &sample = samples_[i];
      const unsigned long long delta = static_cast<unsigned long long>(
          sample.at_ms >= origin ? sample.at_ms - origin : 0);
      if (sample.kind == Kind::Query) {
        const Query &q = sample.query;
        const int size = std::snprintf(
            line, sizeof(line),
            "Q +%llu limit=%d space=%016llx switch=%016llx chars=%d fields=%u\n",
            delta, q.content_limit,
            static_cast<unsigned long long>(q.space_raw),
            static_cast<unsigned long long>(q.switcher_raw), q.sql_chars,
            static_cast<unsigned>(q.fields));
        if (size > 0 && size < static_cast<int>(sizeof(line)))
          out.append(line, static_cast<size_t>(size));
      } else {
        const int size = std::snprintf(line, sizeof(line), "%c +%llu\n",
                                       static_cast<char>(sample.kind), delta);
        if (size > 0 && size < static_cast<int>(sizeof(line)))
          out.append(line, static_cast<size_t>(size));
      }
    }
    return out;
  }

private:
  struct Sample {
    uint64_t at_ms;
    Kind kind;
    Query query;
  };
  static uint64_t query_signature(const Query &q) {
    uint64_t value = 1469598103934665603ULL;
    const uint64_t fields[] = {
        static_cast<uint32_t>(q.content_limit),
        static_cast<uint32_t>(q.sql_chars), q.space_raw, q.switcher_raw,
        q.fields};
    for (uint64_t field : fields) {
      value ^= field;
      value *= 1099511628211ULL;
    }
    return value;
  }
  void append(const Sample &sample) {
    const uint32_t at = next_.fetch_add(1, std::memory_order_acq_rel);
    if (at >= kMaxSamples) return;
    samples_[at] = sample;
    ready_[at].store(1, std::memory_order_release);
  }

  std::array<Sample, kMaxSamples> samples_{};
  std::array<std::atomic<uint8_t>, kMaxSamples> ready_{};
  std::atomic<uint32_t> next_{0};
  std::atomic<uint64_t> origin_{0};
  std::atomic<uint64_t> deadline_{0};
  std::atomic<uint64_t> last_query_signature_{0};
  std::atomic<uint64_t> last_query_ms_{0};
};

} // namespace homebrew_tab
