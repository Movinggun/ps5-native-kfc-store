#pragma once

#include "../include/session_handoff_protocol.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <span>

namespace kfc::store_broker::resident {

struct DeviceInstallEnableContext {
    bool build_opted_in = false;
    bool shape_mode_opted_in = false;
    bool paired_session = false;
    bool session_authenticated = false;
    bool already_enabled = false;
    std::uint8_t mode = 0;
};

// This is only the helper's private feature gate. The caller must establish
// active Store identity and a working native confirmation path independently.
// The helper never accepts a Store JS marker, bearer, or package URL here.
class DeviceInstallEnableGate final {
public:
    DeviceInstallEnableGate() = default;
    ~DeviceInstallEnableGate() { clear(); }
    DeviceInstallEnableGate(const DeviceInstallEnableGate &) = delete;
    DeviceInstallEnableGate &operator=(const DeviceInstallEnableGate &) = delete;

    static bool valid_mode(const DeviceInstallEnableContext &context,
        std::span<const std::uint8_t, 32> digest) {
        static constexpr std::array<std::uint8_t, 32> ota_digest = {
            0x88, 0xde, 0xdc, 0xf2, 0x3c, 0x9a, 0xd6, 0x01,
            0xa6, 0x5b, 0xa4, 0xe7, 0xaa, 0xbc, 0xee, 0x8b,
            0x10, 0xad, 0x5c, 0x1a, 0xbe, 0xf0, 0x75, 0x1d,
            0xba, 0x48, 0x26, 0x1e, 0x53, 0x4f, 0x31, 0xfb};
        std::uint8_t difference = 0, any = 0;
        for (unsigned i = 0; i < 32; ++i) {
            difference |= digest[i] ^ ota_digest[i];
            any |= digest[i];
        }
        return context.mode == KFC_DEVICE_INSTALL_MODE_EXACT_HBC
            ? difference == 0
            : context.mode == KFC_DEVICE_INSTALL_MODE_SHAPE_AND_NATIVE_CONFIRM &&
              context.shape_mode_opted_in && any == 0;
    }

    bool begin(const DeviceInstallEnableContext &context,
        std::span<const std::uint8_t, 32> nonce,
        std::span<const std::uint8_t, 32> digest,
        std::span<const std::uint8_t, 32> challenge) {
        if (begun_ || consumed_ || !context.build_opted_in ||
            !context.paired_session || !context.session_authenticated ||
            context.already_enabled || !valid_mode(context, digest)) return false;
        std::uint8_t challenge_any = 0;
        for (std::uint8_t ch : challenge) challenge_any |= ch;
        if (!challenge_any) return false;
        kfc_handoff_device_install_action_key(nonce.data(), key_.data());
        std::uint8_t key_any = 0;
        for (std::uint8_t ch : key_) key_any |= ch;
        if (!key_any) { clear(); return false; }
        std::memcpy(challenge_.data(), challenge.data(), 32);
        std::memcpy(digest_.data(), digest.data(), 32);
        mode_ = context.mode;
        begun_ = true;
        return true;
    }

    bool complete(std::span<const std::uint8_t, 32> proof,
                  std::array<std::uint8_t, 32> &action_key_out) {
        kfc_handoff_scrub(action_key_out.data(), action_key_out.size());
        if (!begun_ || consumed_) return false;
        const bool valid = kfc_handoff_verify_device_install_enable_proof(
            key_.data(), challenge_.data(), mode_, digest_.data(),
            proof.data()) != 0;
        if (valid) std::memcpy(action_key_out.data(), key_.data(), 32);
        clear();
        consumed_ = true;
        return valid;
    }

private:
    void clear() {
        kfc_handoff_scrub(key_.data(), key_.size());
        kfc_handoff_scrub(challenge_.data(), challenge_.size());
        kfc_handoff_scrub(digest_.data(), digest_.size());
        mode_ = 0;
        begun_ = false;
    }
    std::array<std::uint8_t, 32> key_{};
    std::array<std::uint8_t, 32> challenge_{};
    std::array<std::uint8_t, 32> digest_{};
    std::uint8_t mode_ = 0;
    bool begun_ = false;
    bool consumed_ = false;
};

} // namespace kfc::store_broker::resident
