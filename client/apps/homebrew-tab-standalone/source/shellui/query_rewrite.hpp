#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace homebrew_tab {

// Used only for the reserved Homebrew contentLimit. The caller must return
// the original clause on nullopt and leave the stock Games/Media queries alone.
// The rewritten text retains every original `?` for Mono's existing bind list.
std::optional<std::string> rewrite_custom_query(
    std::string_view original, const std::vector<std::string> &title_ids);

// Fallback for an unsupported reserved-limit query: return an always-false
// condition while keeping the original SQL bind tokens available to the
// accessor. Never expose stock Games rows through a synthetic Homebrew query.
std::string rejected_custom_query(std::string_view original);

} // namespace homebrew_tab
