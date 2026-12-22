/* KFC Shop's PS5-local HTTP package handoff. This is a payload, not a title.
 * It remains alive when the KFC Shop title closes while AppInstUtil owns the
 * background HTTP transfer. Only loopback clients and signed-ticket URL shapes
 * are accepted. The HTTP server still verifies tickets and applies rate limits.
 */
#include "url_policy.h"
#include "title_probe.h"
#include "cancel_policy.h"
#include "completion_policy.h"
#include "install_lifecycle.h"

#include <arpa/inet.h>
#include <dlfcn.h>
#include <errno.h>
#include <jansson.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define KFC_HELPER_PORT 19178
#define KFC_HELPER_VERSION 2
#define KFC_STATUS_LAYOUT_VERSION 3
#define KFC_REQUEST_MAX 4096
extern int sceNetInit(void);
extern int sceNetCtlInit(void);
extern int sceUserServiceInitialize(int *);
extern int sceAppInstUtilInitialize(void);
extern int sceAppInstUtilInstallByPackage(const pkg_metadata_t *, pkg_info_t *, playgo_info_t *);
extern int sceAppInstUtilGetInstallStatus(const char *, app_install_status_t *);

static kfc_install_lifecycle_t install_lifecycle;
static int appinst_result;

static int send_all(int fd, const char *bytes, size_t length) {
    while (length) {
        ssize_t sent = send(fd, bytes, length, 0);
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return -1;
        bytes += sent;
        length -= (size_t)sent;
    }
    return 0;
}

static void send_json(int fd, json_t *value) {
    char *encoded = json_dumps(value, JSON_COMPACT | JSON_ENSURE_ASCII);
    if (encoded) {
        (void)send_all(fd, encoded, strlen(encoded));
        (void)send_all(fd, "\n", 1);
        free(encoded);
    }
    json_decref(value);
}

static void error_reply(int fd, const char *message, int code) {
    json_t *reply = json_object();
    json_object_set_new(reply, "ok", json_false());
    json_object_set_new(reply, "error", json_string(message));
    json_object_set_new(reply, "result", json_integer(code));
    send_json(fd, reply);
}

static int read_line(int fd, char *buffer, size_t capacity) {
    size_t used = 0;
    while (used + 1 < capacity) {
        char byte;
        ssize_t got = recv(fd, &byte, 1, 0);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return -1;
        if (byte == '\n') {
            buffer[used] = 0;
            return (int)used;
        }
        if (byte == '\r' || byte == 0) return -1;
        buffer[used++] = byte;
    }
    return -1;
}

static int query_status(app_install_status_t *status) {
    return kfc_install_query_status(&install_lifecycle,
                                    sceAppInstUtilGetInstallStatus, status);
}

static int terminal_status(const char *status) {
    return strcmp(status, "completed") == 0 ||
           strcmp(status, "error") == 0 ||
           strcmp(status, "canceled") == 0 ||
           strcmp(status, "cancelled") == 0;
}

