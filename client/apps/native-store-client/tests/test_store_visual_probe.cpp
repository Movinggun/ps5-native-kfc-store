#include "../source/shellui/store_visual_probe.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
  using homebrew_tab::StoreVisualLoad;
  using homebrew_tab::prepare_store_visual_json;

  // A large catalog must be split into individually bounded Store calls.
  // The old 128 KiB gate rejected this otherwise valid visual snapshot.
  const std::string body =
      "{\"view\":{},\"categoryResponse\":{},\"categoryPages\":[{\"description\":\"" +
      std::string(180 * 1024, 'x') + "\"}]}";
  std::vector<std::string> stages;
  std::string install;
  std::size_t bytes = 0;
  assert(prepare_store_visual_json(body, stages, install, bytes) ==
         StoreVisualLoad::ready);
  assert(bytes == body.size());
  assert(stages.size() > 3 && stages.size() <= 256);
  assert(!install.empty());
  for (const auto &stage : stages) assert(stage.size() <= 8192);

  const std::string too_large =
      "{\"view\":{},\"categoryResponse\":{},\"categoryPages\":[{\"description\":\"" +
      std::string(256 * 1024, 'x') + "\"}]}";
  assert(prepare_store_visual_json(too_large, stages, install, bytes) ==
         StoreVisualLoad::unsafe_shape);
  assert(stages.empty() && install.empty() && bytes == 0);
}
