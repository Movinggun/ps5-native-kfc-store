#ifndef KFC_CANCEL_POLICY_H
#define KFC_CANCEL_POLICY_H

#include "title_probe.h"

#include <stddef.h>

/* Extract the title from an expected package content ID. A mismatch with the
 * installer's actual content ID always disables native cancellation. */
int kfc_cancel_title(const char *content_id, char title_id[10], const char **platform);

/* CancelInstall addresses the base application, so it is safe only when this
 * helper submitted the exact fresh base package and the copy has not begun. */
int kfc_can_cancel_native(int active, int task_type,
                          enum kfc_title_presence before_install,
                          const char *expected_content_id,
                          const char *actual_content_id,
                          const char *requested_content_id,
                          int copy_only, unsigned promote_progress,
                          unsigned long long downloaded,
                          unsigned long long total);

#endif
