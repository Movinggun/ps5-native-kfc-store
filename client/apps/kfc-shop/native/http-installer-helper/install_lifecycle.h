#pragma once

#include "title_probe.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KFC_URL_MAX 2048
#define KFC_NAME_MAX 160
#define KFC_INSTALL_ATTEMPT_LIMIT 256
#define KFC_STATUS_ABI_MISMATCH (-5)

/* AppInstUtil may retain these pointers after admission returns. Each attempt
 * therefore owns its metadata and output buffers for the helper's lifetime. */
typedef struct {
    const char *uri;
    const char *ex_uri;
    const char *playgo_scenario_id;
    const char *content_id;
    const char *content_name;
    const char *icon_url;
    uint32_t slot;
    uint32_t is_playgo;
    uint64_t reserved[7];
} pkg_metadata_t;

typedef struct {
    char content_id[48];
    int type;
    int platform;
} pkg_info_t;

typedef struct {
    char languages[30][8];
    char playgo_scenario_ids[64][3];
    char content_ids[64][48];
    unsigned char unknown[6488];
} playgo_info_t;

typedef struct {
    int32_t error_code;
    int32_t version;
    char description[512];
    char type[9];
} app_install_error_t;

typedef struct {
    char status[16];
    char src_type[8];
    float remain_time;
    uint64_t downloaded_size;
    uint64_t initial_chunk_size;
    uint64_t total_size;
    uint32_t promote_progress;
    unsigned char reserved[100];
    app_install_error_t error_info;
    char patch_version[12];
    int32_t local_copy_percent;
    _Bool is_copy_only;
} app_install_status_t;

/* These output sizes and offsets follow the console-verified 9.40 ABI in
 * shadowmount-plus. Older etaHEN examples omit status fields after progress;
 * the status phase, byte counts, and promotion offset are common to both. */
_Static_assert(sizeof(pkg_metadata_t) == 0x70, "AppInstUtil metadata ABI");
_Static_assert(offsetof(pkg_metadata_t, slot) == 0x30,
               "AppInstUtil metadata slot offset");
_Static_assert(sizeof(pkg_info_t) == 0x38, "AppInstUtil info ABI");
_Static_assert(sizeof(playgo_info_t) == 0x2708, "AppInstUtil PlayGo ABI");
_Static_assert(sizeof(app_install_status_t) == 0x2c8, "AppInstUtil status ABI");
_Static_assert(offsetof(app_install_status_t, downloaded_size) == 0x20,
               "AppInstUtil download offset");
_Static_assert(offsetof(app_install_status_t, error_info) == 0xa0,
               "AppInstUtil error offset");
_Static_assert(offsetof(app_install_status_t, local_copy_percent) == 0x2c0,
               "AppInstUtil copy offset");

typedef struct kfc_install_attempt {
    struct kfc_install_attempt *next;
    char url[KFC_URL_MAX + 1];
    char name[KFC_NAME_MAX + 1];
    char expected_content_id[48];
    enum kfc_title_presence before_install;
    pkg_metadata_t metadata;
    pkg_info_t info;
    playgo_info_t playgo;
} kfc_install_attempt_t;

typedef struct {
    kfc_install_attempt_t *current;
    kfc_install_attempt_t *retained;
    unsigned retained_count;
    int active;
    int cancel_pending;
    app_install_status_t last_status;
    int have_last_status;
    int seen_started;
    unsigned native_attempt_count;
    int last_native_result;
    char last_terminal_phase[16];
} kfc_install_lifecycle_t;

typedef int (*kfc_install_by_package_fn)(const pkg_metadata_t *, pkg_info_t *, playgo_info_t *);
typedef int (*kfc_get_install_status_fn)(const char *, app_install_status_t *);

int kfc_install_query_status(kfc_install_lifecycle_t *lifecycle,
                             kfc_get_install_status_fn get_status,
                             app_install_status_t *status);

/* On rejection, current and its last native status remain unchanged. The
 * rejected attempt is retained too, so no pointer passed to AppInstUtil is
 * invalidated while the helper lives. -4 means the bounded arena is full. */
int kfc_install_submit(kfc_install_lifecycle_t *lifecycle,
                       const char *url, const char *name,
                       const char *expected_content_id,
                       enum kfc_title_presence before_install,
                       kfc_install_by_package_fn install_by_package,
                       kfc_get_install_status_fn get_status,
                       char returned_content_id[48]);
