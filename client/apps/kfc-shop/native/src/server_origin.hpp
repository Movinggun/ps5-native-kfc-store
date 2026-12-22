#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

namespace kfc {

// LAN builds use the NAS-hosted server. A distributable build overrides
// these independently with a reachable HTTPS origin at compile time. App
// updates stay on the pinned KFC origin when a user chooses another store.
#ifndef KFC_DEFAULT_STORE_ORIGIN
#define KFC_DEFAULT_STORE_ORIGIN "http://127.0.0.1:4178"
#endif
#ifndef KFC_FIXED_UPDATE_ORIGIN
#define KFC_FIXED_UPDATE_ORIGIN "http://127.0.0.1:4178"
#endif
inline constexpr std::string_view default_store_origin = KFC_DEFAULT_STORE_ORIGIN;
inline constexpr std::string_view fixed_update_origin = KFC_FIXED_UPDATE_ORIGIN;
// Version-1 sessions predate server selection and belonged to this LAN host.
inline constexpr std::string_view legacy_default_store_origin = "http://127.0.0.1:4178";

inline std::string normalize_store_origin(std::string_view input) {
    while (!input.empty() && (input.front() == ' ' || input.front() == '\t'))
        input.remove_prefix(1);
    while (!input.empty() && (input.back() == ' ' || input.back() == '\t'))
        input.remove_suffix(1);
    while (!input.empty() && input.back() == '/') input.remove_suffix(1);
    if (input.size() < 8 || input.size() > 255) return {};
    const bool http = input.starts_with("http://");
    const bool https = input.starts_with("https://");
    if (!http && !https) return {};
    const std::string_view authority = input.substr(http ? 7 : 8);
    if (authority.empty() || authority.size() > 253) return {};
    for (const unsigned char c : authority)
        if (c <= 0x20 || c >= 0x7f || c == '/' || c == '\\' || c == '?' ||
            c == '#' || c == '@' || c == '%') return {};

    std::string_view host = authority;
    std::string_view port;
    if (host.front() == '[') {
        const auto end = host.find(']');
        if (end == std::string_view::npos || end < 2) return {};
        const auto remainder = host.substr(end + 1);
        if (!remainder.empty()) {
            if (remainder.front() != ':') return {};
            port = remainder.substr(1);
            if (port.empty()) return {};
        }
        host = host.substr(1, end - 1);
        if (host.find(':') == std::string_view::npos) return {};
        for (const unsigned char c : host)
            if (!std::isxdigit(c) && c != ':' && c != '.') return {};
    } else {
        const auto colon = host.find(':');
        if (colon != std::string_view::npos) {
            port = host.substr(colon + 1);
            host = host.substr(0, colon);
        }
        if (host.empty() || host.front() == '.' || host.back() == '.' ||
            host.front() == '-' || host.back() == '-' ||
            host.find("..") != std::string_view::npos) return {};
        for (const unsigned char c : host)
            if (!std::isalnum(c) && c != '.' && c != '-') return {};
    }
    if (host.empty()) return {};
    if (authority.find(':') != std::string_view::npos && port.empty() &&
        authority.front() != '[') return {};
    if (!port.empty()) {
        if (port.size() > 5) return {};
        unsigned number = 0;
        for (const unsigned char c : port) {
            if (!std::isdigit(c)) return {};
            number = number * 10 + (c - '0');
            if (number > 65535) return {};
        }
        if (number == 0) return {};
    }
    return std::string(input);
}

inline std::string resolve_origin_url(std::string_view origin, std::string_view value) {
    if (value.empty()) return {};
    if (value.front() == '/' && (value.size() == 1 || value[1] != '/'))
        return std::string(origin) + std::string(value);
    if (value.size() > origin.size() && value.substr(0, origin.size()) == origin &&
        value[origin.size()] == '/')
        return std::string(value);
    return {};
}

inline bool session_belongs_to_origin(int version, std::string_view saved_origin,
                                      std::string_view selected_origin) {
    return (version == 2 && saved_origin == selected_origin) ||
           (version == 1 && selected_origin == legacy_default_store_origin);
}

} // namespace kfc
