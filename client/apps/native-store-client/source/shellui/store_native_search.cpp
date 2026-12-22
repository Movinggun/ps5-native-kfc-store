#include "store_native_search.hpp"

#include "store_executor_name.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {
namespace {

void scrub(std::string &text) {
  volatile char *bytes = text.empty() ? nullptr : text.data();
  for (std::size_t i = 0; i < text.size(); ++i) bytes[i] = 0;
  text.clear();
}

bool next_utf8(std::string_view text, std::size_t &offset,
               std::uint32_t &point) {
  const auto first = static_cast<unsigned char>(text[offset++]);
  if (first < 0x80) { point = first; return true; }
  std::uint32_t value = 0;
  unsigned remain = 0;
  if (first >= 0xc2 && first <= 0xdf) { value = first & 0x1f; remain = 1; }
  else if (first >= 0xe0 && first <= 0xef) {
    value = first & 0x0f; remain = 2;
  } else if (first >= 0xf0 && first <= 0xf4) {
    value = first & 0x07; remain = 3;
  } else return false;
  if (offset + remain > text.size()) return false;
  for (unsigned i = 0; i < remain; ++i) {
    const auto ch = static_cast<unsigned char>(text[offset++]);
    if ((ch & 0xc0) != 0x80) return false;
    value = (value << 6) | (ch & 0x3f);
  }
  if ((remain == 1 && value < 0x80) ||
      (remain == 2 && value < 0x800) ||
      (remain == 3 && value < 0x10000) ||
      value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) return false;
  point = value;
  return true;
}

bool whitespace(std::uint32_t point) {
  return point == 0x20 || point == 0x09 || point == 0x0a ||
         point == 0x0d || point == 0xa0 || point == 0x3000;
}

} // namespace

bool valid_native_search_query(std::string_view query) {
  if (query.empty() || query.size() > 320) return false;
  std::size_t offset = 0;
  unsigned units = 0, words = 0;
  bool inside = false;
  while (offset < query.size()) {
    std::uint32_t point = 0;
    if (!next_utf8(query, offset, point)) return false;
    units += point > 0xffff ? 2 : 1;
    if (units > 80 || point < 0x20 ||
        (point >= 0x7f && point <= 0x9f) ||
        point == 0x2028 || point == 0x2029) return false;
    if (whitespace(point)) inside = false;
    else if (!inside) { inside = true; ++words; }
    if (words > 8) return false;
  }
  return words > 0;
}

std::string store_search_submission_script(std::string_view query) {
  if (!valid_native_search_query(query)) return {};
  static constexpr char hex[] = "0123456789ABCDEF";
  constexpr std::string_view begin =
      "(function(){var u=globalThis.__kfcStoreUtilityAdapterV1;"
      "if(!u||typeof u.submitSearchQuery!=='function'||"
      "!u.submitSearchQuery(decodeURIComponent('";
  constexpr std::string_view end =
      "')))throw new Error('kfc-search-submit');})()";
  std::string script;
  script.reserve(begin.size() + query.size() * 3 + end.size());
  script.append(begin);
  for (unsigned char byte : query) {
    script.push_back('%');
    script.push_back(hex[byte >> 4]);
    script.push_back(hex[byte & 15]);
  }
  script.append(end);
  return script;
}

StoreNativeSearch::StoreNativeSearch(StoreLoginPrompt &prompt) : prompt_(prompt) {}
StoreNativeSearch::~StoreNativeSearch() { cancel(); }

bool StoreNativeSearch::begin_after_store_search_press(
    std::string_view executor_name, bool overlay_ready, bool press_observed) {
  if (state_ == StoreSearchState::keyboard ||
      state_ == StoreSearchState::ready || !overlay_ready || !press_observed ||
      !is_store_executor(executor_name)) return false;
  clear_query();
  executor_name_.assign(executor_name);
  if (!prompt_.open("Search KFC Store", false, 80)) {
    state_ = StoreSearchState::failed;
    executor_name_.clear();
    return false;
  }
  state_ = StoreSearchState::keyboard;
  return true;
}

void StoreNativeSearch::tick() {
  if (state_ != StoreSearchState::keyboard) return;
  const StorePromptResult result = prompt_.poll();
  if (result == StorePromptResult::open) return;
  if (result != StorePromptResult::accepted) {
    prompt_.close_and_clear();
    executor_name_.clear();
    state_ = result == StorePromptResult::cancelled ?
        StoreSearchState::cancelled : StoreSearchState::failed;
    return;
  }
  query_ = prompt_.take_text_and_clear();
  if (!valid_native_search_query(query_)) {
    clear_query();
    executor_name_.clear();
    state_ = StoreSearchState::failed;
    return;
  }
  state_ = StoreSearchState::ready;
}

std::string StoreNativeSearch::take_submission_script(
    std::string_view executor_name) {
  if (state_ != StoreSearchState::ready ||
      executor_name_ != executor_name || !is_store_executor(executor_name))
    return {};
  std::string script = store_search_submission_script(query_);
  clear_query();
  executor_name_.clear();
  state_ = StoreSearchState::idle;
  return script;
}

std::string StoreNativeSearch::take_mailbox_query(
    std::string_view executor_name) {
  if (state_ != StoreSearchState::ready ||
      executor_name_ != executor_name || !is_store_executor(executor_name))
    return {};
  std::string query;
  query.swap(query_);
  executor_name_.clear();
  state_ = StoreSearchState::idle;
  return query;
}

void StoreNativeSearch::cancel() {
  // Login and Search share the native IME adapter. Only Search's own open
  // keyboard may be closed here; an idle Search must not close Login's IME.
  if (state_ == StoreSearchState::keyboard) prompt_.close_and_clear();
  clear_query();
  executor_name_.clear();
  state_ = StoreSearchState::idle;
}

void StoreNativeSearch::clear_query() { scrub(query_); }

} // namespace homebrew_tab
