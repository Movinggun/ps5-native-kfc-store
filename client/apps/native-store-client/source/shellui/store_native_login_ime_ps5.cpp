#include "store_native_login_ime_ps5.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {
namespace {

struct ImeParam {
  std::int32_t user_id, type;
  std::uint64_t supported_languages;
  std::int32_t enter_label, input_method;
  void *filter;
  std::uint32_t option, max_text_length;
  std::uint16_t *input_text_buffer;
  float pos_x, pos_y;
  std::int32_t horizontal_alignment, vertical_alignment;
  const std::uint16_t *placeholder, *title;
  std::int8_t reserved[16];
};
struct ImeResult {
  std::int32_t outcome;
  std::int8_t reserved[12];
};
static_assert(sizeof(ImeParam) == 96);
static_assert(offsetof(ImeParam, input_text_buffer) == 40);
static_assert(offsetof(ImeParam, title) == 72);
static_assert(sizeof(ImeResult) == 16);

extern "C" {
int sceCommonDialogInitialize();
int sceImeDialogAbort();
int sceImeDialogGetResult(ImeResult *);
int sceImeDialogGetStatus();
int sceImeDialogInit(const ImeParam *, const void *);
int sceImeDialogTerm();
int sceSysmoduleLoadModule(std::uint16_t);
int sceUserServiceGetForegroundUser(std::int32_t *);
int sceUserServiceGetInitialUser(std::int32_t *);
int sceKernelUsleep(std::uint32_t);
}

constexpr std::uint16_t ime_module = 0x0096;
constexpr std::uint32_t dialogs_already_ready = 0x80b80002u;

} // namespace

Ps5StoreImePlatform::~Ps5StoreImePlatform() { close(); }

bool Ps5StoreImePlatform::prepare() {
  if (prepared_) return true;
  const int dialogs = sceCommonDialogInitialize();
  if (dialogs < 0 && static_cast<std::uint32_t>(dialogs) !=
                         dialogs_already_ready) return false;
  if (sceSysmoduleLoadModule(ime_module) < 0) return false;
  prepared_ = true;
  return true;
}

bool Ps5StoreImePlatform::open(std::u16string_view title, std::uint16_t *input,
                               std::uint32_t maximum, bool password) {
  if (active_ || !input || title.empty() || title.size() >= title_.size() ||
      maximum == 0 || maximum > 128 || !prepare()) return false;
  ImeParam param{};
  if (sceUserServiceGetForegroundUser(&param.user_id) < 0 &&
      sceUserServiceGetInitialUser(&param.user_id) < 0) return false;
  std::fill(title_.begin(), title_.end(), 0);
  std::copy(title.begin(), title.end(), title_.begin());
  param.type = password ? 1 : 0;
  param.option = password ? 0x4u : 0;
  param.enter_label = 3;
  param.max_text_length = maximum;
  param.input_text_buffer = input;
  param.title = title_.data();
  param.horizontal_alignment = param.vertical_alignment = 1;
  if (sceImeDialogInit(&param, nullptr) != 0) return false;
  decided_ = StorePromptResult::open;
  opened_ = std::chrono::steady_clock::now();
  terminal_since_ = {};
  active_ = true;
  ++diagnostic_.opens;
  return true;
}

StorePromptResult Ps5StoreImePlatform::poll() {
  if (!active_) return StorePromptResult::failed;
  ++diagnostic_.polls;
  const int status = sceImeDialogGetStatus();
  diagnostic_.last_status = status;
  if (status == 1 ||
      (status == 0 && std::chrono::steady_clock::now() - opened_ <
                          std::chrono::seconds(1))) return StorePromptResult::open;
  if (decided_ == StorePromptResult::open) {
    decided_ = StorePromptResult::failed;
    terminal_since_ = std::chrono::steady_clock::now();
    if (status == 2) {
      ImeResult result{};
      ++diagnostic_.result_reads;
      diagnostic_.last_result_rc = sceImeDialogGetResult(&result);
      if (diagnostic_.last_result_rc >= 0) {
        diagnostic_.last_outcome = result.outcome;
        decided_ = result.outcome == 0 ? StorePromptResult::accepted :
                                         StorePromptResult::cancelled;
      }
    }
  }
  ++diagnostic_.term_attempts;
  diagnostic_.last_term_rc = sceImeDialogTerm();
  if (diagnostic_.last_term_rc < 0) {
    ++diagnostic_.term_failures;
    return StorePromptResult::open;
  }
  active_ = false;
  terminal_since_ = {};
  return decided_;
}

void Ps5StoreImePlatform::close() {
  if (!active_) return;
  ++diagnostic_.abort_attempts;
  diagnostic_.last_abort_rc = sceImeDialogAbort();
  // Term may briefly report that the dialog is still closing. The buffer is
  // owned by the prompt and remains live during these attempts.
  for (int attempt = 0; attempt < 100; ++attempt) {
    ++diagnostic_.term_attempts;
    diagnostic_.last_term_rc = sceImeDialogTerm();
    if (diagnostic_.last_term_rc >= 0) {
      active_ = false;
      terminal_since_ = {};
      break;
    }
    ++diagnostic_.term_failures;
    (void)sceKernelUsleep(20000);
  }
}

Ps5StoreImeDiagnostic Ps5StoreImePlatform::diagnostic() const {
  auto copy = diagnostic_;
  copy.active = active_;
  if (active_ && terminal_since_ != std::chrono::steady_clock::time_point{}) {
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - terminal_since_).count();
    copy.pending_term_ms = elapsed > 0xffffffffLL ? 0xffffffffu :
        static_cast<unsigned>(elapsed < 0 ? 0 : elapsed);
  }
  return copy;
}

} // namespace homebrew_tab
