#pragma once

#include <cstddef>
#include <string>

namespace kfc::store_broker {

inline void secure_zero(void *memory, std::size_t size) noexcept {
    auto *bytes = static_cast<volatile unsigned char *>(memory);
    for (std::size_t i = 0; i < size; ++i) bytes[i] = 0;
}

inline void secure_clear(std::string &value) noexcept {
    if (!value.empty()) secure_zero(value.data(), value.size());
    value.clear();
}

struct SensitiveString {
    std::string value;
    SensitiveString() = default;
    ~SensitiveString() { secure_clear(value); }
    SensitiveString(const SensitiveString &) = delete;
    SensitiveString &operator=(const SensitiveString &) = delete;
};

} // namespace kfc::store_broker
