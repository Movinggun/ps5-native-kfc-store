#include "session_handoff_protocol.h"
#include "../../kfc-shop/native/self-updater/self_update_sha256.h"

#include <string.h>

enum { slot_prefix_size = sizeof("KFC_STORE_HELPER_NONCE_V1:") - 1 };

void kfc_handoff_scrub(void *data, size_t size) {
    volatile uint8_t *bytes = (volatile uint8_t *)data;
    while (size--) *bytes++ = 0;
}

static int nonzero(const uint8_t *data, size_t size) {
    uint8_t any = 0;
    for (size_t i = 0; i < size; ++i) any |= data[i];
    return any != 0;
}

static int digit(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

int kfc_handoff_patch_elf_nonce(uint8_t *elf, size_t size,
                                const uint8_t nonce[32]) {
    static const char marker[] = KFC_HANDOFF_NONCE_SLOT;
    if (!elf || !nonce || size < sizeof(marker) - 1 ||
        size > KFC_HANDOFF_MAX_ELF_BYTES ||
        memcmp(elf, "\177ELF", 4) != 0 || !nonzero(nonce, 32)) return 0;
    size_t found = size;
    for (size_t i = 0; i + sizeof(marker) - 1 <= size; ++i) {
        if (elf[i] != (uint8_t)marker[0] ||
            memcmp(elf + i, marker, sizeof(marker) - 1) != 0) continue;
        if (found != size) return 0;
        found = i;
    }
    if (found == size) return 0;
    static const char hex[] = "0123456789abcdef";
    uint8_t *slot = elf + found + slot_prefix_size;
    for (size_t i = 0; i < 32; ++i) {
        slot[i * 2] = (uint8_t)hex[nonce[i] >> 4];
        slot[i * 2 + 1] = (uint8_t)hex[nonce[i] & 15];
    }
    return 1;
}

int kfc_handoff_read_nonce_slot(const char *slot, uint8_t nonce[32]) {
    static const char prefix[] = "KFC_STORE_HELPER_NONCE_V1:";
    if (!slot || !nonce || memcmp(slot, prefix, sizeof(prefix) - 1) != 0 ||
        memcmp(slot + slot_prefix_size + 64, ":END", 4) != 0) return 0;
    uint8_t parsed[32] = {};
    for (size_t i = 0; i < 32; ++i) {
        const int high = digit(slot[slot_prefix_size + i * 2]);
        const int low = digit(slot[slot_prefix_size + i * 2 + 1]);
        if (high < 0 || low < 0) { kfc_handoff_scrub(parsed, sizeof(parsed)); return 0; }
        parsed[i] = (uint8_t)((high << 4) | low);
    }
    if (!nonzero(parsed, sizeof(parsed))) {
        kfc_handoff_scrub(parsed, sizeof(parsed));
        return 0;
    }
    memcpy(nonce, parsed, sizeof(parsed));
    kfc_handoff_scrub(parsed, sizeof(parsed));
    return 1;
}

int kfc_handoff_patch_elf_action_key(uint8_t *elf, size_t size,
                                     const uint8_t action_key[32]) {
    static const char marker[] = KFC_HANDOFF_SHELL_ACTION_SLOT;
    enum { prefix_size = sizeof("KFC_STORE_SHELL_ACTION_V1:") - 1 };
    if (!elf || !action_key || size < sizeof(marker) - 1 ||
        size > KFC_HANDOFF_MAX_ELF_BYTES ||
        memcmp(elf, "\177ELF", 4) != 0 || !nonzero(action_key, 32)) return 0;
    size_t found = size;
    for (size_t i = 0; i + sizeof(marker) - 1 <= size; ++i) {
        if (elf[i] != (uint8_t)marker[0] ||
            memcmp(elf + i, marker, sizeof(marker) - 1) != 0) continue;
        if (found != size) return 0;
        found = i;
    }
    if (found == size) return 0;
    static const char hex[] = "0123456789abcdef";
    uint8_t *slot = elf + found + prefix_size;
    for (size_t i = 0; i < 32; ++i) {
        slot[i * 2] = (uint8_t)hex[action_key[i] >> 4];
        slot[i * 2 + 1] = (uint8_t)hex[action_key[i] & 15];
    }
    return 1;
}

int kfc_handoff_read_action_key_slot(const char *slot, uint8_t action_key[32]) {
    static const char prefix[] = "KFC_STORE_SHELL_ACTION_V1:";
    enum { prefix_size = sizeof(prefix) - 1 };
    if (!slot || !action_key ||
        memcmp(slot, prefix, prefix_size) != 0 ||
        memcmp(slot + prefix_size + 64, ":END", 4) != 0) return 0;
    uint8_t parsed[32] = {};
    for (size_t i = 0; i < 32; ++i) {
        const int high = digit(slot[prefix_size + i * 2]);
        const int low = digit(slot[prefix_size + i * 2 + 1]);
        if (high < 0 || low < 0) {
            kfc_handoff_scrub(parsed, sizeof(parsed));
            return 0;
        }
        parsed[i] = (uint8_t)((high << 4) | low);
    }
    if (!nonzero(parsed, sizeof(parsed))) {
        kfc_handoff_scrub(parsed, sizeof(parsed));
        return 0;
    }
    memcpy(action_key, parsed, sizeof(parsed));
    kfc_handoff_scrub(parsed, sizeof(parsed));
    return 1;
}

static void hmac_sha256(const uint8_t key[32], const uint8_t *message,
                        size_t length, uint8_t out[32]) {
    uint8_t inner_key[64], outer_key[64], inner_digest[32];
    self_update_sha256 state;
    for (size_t i = 0; i < 64; ++i) {
        const uint8_t ch = i < 32 ? key[i] : 0;
        inner_key[i] = ch ^ 0x36;
        outer_key[i] = ch ^ 0x5c;
    }
    self_update_sha256_start(&state);
    self_update_sha256_add(&state, inner_key, sizeof(inner_key));
    self_update_sha256_add(&state, message, length);
    self_update_sha256_finish(&state, inner_digest);
    self_update_sha256_start(&state);
    self_update_sha256_add(&state, outer_key, sizeof(outer_key));
    self_update_sha256_add(&state, inner_digest, sizeof(inner_digest));
    self_update_sha256_finish(&state, out);
    kfc_handoff_scrub(&state, sizeof(state));
    kfc_handoff_scrub(inner_key, sizeof(inner_key));
    kfc_handoff_scrub(outer_key, sizeof(outer_key));
    kfc_handoff_scrub(inner_digest, sizeof(inner_digest));
}

static int equal32(const uint8_t *a, const uint8_t *b) {
    uint8_t difference = 0;
    for (size_t i = 0; i < 32; ++i) difference |= a[i] ^ b[i];
    return difference == 0;
}

void kfc_handoff_server_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    uint8_t out[32]) {
    if (!out) return;
    if (!nonce || !client_challenge || !helper_challenge) {
        kfc_handoff_scrub(out, 32);
        return;
    }
    static const char domain[] = "KFC-STORE-HELPER-SERVER-V1";
    uint8_t message[sizeof(domain) - 1 + 64];
    memcpy(message, domain, sizeof(domain) - 1);
    memcpy(message + sizeof(domain) - 1, client_challenge, 32);
    memcpy(message + sizeof(domain) - 1 + 32, helper_challenge, 32);
    hmac_sha256(nonce, message, sizeof(message), out);
    kfc_handoff_scrub(message, sizeof(message));
}

