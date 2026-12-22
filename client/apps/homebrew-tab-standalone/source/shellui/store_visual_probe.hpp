#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace homebrew_tab {

enum class StoreVisualLoad {
  ready,
  directory_unavailable,
  file_unavailable,
  invalid_file,
  hash_mismatch,
  unsafe_shape,
  resident_unavailable,
};

const char *store_visual_load_name(StoreVisualLoad result);

// Convert an already validated Store-safe resident-helper response into
// bounded, ASCII-only EvalScript stages. No file or native selection map.
StoreVisualLoad prepare_store_visual_json(std::string_view body,
                                          std::vector<std::string> &stage_scripts,
                                          std::string &install_script,
                                          std::size_t &snapshot_bytes);

// Reads only the known opt-in Store-safe snapshot. The build pins its SHA-256;
// no bearer, ticket, package selection table, or arbitrary script is accepted.
StoreVisualLoad load_store_visual_snapshot(const char *directory,
                                           const char *path,
                                           const char *expected_sha256,
                                           std::vector<std::string> &stage_scripts,
                                           std::string &install_script,
                                           std::size_t &snapshot_bytes);

} // namespace homebrew_tab
