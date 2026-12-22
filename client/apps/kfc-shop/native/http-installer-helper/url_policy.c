#include "url_policy.h"

#include <stddef.h>
#include <string.h>

static int lower_hex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

static int ticket_char(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-';
}

int kfc_allowed_ticket_url(const char *url) {
    if (!url) return 0;
    size_t length = 0;
    while (length <= 2048 && url[length]) ++length;
    if (length < 60 || length > 2048) return 0;
    const char *cursor;
    if (strncmp(url, "https://", 8) == 0) cursor = url + 8;
    else if (strncmp(url, "http://", 7) == 0) cursor = url + 7;
    else return 0;

    const char *host = cursor;
    while (*cursor && *cursor != '/') {
        const char c = *cursor++;
        const int valid = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':' ||
            c == '[' || c == ']';
        if (!valid) return 0;
    }
    if (cursor == host || (size_t)(cursor - host) > 253 || *cursor != '/') return 0;

    const char prefix[] = "/api/packages/";
    if (strncmp(cursor, prefix, sizeof(prefix) - 1) != 0) return 0;
    cursor += sizeof(prefix) - 1;
    if (strlen(cursor) < 24) return 0;
    for (unsigned i = 0; i < 24; ++i) if (!lower_hex(*cursor++)) return 0;
    const char middle[] = "/tickets/";
    if (strncmp(cursor, middle, sizeof(middle) - 1) != 0) return 0;
    cursor += sizeof(middle) - 1;
    size_t payload = 0;
    while (ticket_char(*cursor) && payload < 512) { ++cursor; ++payload; }
    if (!payload || *cursor++ != '.') return 0;
    size_t mac = 0;
    while (ticket_char(*cursor) && mac < 512) { ++cursor; ++mac; }
    return mac > 0 && strcmp(cursor, "/file.pkg") == 0;
}