int kfc_handoff_verify_server_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    const uint8_t proof[32]) {
    if (!nonce || !client_challenge || !helper_challenge || !proof) return 0;
    uint8_t expected[32];
    kfc_handoff_server_proof(nonce, client_challenge, helper_challenge, expected);
    const int match = equal32(expected, proof);
    kfc_handoff_scrub(expected, sizeof(expected));
    return match;
}

int kfc_handoff_bind_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    const char *origin, size_t origin_size, const char *bearer,
    size_t bearer_size, uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-HELPER-BIND-V1";
    if (out) kfc_handoff_scrub(out, 32);
    if (!nonce || !client_challenge || !helper_challenge || !origin ||
        !bearer || !out || !origin_size || origin_size > 255 ||
        bearer_size < 20 || bearer_size > 256 ||
        memchr(origin, 0, origin_size) || memchr(bearer, 0, bearer_size)) return 0;
    uint8_t message[sizeof(domain) - 1 + 64 + 2 + 255 + 2 + 256];
    size_t used = 0;
    memcpy(message + used, domain, sizeof(domain) - 1); used += sizeof(domain) - 1;
    memcpy(message + used, client_challenge, 32); used += 32;
    memcpy(message + used, helper_challenge, 32); used += 32;
    message[used++] = (uint8_t)(origin_size >> 8);
    message[used++] = (uint8_t)origin_size;
    memcpy(message + used, origin, origin_size); used += origin_size;
    message[used++] = (uint8_t)(bearer_size >> 8);
    message[used++] = (uint8_t)bearer_size;
    memcpy(message + used, bearer, bearer_size); used += bearer_size;
    hmac_sha256(nonce, message, used, out);
    kfc_handoff_scrub(message, sizeof(message));
    return 1;
}

int kfc_handoff_verify_bind_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    const char *origin, size_t origin_size, const char *bearer,
    size_t bearer_size, const uint8_t proof[32]) {
    uint8_t expected[32];
    if (!proof || !kfc_handoff_bind_proof(nonce, client_challenge,
            helper_challenge, origin, origin_size, bearer, bearer_size,
            expected)) return 0;
    const int match = equal32(expected, proof);
    kfc_handoff_scrub(expected, sizeof(expected));
    return match;
}

