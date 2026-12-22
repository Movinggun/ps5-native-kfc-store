#include "query_rewrite.hpp"

#include <algorithm>
#include <cctype>

namespace homebrew_tab {
namespace {

bool valid_id(const std::string &id) {
  if (id.size() != 9) return false;
  for (size_t i = 0; i < 4; ++i)
    if (id[i] < 'A' || id[i] > 'Z') return false;
  for (size_t i = 4; i < 9; ++i)
    if (id[i] < '0' || id[i] > '9') return false;
  return true;
}

std::string upper_ascii(std::string_view source) {
  std::string result(source);
  for (char &c : result)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return result;
}

bool word_edge(char c) {
  const unsigned char v = static_cast<unsigned char>(c);
  return !std::isalnum(v) && c != '_';
}

size_t keyword(const std::string &upper, std::string_view token,
               size_t from = 0) {
  size_t at = from;
  while ((at = upper.find(token, at)) != std::string::npos) {
    const size_t after = at + token.size();
    if ((at == 0 || word_edge(upper[at - 1])) &&
        (after == upper.size() || word_edge(upper[after])))
      return at;
    ++at;
  }
  return std::string::npos;
}

} // namespace

std::optional<std::string> rewrite_custom_query(
    std::string_view original, const std::vector<std::string> &title_ids) {
  if (original.size() > 64 * 1024 || title_ids.empty() ||
      title_ids.size() > 512)
    return std::nullopt;
  std::vector<std::string> ids = title_ids;
  for (const std::string &id : ids)
    if (!valid_id(id)) return std::nullopt;
  std::sort(ids.begin(), ids.end());
  ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

  std::string quoted;
  for (const std::string &id : ids) {
    if (!quoted.empty()) quoted += ',';
    quoted += '\'';
    quoted += id;
    quoted += '\'';
  }
  const std::string in = "(" + quoted + ")";
  const std::string source(original);
  const std::string upper = upper_ascii(original);
  const size_t where_at = keyword(upper, "WHERE");
  if (where_at == std::string::npos) return std::nullopt;
  const size_t predicate_at = where_at + 5;
  size_t end = source.size();
  for (const std::string_view bound : {"ORDER BY", "GROUP BY", "LIMIT"}) {
    const size_t at = keyword(upper, bound, predicate_at);
    if (at < end) end = at;
  }
  if (end <= predicate_at ||
      source.find_first_not_of(" \t\r\n", predicate_at) >= end ||
      upper.find("ICON.", predicate_at) >= end)
    return std::nullopt;

  const std::string tail = source.substr(end);
  const std::string exact = "(icon.visible = 1 AND icon.titleId IN " + in + ")";
  // Keep the stock predicate and all positional or named placeholders, then
  // admit cross-space app records by exact title ID and constrain the final
  // result to those IDs. Even a literal-only predicate is preserved so an
  // unfamiliar binder shape cannot be silently discarded.
  return source.substr(0, where_at) + "WHERE ((" +
         source.substr(predicate_at, end - predicate_at) + ") OR " + exact +
         ") AND icon.titleId IN " + in + " " + tail;
}

std::string rejected_custom_query(std::string_view original) {
  std::string denied = " WHERE 1 = 0 ";
  enum class SqlState { Normal, Single, Double, Backtick, Bracket, Line, Block };
  SqlState state = SqlState::Normal;
  const auto ident = [](char c) {
    const unsigned char v = static_cast<unsigned char>(c);
    return std::isalnum(v) || c == '_';
  };
  for (size_t i = 0; i < original.size(); ++i) {
    const char c = original[i];
    const char next = i + 1 < original.size() ? original[i + 1] : '\0';
    switch (state) {
    case SqlState::Single:
    case SqlState::Double:
    case SqlState::Backtick: {
      const char quote = state == SqlState::Single ? '\''
                       : state == SqlState::Double ? '"' : '`';
      if (c == quote) {
        if (next == quote) ++i;
        else state = SqlState::Normal;
      }
      break;
    }
    case SqlState::Bracket:
      if (c == ']') state = SqlState::Normal;
      break;
    case SqlState::Line:
      if (c == '\n' || c == '\r') state = SqlState::Normal;
      break;
    case SqlState::Block:
      if (c == '*' && next == '/') { ++i; state = SqlState::Normal; }
      break;
    case SqlState::Normal:
      if (c == '\'' || c == '"' || c == '`') {
        state = c == '\'' ? SqlState::Single
              : c == '"' ? SqlState::Double : SqlState::Backtick;
      } else if (c == '[') {
        state = SqlState::Bracket;
      } else if (c == '-' && next == '-') {
        ++i; state = SqlState::Line;
      } else if (c == '/' && next == '*') {
        ++i; state = SqlState::Block;
      } else if (c == '?' || c == ':' || c == '@' || c == '$') {
        const size_t start = i;
        if (c == '?') {
          while (i + 1 < original.size() &&
                 std::isdigit(static_cast<unsigned char>(original[i + 1]))) ++i;
        } else {
          if (!ident(next)) break;
          while (i + 1 < original.size() && ident(original[i + 1])) ++i;
        }
        denied += " AND (";
        denied.append(original.substr(start, i - start + 1));
        denied += " IS NULL)";
      }
      break;
    }
  }
  return denied;
}

} // namespace homebrew_tab
