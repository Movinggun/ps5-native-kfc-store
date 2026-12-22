#include "title_probe.h"

#include <errno.h>
#include <fcntl.h>
#include <jansson.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define KFC_METADATA_MAX (64 * 1024)

static int valid_title(const char *id, const char *platform) {
    if (!id || !platform) return 0;
    const char *prefix = strcmp(platform, "PS5") == 0 ? "PPSA" :
                         strcmp(platform, "PS4") == 0 ? "CUSA" : NULL;
    if (!prefix || strlen(id) != 9 || strncmp(id, prefix, 4) != 0)
        return 0;
    for (int i = 4; i < 9; i++)
        if (id[i] < '0' || id[i] > '9') return 0;
    return 1;
}

static int version_parts(const char *version, unsigned parts[3]) {
    memset(parts, 0, sizeof(unsigned) * 3);
    if (*version == 'v' || *version == 'V') version++;
    int count = 0;
    while (*version && count < 3) {
        unsigned value = 0;
        int digits = 0;
        while (*version >= '0' && *version <= '9') {
            if (++digits > 3) return 0;
            value = value * 10 + (unsigned)(*version++ - '0');
        }
        if (!digits) return 0;
        parts[count++] = value;
        if (!*version) break;
        if (*version++ != '.' || !*version) return 0;
    }
    return count > 0 && !*version;
}

static int newer(const char *candidate, const char *current) {
    unsigned a[3], b[3];
    if (!version_parts(candidate, a) || !version_parts(current, b)) return 0;
    for (int i = 0; i < 3; i++)
        if (a[i] != b[i]) return a[i] > b[i];
    return 0;
}

static int read_file(const char *path, unsigned char *bytes, size_t *size) {
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return errno == ENOENT ? 0 : -1;
    struct stat info;
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0 ||
        info.st_size > KFC_METADATA_MAX) {
        close(fd);
        return -1;
    }
    size_t needed = (size_t)info.st_size;
    if (needed > KFC_METADATA_MAX) { close(fd); return -1; }
    size_t offset = 0;
    while (offset < needed) {
        size_t remaining = needed - offset;
        size_t chunk = remaining < 4096 ? remaining : 4096;
        ssize_t count = read(fd, bytes + offset, chunk);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) { close(fd); return -1; }
        offset += (size_t)count;
    }
    close(fd);
    *size = needed;
    return 1;
}

static int nonempty_file(const char *path) {
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return errno == ENOENT ? 0 : -1;
    struct stat info;
    int good = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_size > 0;
    close(fd);
    return good ? 1 : -1;
}

static int copy_bounded(char *out, size_t cap, const char *value, size_t size) {
    if (!value || size == 0 || size >= cap || memchr(value, 0, size)) return 0;
    memcpy(out, value, size);
    out[size] = 0;
    unsigned parts[3];
    return version_parts(out, parts);
}

static int json_version(const unsigned char *bytes, size_t size,
                        const char *title_id, char version[32]) {
    json_error_t error;
    json_t *root = json_loadb((const char *)bytes, size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root) json_decref(root);
        return 0;
    }
    json_t *embedded = json_object_get(root, "titleId");
    json_t *value = json_object_get(root, "contentVersion");
    if (!json_is_string(value)) value = json_object_get(root, "appVersion");
    int good = (!json_is_string(embedded) ||
                strcmp(json_string_value(embedded), title_id) == 0) &&
               json_is_string(value) &&
               copy_bounded(version, 32, json_string_value(value),
                            json_string_length(value));
    json_decref(root);
    return good;
}

static uint16_t le16(const unsigned char *p) {
    return (uint16_t)(p[0] | (uint16_t)p[1] << 8);
}

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int sfo_value(const unsigned char *bytes, size_t size,
                     const char *key, char *out, size_t cap) {
    if (size < 20 || memcmp(bytes, "\0PSF", 4) != 0) return 0;
    size_t keys = le32(bytes + 8), values = le32(bytes + 12);
    size_t count = le32(bytes + 16);
    if (keys >= size || values >= size || count > 1024 ||
        count > (size - 20) / 16) return 0;
    for (size_t i = 0; i < count; i++) {
        const unsigned char *entry = bytes + 20 + i * 16;
        size_t key_at = keys + le16(entry);
        size_t value_at = values + le32(entry + 12);
        size_t value_size = le32(entry + 4);
        if (key_at >= size || value_at > size || value_size > size - value_at)
            continue;
        const unsigned char *end = memchr(bytes + key_at, 0, size - key_at);
        if (!end || (size_t)(end - (bytes + key_at)) != strlen(key) ||
            memcmp(bytes + key_at, key, strlen(key)) != 0) continue;
        const unsigned char *nul = memchr(bytes + value_at, 0, value_size);
        size_t length = nul ? (size_t)(nul - (bytes + value_at)) : value_size;
        if (!length || length >= cap) return 0;
        memcpy(out, bytes + value_at, length);
        out[length] = 0;
        return 1;
    }
    return 0;
}