void kfc_handoff_install_enable_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-HELPER-INSTALL-ENABLE-V1";
    if (!out) return;
    if (!nonce || !client_challenge || !helper_challenge) {
        kfc_handoff_scrub(out, 32);
        return;
    }
    uint8_t message[sizeof(domain) - 1 + 64];
    memcpy(message, domain, sizeof(domain) - 1);
    memcpy(message + sizeof(domain) - 1, client_challenge, 32);
    memcpy(message + sizeof(domain) - 1 + 32, helper_challenge, 32);
    hmac_sha256(nonce, message, sizeof(message), out);
    kfc_handoff_scrub(message, sizeof(message));
}

int kfc_handoff_verify_install_enable_proof(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    const uint8_t proof[32]) {
    if (!nonce || !client_challenge || !helper_challenge || !proof) return 0;
    uint8_t expected[32];
    kfc_handoff_install_enable_proof(nonce, client_challenge,
                                     helper_challenge, expected);
    const int match = equal32(expected, proof);
    kfc_handoff_scrub(expected, sizeof(expected));
    return match;
}

void kfc_handoff_install_action_key(const uint8_t nonce[32],
    const uint8_t client_challenge[32], const uint8_t helper_challenge[32],
    uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-HELPER-INSTALL-KEY-V1";
    if (!out) return;
    if (!nonce || !client_challenge || !helper_challenge) {
        kfc_handoff_scrub(out, 32);
        return;
    }
    uint8_t message[sizeof(domain) - 1 + 64];
    memcpy(message, domain, sizeof(domain) - 1);
    memcpy(message + sizeof(domain) - 1, client_challenge, 32);
    memcpy(message + sizeof(domain) - 1 + 32, helper_challenge, 32);
    hmac_sha256(nonce, message, sizeof(message), out);
    kfc_handoff_scrub(message, sizeof(message));
}

void kfc_handoff_device_install_action_key(const uint8_t nonce[32],
    uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-DEVICE-INSTALL-KEY-V1";
    if (!out) return;
    kfc_handoff_scrub(out, 32);
    if (!nonce || !nonzero(nonce, 32)) return;
    hmac_sha256(nonce, (const uint8_t *)domain, sizeof(domain) - 1, out);
}

int kfc_handoff_device_install_enable_proof(const uint8_t key[32],
    const uint8_t challenge[32], uint8_t mode, const uint8_t digest[32],
    uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-DEVICE-INSTALL-ENABLE-V1";
    if (out) kfc_handoff_scrub(out, 32);
    if (!key || !challenge || !digest || !out ||
        (mode != KFC_DEVICE_INSTALL_MODE_EXACT_HBC &&
         mode != KFC_DEVICE_INSTALL_MODE_SHAPE_AND_NATIVE_CONFIRM) ||
        !nonzero(key, 32) || !nonzero(challenge, 32) ||
        (mode == KFC_DEVICE_INSTALL_MODE_EXACT_HBC &&
         !nonzero(digest, 32))) return 0;
    uint8_t message[sizeof(domain) - 1 + 65];
    memcpy(message, domain, sizeof(domain) - 1);
    message[sizeof(domain) - 1] = mode;
    memcpy(message + sizeof(domain), challenge, 32);
    memcpy(message + sizeof(domain) + 32, digest, 32);
    hmac_sha256(key, message, sizeof(message), out);
    kfc_handoff_scrub(message, sizeof(message));
    return 1;
}

int kfc_handoff_verify_device_install_enable_proof(const uint8_t key[32],
    const uint8_t challenge[32], uint8_t mode, const uint8_t digest[32],
    const uint8_t proof[32]) {
    uint8_t expected[32];
    if (!proof || !kfc_handoff_device_install_enable_proof(
            key, challenge, mode, digest, expected)) return 0;
    const int match = equal32(expected, proof);
    kfc_handoff_scrub(expected, sizeof(expected));
    return match;
}

int kfc_handoff_install_action_proof(const uint8_t key[32],
    const char *id, size_t id_size, const uint8_t challenge[32],
    uint8_t out[32]) {
    static const char domain[] = "KFC-STORE-HELPER-INSTALL-ACTION-V1";
    if (out) kfc_handoff_scrub(out, 32);
    if (!key || !id || !challenge || !out || id_size != 36 ||
        memchr(id, 0, id_size) || !nonzero(key, 32) ||
        !nonzero(challenge, 32)) return 0;
    uint8_t message[sizeof(domain) - 1 + 36 + 32];
    memcpy(message, domain, sizeof(domain) - 1);
    memcpy(message + sizeof(domain) - 1, id, id_size);
    memcpy(message + sizeof(domain) - 1 + id_size, challenge, 32);
    hmac_sha256(key, message, sizeof(message), out);
    kfc_handoff_scrub(message, sizeof(message));
    return 1;
}

int kfc_handoff_verify_install_action_proof(const uint8_t key[32],
    const char *id, size_t id_size, const uint8_t challenge[32],
    const uint8_t proof[32]) {
    uint8_t expected[32];
    if (!proof || !kfc_handoff_install_action_proof(key, id, id_size,
                                                     challenge, expected))
        return 0;
    const int match = equal32(expected, proof);
    kfc_handoff_scrub(expected, sizeof(expected));
    return match;
}
