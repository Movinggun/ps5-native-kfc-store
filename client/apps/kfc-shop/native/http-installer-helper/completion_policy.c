#include "completion_policy.h"

#include <string.h>

int kfc_complete_playable(const char *phase, uint64_t downloaded,
                          uint64_t total, uint32_t promote_progress,
                          int copy_only, int32_t local_copy_percent,
                          int32_t error_code) {
    return phase && strcmp(phase, "playable") == 0 && total > 0 &&
           downloaded >= total && promote_progress >= 100 &&
            (!copy_only || local_copy_percent >= 100) &&
           error_code == 0;
}
