#ifndef KFC_STORE_SESSION_HANDOFF_PROTOCOL_H
#define KFC_STORE_SESSION_HANDOFF_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KFC_HANDOFF_NONCE_BYTES 32
#define KFC_HANDOFF_PROOF_BYTES 32
#define KFC_HANDOFF_MAX_ELF_BYTES (32u * 1024u * 1024u)
#define KFC_DEVICE_INSTALL_MODE_EXACT_HBC 1u
#define KFC_DEVICE_INSTALL_MODE_SHAPE_AND_NATIVE_CONFIRM 2u

/* The future helper embeds exactly one writable-at-launch marker in its ELF.
 * The KFC app verifies the pristine ELF digest before replacing its 64 zero
 * hex characters with a freshly generated 32-byte nonce. */
#define KFC_HANDOFF_NONCE_SLOT \
    "KFC_STORE_HELPER_NONCE_V1:" \
    "0000000000000000000000000000000000000000000000000000000000000000" \
    ":END"

/* A future KFC app launch can deliver the per-session action key inside the
 * verified ShellUI bridge ELF before it is sent to the local ELF loader.
 * The bridge must copy the key into native memory and scrub this mutable slot
 * immediately after startup. This marker is never placed in Store JavaScript. */
#define KFC_HANDOFF_SHELL_ACTION_SLOT \
    "KFC_STORE_SHELL_ACTION_V1:" \
    "0000000000000000000000000000000000000000000000000000000000000000" \
    ":END"

int kfc_handoff_patch_elf_nonce(uint8_t *elf, size_t elf_size,
                                const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES]);
int kfc_handoff_read_nonce_slot(const char *slot,
                                uint8_t nonce[KFC_HANDOFF_NONCE_BYTES]);
int kfc_handoff_patch_elf_action_key(uint8_t *elf, size_t elf_size,
    const uint8_t action_key[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_read_action_key_slot(const char *slot,
    uint8_t action_key[KFC_HANDOFF_PROOF_BYTES]);

/* The app sends a fresh client challenge. The helper responds with its own
 * challenge and server proof. Only after verifying that proof may the app
 * send an origin-bound bearer. Both sides MAC the bind message. */
void kfc_handoff_server_proof(const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_verify_server_proof(const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t proof[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_bind_proof(const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    const char *origin, size_t origin_size,
    const char *bearer, size_t bearer_size,
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_verify_bind_proof(const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    const char *origin, size_t origin_size,
    const char *bearer, size_t bearer_size,
    const uint8_t proof[KFC_HANDOFF_PROOF_BYTES]);

/* A separate authenticated per-launch feature gate. The app never sends this
 * proof during read-only Store integration. It cannot be forged from a bind
 * proof because the HMAC domain is different. */
void kfc_handoff_install_enable_proof(
    const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_verify_install_enable_proof(
    const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t proof[KFC_HANDOFF_PROOF_BYTES]);

/* The install caller also needs a separate per-launch native capability. The
 * helper sends a fresh challenge for each exact synthetic product ID. The
 * capability must reach a trusted ShellUI native client before installs can
 * be enabled; it is never returned by the public projection/status socket. */
void kfc_handoff_install_action_key(
    const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t client_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
/* ShellUI can launch the helper itself and derive a distinct native-only
 * action key from that fresh launch nonce. This does not enable installs;
 * the active Store renderer and exact CTA must still be proven separately. */
void kfc_handoff_device_install_action_key(
    const uint8_t nonce[KFC_HANDOFF_NONCE_BYTES],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
/* Separate one-use feature-enable proof for an app-free helper launch.
 * The caller must independently verify the active OTA HBC and native consent
 * path before sending this proof. The scoped pairing bearer is not sent. */
int kfc_handoff_device_install_enable_proof(
    const uint8_t action_key[KFC_HANDOFF_PROOF_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t gate_mode,
    const uint8_t active_hbc_sha256[32],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_verify_device_install_enable_proof(
    const uint8_t action_key[KFC_HANDOFF_PROOF_BYTES],
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t gate_mode,
    const uint8_t active_hbc_sha256[32],
    const uint8_t proof[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_install_action_proof(
    const uint8_t action_key[KFC_HANDOFF_PROOF_BYTES],
    const char *synthetic_id, size_t id_size,
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    uint8_t out[KFC_HANDOFF_PROOF_BYTES]);
int kfc_handoff_verify_install_action_proof(
    const uint8_t action_key[KFC_HANDOFF_PROOF_BYTES],
    const char *synthetic_id, size_t id_size,
    const uint8_t helper_challenge[KFC_HANDOFF_NONCE_BYTES],
    const uint8_t proof[KFC_HANDOFF_PROOF_BYTES]);

void kfc_handoff_scrub(void *data, size_t size);

#ifdef __cplusplus
}
#endif
#endif
