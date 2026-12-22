#pragma once

#include <stdint.h>

/* "playable" can precede the full PlayGo transfer or local copy. */
int kfc_complete_playable(const char *phase, uint64_t downloaded,
                          uint64_t total, uint32_t promote_progress,
                          int copy_only, int32_t local_copy_percent,
                          int32_t error_code);