static int sfo_version(const unsigned char *bytes, size_t size,
                       const char *title_id, char version[32]) {
    char embedded[16] = {0};
    if (sfo_value(bytes, size, "TITLE_ID", embedded, sizeof(embedded)) &&
        strcmp(embedded, title_id) != 0) return 0;
    if (!sfo_value(bytes, size, "APP_VER", version, 32) &&
        !sfo_value(bytes, size, "VERSION", version, 32)) return 0;
    unsigned parts[3];
    return version_parts(version, parts);
}

static int metadata_version(const char *path, const char *title_id, int ps5,
                            char version[32]) {
    unsigned char bytes[KFC_METADATA_MAX];
    size_t size = 0;
    int read = read_file(path, bytes, &size);
    if (read != 1) return read;
    return (ps5 ? json_version(bytes, size, title_id, version) :
                  sfo_version(bytes, size, title_id, version)) ? 1 : -1;
}

static int format_path(char path[256], const char *root,
                       const char *base, const char *id, const char *suffix) {
    int length = snprintf(path, 256, "%s%s/%s/%s", root, base, id, suffix);
    return length > 0 && length < 256;
}

struct kfc_title_probe kfc_probe_title(const char *root_prefix,
                                       const char *title_id,
                                       const char *platform) {
    struct kfc_title_probe result = {KFC_TITLE_UNKNOWN, {0}};
    if (!root_prefix || !valid_title(title_id, platform)) return result;
    int ps5 = strcmp(platform, "PS5") == 0;
    const char *suffix = ps5 ? "param.json" : "param.sfo";
    const char *bases[] = {"/user/app", "/system_ex/app",
                           "/mnt/ext0/user/app", "/mnt/ext1/user/app"};
    int saw_base = 0, read_error = 0, readable_root = 0;
    char path[256], version[32];
    for (size_t i = 0; i < sizeof(bases) / sizeof(bases[0]); i++) {
        int length = snprintf(path, sizeof(path), "%s%s", root_prefix, bases[i]);
        struct stat directory;
        if (length > 0 && length < (int)sizeof(path) &&
            stat(path, &directory) == 0 && S_ISDIR(directory.st_mode))
            readable_root = 1;
        if (!format_path(path, root_prefix, bases[i], title_id,
                         ps5 ? "sce_sys/param.json" : "sce_sys/param.sfo"))
            return result;
        int state = metadata_version(path, title_id, ps5, version);
        if (state == 1) {
            saw_base = 1;
            if (!result.version[0] || newer(version, result.version))
                strcpy(result.version, version);
        } else if (state < 0) read_error = 1;
        if (!format_path(path, root_prefix, bases[i], title_id, "app.pkg"))
            return result;
        state = nonempty_file(path);
        if (state == 1) saw_base = 1;
        else if (state < 0) read_error = 1;
    }
    if (!saw_base) {
        if (!read_error && readable_root) result.presence = KFC_TITLE_ABSENT;
        return result;
    }
    if (read_error || !result.version[0]) return result;
    const char *patches[] = {
        "/user/patch", "/user/patch0", "/system_data/priv/appmeta",
        "/system_data/priv/appmeta/external", "/user/appmeta"
    };
    const char *patch_suffixes[] = {
        "sce_sys/", "", "", "patch/"
    };
    for (size_t i = 0; i < sizeof(patches) / sizeof(patches[0]); i++) {
        for (size_t j = 0; j < sizeof(patch_suffixes) / sizeof(patch_suffixes[0]); j++) {
            int length = snprintf(path, sizeof(path), "%s%s/%s/%s%s",
                                  root_prefix, patches[i], title_id,
                                  patch_suffixes[j], suffix);
            if (length <= 0 || length >= (int)sizeof(path)) return result;
            int state = metadata_version(path, title_id, ps5, version);
            if (state < 0) return result;
            if (state == 1 && newer(version, result.version))
                strcpy(result.version, version);
        }
    }
    result.presence = KFC_TITLE_INSTALLED;
    return result;
}