static void handle_client(int fd) {
    char request[KFC_REQUEST_MAX + 1];
    int length = read_line(fd, request, sizeof(request));
    if (length <= 0) return error_reply(fd, "Invalid request", -1);
    json_error_t parse_error;
    json_t *body = json_loadb(request, (size_t)length, JSON_REJECT_DUPLICATES, &parse_error);
    if (!json_is_object(body)) {
        if (body) json_decref(body);
        return error_reply(fd, "Invalid JSON object", -1);
    }
    json_t *operation = json_object_get(body, "op");
    const char *op = json_is_string(operation) ? json_string_value(operation) : "";
    if (strcmp(op, "ping") == 0) {
        json_t *reply = json_object();
        json_object_set_new(reply, "ok", json_boolean(appinst_result == 0));
        json_object_set_new(reply, "version", json_integer(KFC_HELPER_VERSION));
        json_object_set_new(reply, "statusLayoutVersion",
                            json_integer(KFC_STATUS_LAYOUT_VERSION));
        json_object_set_new(reply, "result", json_integer(appinst_result));
        send_json(fd, reply);
    } else if (strcmp(op, "probe_title") == 0) {
        json_t *id_value = json_object_get(body, "titleId");
        json_t *platform_value = json_object_get(body, "platform");
        const char *id = json_is_string(id_value) ? json_string_value(id_value) : NULL;
        const char *platform = json_is_string(platform_value) ?
            json_string_value(platform_value) : NULL;
        if (!id || !platform || json_string_length(id_value) != strlen(id) ||
            json_string_length(platform_value) != strlen(platform) ||
            json_object_size(body) != 3) {
            error_reply(fd, "Invalid title probe request", -1);
        } else {
            struct kfc_title_probe result = kfc_probe_title("", id, platform);
            const char *presence = result.presence == KFC_TITLE_INSTALLED ? "installed" :
                result.presence == KFC_TITLE_ABSENT ? "not_installed" : "unknown";
            json_t *reply = json_object();
            json_object_set_new(reply, "ok", json_true());
            json_object_set_new(reply, "presence", json_string(presence));
            json_object_set_new(reply, "version", json_string(result.version));
            send_json(fd, reply);
        }
    } else if (strcmp(op, "status") == 0) {
        app_install_status_t status;
        int result = query_status(&status);
        json_t *reply = json_object();
        json_object_set_new(reply, "ok", json_boolean(result == 0));
        json_object_set_new(reply, "result", json_integer(result));
        json_object_set_new(reply, "active", json_boolean(install_lifecycle.active != 0));
        json_object_set_new(reply, "cancelPending", json_boolean(install_lifecycle.cancel_pending != 0));
        json_object_set_new(reply, "contentId", json_string(install_lifecycle.current ?
            install_lifecycle.current->info.content_id : ""));
        json_object_set_new(reply, "initResult", json_integer(appinst_result));
        json_object_set_new(reply, "nativeAttemptCount",
                            json_integer(install_lifecycle.native_attempt_count));
        json_object_set_new(reply, "lastNativeResult",
                            json_integer(install_lifecycle.last_native_result));
        json_object_set_new(reply, "lastTerminalPhase",
                            json_string(install_lifecycle.last_terminal_phase));
        if (result == 0) {
            json_object_set_new(reply, "status", json_string(status.status));
            json_object_set_new(reply, "downloadedBytes", json_integer((json_int_t)status.downloaded_size));
            json_object_set_new(reply, "totalBytes", json_integer((json_int_t)status.total_size));
            json_object_set_new(reply, "promoteProgress", json_integer(status.promote_progress));
            json_object_set_new(reply, "copyOnly", json_boolean(status.is_copy_only));
            json_object_set_new(reply, "localCopyPercent", json_integer(status.local_copy_percent));
            json_object_set_new(reply, "errorCode", json_integer(status.error_info.error_code));
        }
        send_json(fd, reply);
    } else if (strcmp(op, "cancel") == 0) {
        json_t *id_value = json_object_get(body, "contentId");
        const char *id = json_is_string(id_value) ? json_string_value(id_value) : NULL;
        app_install_status_t status;
        if (!id || !*id || json_string_length(id_value) >= 48 ||
            json_string_length(id_value) != strlen(id) || json_object_size(body) != 2) {
            error_reply(fd, "Invalid cancellation request", -1);
        } else if (appinst_result != 0 || query_status(&status) != 0 ||
                   install_lifecycle.cancel_pending ||
                   terminal_status(status.status) ||
                   strcmp(status.status, "playable") == 0 ||
                   strcmp(status.status, "installing") == 0 ||
                   strcmp(status.status, "promoting") == 0 ||
                   status.local_copy_percent > 0 ||
                   !install_lifecycle.current ||
                   !kfc_can_cancel_native(install_lifecycle.active,
                                          install_lifecycle.current->info.type,
                                          install_lifecycle.current->before_install,
                                          install_lifecycle.current->expected_content_id,
                                          install_lifecycle.current->info.content_id, id,
                                          status.is_copy_only, status.promote_progress,
                                          status.downloaded_size, status.total_size)) {
            error_reply(fd, "Native cancellation is unavailable for this package", -2);
        } else {
            /* Look up this optional export at run time. A firmware without it
             * must still be able to start the installer helper. */
            typedef int (*cancel_install_fn)(const char *);
            cancel_install_fn cancel_install =
                (cancel_install_fn)dlsym(RTLD_DEFAULT, "sceAppInstUtilCancelInstall");
            void *module = NULL;
            if (!cancel_install) {
                module = dlopen("/system/common/lib/libSceAppInstUtil.sprx",
                                RTLD_NOW | RTLD_NOLOAD);
                if (module) cancel_install =
                    (cancel_install_fn)dlsym(module, "sceAppInstUtilCancelInstall");
            }
            int result = cancel_install ? cancel_install(id) : -3;
            if (module) (void)dlclose(module);
            if (result == 0) install_lifecycle.cancel_pending = 1;
            json_t *reply = json_object();
            json_object_set_new(reply, "ok", json_boolean(result == 0));
            json_object_set_new(reply, "result", json_integer(result));
            json_object_set_new(reply, "nativeCanceled", json_boolean(result == 0));
            if (result != 0)
                json_object_set_new(reply, "error", json_string(result == -3 ?
                    "PS5 firmware has no native cancel function" :
                    "PS5 did not cancel this package"));
            send_json(fd, reply);
        }
    } else if (strcmp(op, "install") == 0) {
        json_t *url_value = json_object_get(body, "url");
        json_t *name_value = json_object_get(body, "contentName");
        json_t *id_value = json_object_get(body, "contentId");
        const char *url = json_is_string(url_value) ? json_string_value(url_value) : NULL;
        const char *name = json_is_string(name_value) ? json_string_value(name_value) : NULL;
        const char *expected = json_is_string(id_value) ? json_string_value(id_value) : NULL;
        if (!url || !kfc_allowed_ticket_url(url) || !name || !*name ||
            json_string_length(name_value) > KFC_NAME_MAX ||
            json_string_length(name_value) != strlen(name) ||
            (id_value && (!expected || json_string_length(id_value) >= 48 ||
                          json_string_length(id_value) != strlen(expected))) ||
            json_object_size(body) != (id_value ? 4U : 3U)) {
            error_reply(fd, "Invalid KFC package ticket or name", -1);
        } else if (appinst_result != 0) {
            error_reply(fd, "PS5 install service unavailable", appinst_result);
        } else {
            enum kfc_title_presence before_install = KFC_TITLE_UNKNOWN;
            const char *verified_expected = "";
            if (expected && *expected) {
                char title_id[10];
                const char *platform;
                if (kfc_cancel_title(expected, title_id, &platform)) {
                    verified_expected = expected;
                    before_install = kfc_probe_title("", title_id, platform).presence;
                }
            }
            char returned_content_id[48];
            int result = kfc_install_submit(&install_lifecycle, url, name,
                                            verified_expected, before_install,
                                            sceAppInstUtilInstallByPackage,
                                            sceAppInstUtilGetInstallStatus,
                                            returned_content_id);
            if (result == -2) {
                error_reply(fd, "A package is already installing", result);
            } else if (result == -3 || result == -4) {
                error_reply(fd, "PS5 install helper has no free request storage", result);
            } else {
                json_t *reply = json_object();
                json_object_set_new(reply, "ok", json_boolean(result == 0));
                json_object_set_new(reply, "result", json_integer(result));
                json_object_set_new(reply, "contentId", json_string(returned_content_id));
                send_json(fd, reply);
            }
        }
    } else {
        error_reply(fd, "Unknown operation", -1);
    }
    json_decref(body);
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);
    (void)sceNetCtlInit();
    int priority = 256;
    (void)sceUserServiceInitialize(&priority);
    (void)sceNetInit();
    appinst_result = sceAppInstUtilInitialize();

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) return 1;
    int reuse = 1;
    (void)setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(KFC_HELPER_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 ||
        listen(listener, 4) != 0) {
        close(listener);
        return 1;
    }
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR) continue;
            break;
        }
        struct timeval timeout = {.tv_sec = 5, .tv_usec = 0};
        (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        (void)setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        handle_client(fd);
        close(fd);
    }
    close(listener);
    return 0;
}
