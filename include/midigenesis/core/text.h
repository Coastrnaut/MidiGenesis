#pragma once
// Shared ASCII string helpers (MG-1023, Round 8 F08-1). Part of mg_core: no Qt, no locale, no I/O, never throws.
#include <string>
#include <string_view>
#include <vector>

namespace mg::text {

// Maps A-Z to a-z only (the "C" locale tolower, which the product never changes).
inline std::string asciiLower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

// Removes " \t\n\r\f\v" from both ends.
inline std::string trim(std::string_view s) {
    constexpr std::string_view ws = " \t\n\r\f\v";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string_view::npos) return {};
    const auto e = s.find_last_not_of(ws);
    return std::string(s.substr(b, e - b + 1));
}

// Keeps empty fields; split("", c) is {""}.
inline std::vector<std::string> split(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (true) {
        const auto p = s.find(sep, start);
        if (p == std::string_view::npos) {
            out.emplace_back(s.substr(start));
            return out;
        }
        out.emplace_back(s.substr(start, p - start));
        start = p + 1;
    }
}

inline std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

// Replaces every non-overlapping occurrence, left to right; an empty `from` returns the input.
inline std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

// Replaces only "\r\n" with "\n"; a lone '\r' is kept.
inline std::string crlfToLf(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out.push_back(s[i]);
    }
    return out;
}

// Offset of the first byte that does not start a valid UTF-8 sequence (MG-1024): no overlong forms, no surrogates
// (U+D800..U+DFFF), nothing above U+10FFFF, no truncated sequence. std::string_view::npos when the text is valid.
inline std::size_t firstInvalidUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = 0;
        unsigned long cp = 0;
        if (c < 0x80) {
            ++i;
            continue;
        }
        if ((c & 0xE0) == 0xC0) {
            len = 2;
            cp = c & 0x1Fu;
        } else if ((c & 0xF0) == 0xE0) {
            len = 3;
            cp = c & 0x0Fu;
        } else if ((c & 0xF8) == 0xF0) {
            len = 4;
            cp = c & 0x07u;
        } else {
            return i;
        }
        if (i + len > s.size()) return i;
        for (std::size_t k = 1; k < len; ++k) {
            const auto cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return i;
            cp = (cp << 6) | (cc & 0x3Fu);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000)) return i;  // overlong
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return i;
        i += len;
    }
    return std::string_view::npos;
}

inline bool isValidUtf8(std::string_view s) { return firstInvalidUtf8(s) == std::string_view::npos; }

// The text as it is when it is valid UTF-8, else read as Latin-1 (one byte per letter, as older programs write it).
inline std::string readableText(std::string_view s) {
    if (isValidUtf8(s)) return std::string(s);
    std::string out;
    for (const char c : s) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x80) { out.push_back(c); continue; }
        out.push_back(static_cast<char>(0xC0 | (b >> 6)));
        out.push_back(static_cast<char>(0x80 | (b & 0x3F)));
    }
    return out;
}

// Control characters and line breaks (also U+0080..U+009F, U+2028 and U+2029) become a blank; valid UTF-8, trimmed.
inline std::string oneLine(std::string_view raw) {
    const std::string s = readableText(raw);
    const auto at = [&s](std::size_t i) { return static_cast<unsigned char>(s[i]); };
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const bool twoByteControl = at(i) == 0xC2 && at(i + 1) < 0xA0;
        const bool lineSeparator = at(i) == 0xE2 && at(i + 1) == 0x80 && (at(i + 2) == 0xA8 || at(i + 2) == 0xA9);
        if (at(i) < 0x20 || at(i) == 0x7F || twoByteControl || lineSeparator) {
            out.push_back(' ');
            i += lineSeparator ? 2 : twoByteControl ? 1 : 0;
        } else {
            out.push_back(s[i]);
        }
    }
    return trim(out);
}

// At most `maxBytes` of valid UTF-8, cut between two letters.
inline std::string cutBetweenLetters(std::string s, std::size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    std::size_t end = maxBytes;
    while (end > 0 && (static_cast<unsigned char>(s[end]) & 0xC0) == 0x80) --end;
    return trim(std::string_view(s).substr(0, end));
}

}  // namespace mg::text
