#pragma once
#include <cstdint>
#include <mutex>
#include <string>

// Bounded queue; disk I/O is performed by the existing native worker only.
class StoreDiagnosticLog {
 public:
  bool accept(const std::uint16_t *text, int length) {
    static constexpr char prefix[] = "kfcdiag1|";
    if (!text || length < 11 || length > 3009) return false;
    for (int i = 0; i < 9; ++i) if (text[i] != prefix[i]) return false;
    if (text[9] != '{' || text[length - 1] != '}') return false;
    std::string line;
    for (int i = 9; i < length; ++i) {
      if (text[i] < 32 || text[i] > 126) return false;
      line.push_back(static_cast<char>(text[i]));
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (report_.size() + line.size() + 1 > 32768) return true;
    report_ += line + '\n';
    ++revision_;
    return true;
  }
  std::string snapshot(unsigned &revision) {
    std::lock_guard<std::mutex> lock(mutex_);
    revision = revision_;
    return report_;
  }
 private:
  std::mutex mutex_;
  std::string report_;
  unsigned revision_ = 0;
};
