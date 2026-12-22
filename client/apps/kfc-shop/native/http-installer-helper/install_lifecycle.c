#include "install_lifecycle.h"
#include "completion_policy.h"

#include <stdlib.h>
#include <string.h>

static int terminal_status(const app_install_status_t *status) {
    const char *phase = status->status;
    return strcmp(phase, "error") == 0 ||
           strcmp(phase, "canceled") == 0 ||
           strcmp(phase, "cancelled") == 0 ||
           (strcmp(phase, "completed") == 0 &&
            (!status->is_copy_only || status->local_copy_percent >= 100));
}

typedef union {
    app_install_status_t known;
    _Alignas(16) unsigned char bytes[4096];
} kfc_status_scratch_t;

int kfc_install_query_status(kfc_install_lifecycle_t *lifecycle,
                             kfc_get_install_status_fn get_status,
                             app_install_status_t *status) {
    if (!lifecycle || !get_status || !status) return -1;
    const kfc_install_attempt_t *current = lifecycle->current;
    if (!lifecycle->active || !current || !current->info.content_id[0]) {
        if (!lifecycle->have_last_status) return -1;
        *status = lifecycle->last_status;
        return 0;
    }
    memset(status, 0, sizeof(*status));
    kfc_status_scratch_t scratch;
    memset(scratch.bytes, 0, sizeof(scratch.bytes));
    memset(scratch.bytes + sizeof(scratch.known), 0xa5,
           sizeof(scratch.bytes) - sizeof(scratch.known));
    int result = get_status(current->info.content_id, &scratch.known);
    for (size_t i = sizeof(scratch.known); i < sizeof(scratch.bytes); ++i) {
        if (scratch.bytes[i] != 0xa5) return KFC_STATUS_ABI_MISMATCH;
    }
    if (result != 0) return result;

    /* Export only fields in the known layout. Unknown firmware output remains
     * inside scratch, and reserved bytes never enter the retained snapshot. */
    memcpy(status->status, scratch.known.status, sizeof(status->status));
    memcpy(status->src_type, scratch.known.src_type, sizeof(status->src_type));
    status->remain_time = scratch.known.remain_time;
    status->downloaded_size = scratch.known.downloaded_size;
    status->initial_chunk_size = scratch.known.initial_chunk_size;
    status->total_size = scratch.known.total_size;
    status->promote_progress = scratch.known.promote_progress;
    status->error_info = scratch.known.error_info;
    memcpy(status->patch_version, scratch.known.patch_version,
           sizeof(status->patch_version));
    status->local_copy_percent = scratch.known.local_copy_percent;
    status->is_copy_only = scratch.known.is_copy_only;
    status->status[sizeof(status->status) - 1] = 0;
    status->src_type[sizeof(status->src_type) - 1] = 0;
    if (status->error_info.error_code != 0)
        strcpy(status->status, "error");
    lifecycle->last_status = *status;
    lifecycle->have_last_status = 1;
    if ((status->status[0] && strcmp(status->status, "none") != 0) ||
        status->downloaded_size)
        lifecycle->seen_started = 1;
    if (terminal_status(status) ||
        kfc_complete_playable(status->status, status->downloaded_size,
                              status->total_size, status->promote_progress,
                              status->is_copy_only,
                              status->local_copy_percent,
                              status->error_info.error_code)) {
        strcpy(lifecycle->last_terminal_phase, status->status);
        lifecycle->active = 0;
        lifecycle->cancel_pending = 0;
    }
    return 0;
}

int kfc_install_submit(kfc_install_lifecycle_t *lifecycle,
                       const char *url, const char *name,
                       const char *expected_content_id,
                       enum kfc_title_presence before_install,
                       kfc_install_by_package_fn install_by_package,
                       kfc_get_install_status_fn get_status,
                       char returned_content_id[48]) {
    if (!lifecycle || !url || !name || !expected_content_id ||
        !install_by_package || !get_status || !returned_content_id ||
        strlen(url) > KFC_URL_MAX || strlen(name) > KFC_NAME_MAX ||
        strlen(expected_content_id) >= 48) return -1;
    returned_content_id[0] = 0;
    if (lifecycle->active) {
        app_install_status_t status;
        (void)kfc_install_query_status(lifecycle, get_status, &status);
    }
    if (lifecycle->active) return -2;
    if (lifecycle->retained_count >= KFC_INSTALL_ATTEMPT_LIMIT) return -4;
    kfc_install_attempt_t *attempt = calloc(1, sizeof(*attempt));
    if (!attempt) return -3;
    strcpy(attempt->url, url);
    strcpy(attempt->name, name);
    strcpy(attempt->expected_content_id, expected_content_id);
    attempt->before_install = before_install;
    attempt->metadata = (pkg_metadata_t){
        attempt->url, "", "", "", attempt->name, "", 0, 0, {0}
    };
    attempt->next = lifecycle->retained;
    lifecycle->retained = attempt;
    lifecycle->retained_count++;
    lifecycle->native_attempt_count++;
    int result = install_by_package(&attempt->metadata,
                                    &attempt->info, &attempt->playgo);
    lifecycle->last_native_result = result;
    attempt->info.content_id[sizeof(attempt->info.content_id) - 1] = 0;
    strcpy(returned_content_id, attempt->info.content_id);
    if (result == 0) {
        lifecycle->current = attempt;
        lifecycle->active = 1;
        lifecycle->cancel_pending = 0;
        lifecycle->have_last_status = 0;
        lifecycle->seen_started = 0;
    }
    return result;
}
