#include "cancel_policy.h"

#include <string.h>

int kfc_cancel_title(const char *content_id, char title_id[10], const char **platform) {
    if (!content_id || !title_id || !platform) return 0;
    size_t length = 0;
    while (length < 48 && content_id[length]) ++length;
    if (length < 17 || length >= 48) return 0;
    for (size_t i = 0; i + 11 < length; i++) {
        if (content_id[i] != '-') continue;
        const char *kind = content_id + i + 1;
        const char *found = !memcmp(kind, "PPSA", 4) ? "PS5" :
                            !memcmp(kind, "CUSA", 4) ? "PS4" : NULL;
        if (!found || kind[9] != '_') continue;
        int valid = 1;
        for (int digit = 4; digit < 9; digit++)
            if (kind[digit] < '0' || kind[digit] > '9') valid = 0;
        if (!valid) continue;
        memcpy(title_id, kind, 9);
        title_id[9] = 0;
        *platform = found;
        return 1;
    }
    return 0;
}

int kfc_can_cancel_native(int active, int task_type,
                          enum kfc_title_presence before_install,
                          const char *expected_content_id,
                          const char *actual_content_id,
                          const char *requested_content_id,
                          int copy_only, unsigned promote_progress,
                          unsigned long long downloaded,
                          unsigned long long total) {
    return active && task_type == 0 && before_install == KFC_TITLE_ABSENT &&
           expected_content_id && actual_content_id && requested_content_id &&
           expected_content_id[0] && actual_content_id[0] &&
           strcmp(expected_content_id, actual_content_id) == 0 &&
           strcmp(actual_content_id, requested_content_id) == 0 &&
           !copy_only && promote_progress == 0 &&
           (total == 0 || downloaded < total);
}
