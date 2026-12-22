#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>

namespace homebrew_tab {

// The JS observer lasts at most 19 seconds. Reserve another second before
// either native bridge cutoff so no late diagnostic reaches stock ConsoleLog.
constexpr bool shape_injection_window(uint64_t installed_ms,
                                      uint64_t library_ms,
                                      uint64_t now_ms) {
  if (!installed_ms || !now_ms || now_ms < installed_ms ||
      now_ms - installed_ms > 70000)
    return false; // absolute native cutoff: install + 90 seconds
  if (library_ms)
    return false; // The first Library prelude is the last diagnostic injection.
  return true;
}

// ConsoleLog calls this only for our short, fixed-format JS diagnostics.
// No allocation, locks, file I/O, title IDs, or SQL are permitted here.
class ShapeProbe {
public:
  static constexpr uint32_t kMaxEvents = 64;
  static constexpr uint32_t kEventsPerApp = kMaxEvents / 2;
  static constexpr int kMaxChars = 192;

  bool push(const uint16_t *chars, int length) {
    if (!chars || length < 8 || length > kMaxChars) return false;
    std::array<char, kMaxChars> line{};
    for (int i = 0; i < length; ++i) {
      const uint16_t c = chars[i];
      if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '|' || c == '=' || c == ':' || c == ',' || c == '.' ||
            c == '_' || c == '-'))
        return false;
      line[static_cast<size_t>(i)] = static_cast<char>(c);
    }
    const std::string_view text(line.data(), static_cast<size_t>(length));
    const int app = valid_message(text);
    if (app < 0) return false;
    if (next_[app].load(std::memory_order_relaxed) >= kEventsPerApp)
      return false;
    const uint32_t local = next_[app].fetch_add(1, std::memory_order_acq_rel);
    if (local >= kEventsPerApp) return false;
    Event &event = events_[static_cast<size_t>(app) * kEventsPerApp + local];
    for (int i = 0; i < length; ++i)
      event.text[static_cast<size_t>(i)] = line[static_cast<size_t>(i)];
    event.length = static_cast<uint16_t>(length);
    event.ready.store(true, std::memory_order_release);
    return true;
  }

  uint32_t count() const {
    return std::min(next_[0].load(std::memory_order_acquire), kEventsPerApp) +
           std::min(next_[1].load(std::memory_order_acquire), kEventsPerApp);
  }

  std::string report(bool final = false, bool bridge = true) const {
    std::string out = "HBTSP1 entries=" + std::to_string(count()) +
                      " final=" + (final ? "1" : "0") +
                      " bridge=" + (bridge ? "1\n" : "0\n");
    // Library is first so a bounded reader always shows its evidence even if
    // the older native query report already has many rows.
    for (int app : {1, 0}) {
      const uint32_t n = std::min(next_[app].load(std::memory_order_acquire),
                                  kEventsPerApp);
      for (uint32_t i = 0; i < n; ++i) {
        const Event &event = events_[static_cast<size_t>(app) * kEventsPerApp + i];
        if (!event.ready.load(std::memory_order_acquire)) continue;
        out += "S ";
        out.append(event.text.data(), event.length);
        out += '\n';
      }
    }
    return out;
  }

