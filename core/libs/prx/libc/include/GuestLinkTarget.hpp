#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace GuestLinkTarget {

inline constexpr std::string_view Prefix = ".anyps5-guest-link/";

inline bool NeedsEncoding(std::string_view target) {
    return !target.empty() && target.front() == '/';
}

inline std::string Encode(std::string_view target) {
    constexpr char digits[] = "0123456789ABCDEF";
    std::string encoded(Prefix);
    for (const unsigned char c : target) {
        const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        if (plain) {
            encoded.push_back(static_cast<char>(c));
        } else {
            encoded.push_back('%');
            encoded.push_back(digits[c >> 4]);
            encoded.push_back(digits[c & 15]);
        }
    }
    return encoded;
}

inline std::optional<std::string> Decode(std::string_view stored) {
    if (stored.substr(0, Prefix.size()) != Prefix) return std::nullopt;
    const auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::string decoded;
    for (std::size_t i = Prefix.size(); i < stored.size(); ++i) {
        if (stored[i] != '%') {
            decoded.push_back(stored[i]);
            continue;
        }
        if (i + 2 >= stored.size()) return std::nullopt;
        const int high = hex(stored[i + 1]);
        const int low = hex(stored[i + 2]);
        if (high < 0 || low < 0) return std::nullopt;
        decoded.push_back(static_cast<char>(high * 16 + low));
        i += 2;
    }
    return decoded;
}

}
