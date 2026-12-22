#pragma once

#include "../include/session_handoff_protocol.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace kfc::store_broker::resident {

inline bool valid_synthetic_product_id(std::string_view id) {
    constexpr std::string_view prefix = "KF0000-KFCB00000_00-";
    if (id.size() != prefix.size() + 16 ||
        id.substr(0, prefix.size()) != prefix) return false;
    for (char ch : id.substr(prefix.size()))
        if (!((ch >= '0' && ch <= '9') ||
              (ch >= 'A' && ch <= 'F'))) return false;
    return true;
}

// One connection, one helper challenge, one proof attempt. It holds only the
// synthetic ID and challenge; the native action key stays in the resident
// session and is never returned on a public query.
class InstallActionGate {
public:
    InstallActionGate() = default;
    ~InstallActionGate() { clear(); }
    InstallActionGate(const InstallActionGate &) = delete;
    InstallActionGate &operator=(const InstallActionGate &) = delete;

    bool begin(bool installs_enabled, const std::uint8_t key[32],
               std::string_view id, const std::uint8_t challenge[32]) {
        clear();
        if (!installs_enabled || !key || !challenge ||
            !valid_synthetic_product_id(id)) return false;
        std::uint8_t key_nonzero = 0, challenge_nonzero = 0;
        for (unsigned i = 0; i < 32; ++i) {
            key_nonzero |= key[i];
            challenge_nonzero |= challenge[i];
        }
        if (!key_nonzero || !challenge_nonzero) return false;
        std::memcpy(id_.data(), id.data(), id.size());
        std::memcpy(challenge_.data(), challenge, challenge_.size());
        pending_ = true;
        return true;
    }

    bool consume(const std::uint8_t key[32], std::string_view id,
                 const std::uint8_t proof[32]) {
        const bool valid = pending_ && key && proof &&
            id.size() == id_.size() &&
            std::memcmp(id_.data(), id.data(), id_.size()) == 0 &&
            kfc_handoff_verify_install_action_proof(key, id_.data(),
                id_.size(), challenge_.data(), proof);
        clear(); // a failed proof also consumes the challenge
        return valid;
    }

private:
    std::array<char, 36> id_{};
    std::array<std::uint8_t, 32> challenge_{};
    bool pending_ = false;

    void clear() {
        kfc_handoff_scrub(id_.data(), id_.size());
        kfc_handoff_scrub(challenge_.data(), challenge_.size());
        pending_ = false;
    }
};

} // namespace kfc::store_broker::resident
