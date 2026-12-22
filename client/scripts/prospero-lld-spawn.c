/*
 * Windows host shim for large PS5 links. The SDK's prospero-lld.exe uses
 * system(), which invokes cmd.exe and hits its 8191-character command limit.
 * Keep the SDK linker arguments, but spawn ld.lld directly so Windows' much
 * larger CreateProcess command line limit applies.
 */
#include <errno.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *sdk = getenv("PS5_PAYLOAD_SDK");
    if (!sdk || !*sdk) {
        fputs("PS5_PAYLOAD_SDK is not set\n", stderr);
        return 1;
    }

    const char *suffix = "/ldscripts/elf_x86_64.x";
    char *script = malloc(strlen(sdk) + strlen(suffix) + 1);
    char **args = calloc((size_t)argc + 10, sizeof(*args));
    if (!script || !args) {
        fputs("Out of memory\n", stderr);
        free(script);
        free(args);
        return 1;
    }
    sprintf(script, "%s%s", sdk, suffix);

    int n = 0;
    args[n++] = "ld.lld.exe";
    args[n++] = "-m";
    args[n++] = "elf_x86_64";
    args[n++] = "-pie";
    args[n++] = "--eh-frame-hdr";
    args[n++] = "-z";
    args[n++] = "max-page-size=0x4000";
    args[n++] = "-T";
    args[n++] = script;
    for (int i = 1; i < argc; ++i) args[n++] = argv[i];
    args[n] = NULL;

    int result = _spawnvp(_P_WAIT, args[0], (const char *const *)args);
    if (result == -1) {
        fprintf(stderr, "Could not launch ld.lld.exe: %s\n", strerror(errno));
        result = 1;
    }
    free(args);
    free(script);
    return result;
}