private:
  static bool one_of(std::string_view value,
                     std::initializer_list<std::string_view> choices) {
    for (const auto choice : choices) if (value == choice) return true;
    return false;
  }
  static bool bounded_number(std::string_view value) {
    if (value.empty() || value.size() > 8) return false;
    if (value.front() == '-') value.remove_prefix(1);
    if (value.empty() || value.size() > 7) return false;
    for (const char c : value) if (c < '0' || c > '9') return false;
    return true;
  }
  static bool context_slot(std::string_view value) {
    if (value == "cx") return true;
    if (value.size() < 2 || value.size() > 3 || value.front() != 'c')
      return false;
    const auto number = value.substr(1);
    if (!bounded_number(number)) return false;
    const int slot = number.size() == 1
        ? number[0] - '0'
        : (number[0] - '0') * 10 + (number[1] - '0');
    return slot >= 1 && slot <= 16;
  }
  static bool enum_value(std::string_view value) {
    return one_of(value, {"x", "game", "media", "homebrew_tab"}) ||
           (value.size() > 1 && value.front() == 'n' &&
            bounded_number(value.substr(1)));
  }
  static bool call_detail(std::string_view value) {
    if (!value.starts_with("ctx:")) return false;
    value.remove_prefix(4);
    const size_t next = value.find(":argc:");
    if (next == value.npos || !context_slot(value.substr(0, next)))
      return false;
    value.remove_prefix(next + 6);
    const size_t colon = value.find(':');
    if (colon == value.npos || !bounded_number(value.substr(0, colon)))
      return false;
    value.remove_prefix(colon + 1);
    if (value == "none") return true;
    for (;;) {
      const size_t comma = value.find(',');
      const auto part = value.substr(0, comma);
      if (!one_of(part, {"null", "array", "undefined", "boolean",
                         "number", "string", "function", "object",
                         "symbol", "bigint"})) return false;
      if (comma == value.npos) return true;
      value.remove_prefix(comma + 1);
    }
  }
  static bool condition_detail(std::string_view value) {
    if (!value.starts_with("ctx:")) return false;
    value.remove_prefix(4);
    const size_t limit = value.find(":limit:");
    if (limit == value.npos || !context_slot(value.substr(0, limit)))
      return false;
    value.remove_prefix(limit + 7);
    const size_t space = value.find(":space:");
    if (space == value.npos ||
        !(value.substr(0, space) == "x" ||
          bounded_number(value.substr(0, space)))) return false;
    value.remove_prefix(space + 7);
    const size_t change = value.find(":switch:");
    if (change == value.npos || !enum_value(value.substr(0, change)))
      return false;
    value.remove_prefix(change + 8);
    return enum_value(value);
  }
  static bool result_detail(std::string_view value) {
    if (value.empty()) return false;
    for (;;) {
      const size_t split = value.find_first_of(":,");
      const auto part = value.substr(0, split);
      if (!bounded_number(part) &&
          !one_of(part, {"array", "object", "null", "undefined",
                         "number", "string", "boolean", "function",
                         "symbol", "bigint", "unknown", "end", "none",
                         "items", "data", "records", "rows", "result",
                         "content", "list", "titleid", "contentid",
                         "spaceid", "total", "count", "installed", "id"}))
        return false;
      if (split == value.npos) return true;
      value.remove_prefix(split + 1);
      if (value.empty()) return false;
    }
  }
  static int valid_message(std::string_view text) {
    if (!text.starts_with("hbtsp1|app=")) return -1;
    text.remove_prefix(11);
    const size_t event_at = text.find("|event=");
    if (event_at == text.npos) return -1;
    const auto app = text.substr(0, event_at);
    const int app_index = app == "home" ? 0 : app == "library" ? 1 : -1;
    if (app_index < 0) return -1;
    text.remove_prefix(event_at + 7);
    const size_t api_at = text.find("|api=");
    if (api_at == text.npos) return -1;
    const auto event = text.substr(0, api_at);
    text.remove_prefix(api_at + 5);
    const size_t shape_at = text.find("|shape=");
    if (shape_at == text.npos) return -1;
    const auto api = text.substr(0, shape_at);
    const auto detail = text.substr(shape_at + 7);
    if (detail.find('|') != detail.npos) return -1;
    const bool method_api = one_of(api, {"getitems", "fetchtitles"});
    const bool valid =
        (event == "module" &&
         ((one_of(api, {"getitems", "fetchtitles", "setsearch"}) &&
           detail == "method") || (api == "all" && detail == "unknown"))) ||
        (event == "capture" &&
         ((api == "all" && detail == "released") ||
          (api == "metro" && detail == "unavailable"))) ||
        (event == "closed" && api == "all" && detail == "restored") ||
        (event == "call" && method_api && call_detail(detail)) ||
        (event == "condition" && api == "setsearch" &&
         (detail == "ctx:cx:unknown" || condition_detail(detail))) ||
        (event == "result" && method_api && result_detail(detail));
    return valid ? app_index : -1;
  }

  struct Event {
    std::array<char, kMaxChars> text{};
    uint16_t length = 0;
    std::atomic<bool> ready{false};
  };
  std::array<Event, kMaxEvents> events_{};
  std::array<std::atomic<uint32_t>, 2> next_{};
};

} // namespace homebrew_tab
