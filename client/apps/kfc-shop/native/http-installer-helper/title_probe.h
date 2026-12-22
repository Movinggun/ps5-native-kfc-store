#ifndef KFC_TITLE_PROBE_H
#define KFC_TITLE_PROBE_H

#include <stddef.h>

enum kfc_title_presence {
    KFC_TITLE_UNKNOWN = 0,
    KFC_TITLE_ABSENT = 1,
    KFC_TITLE_INSTALLED = 2
};

struct kfc_title_probe {
    enum kfc_title_presence presence;
    char version[32];
};

/* A read-only, bounded probe run by the bundled payload outside the title
 * sandbox. root_prefix is empty in production and a test directory on host. */
struct kfc_title_probe kfc_probe_title(const char *root_prefix,
                                       const char *title_id,
                                       const char *platform);

#endif
