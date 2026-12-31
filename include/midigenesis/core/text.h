#pragma once
// Shared ASCII string helpers (MG-1023, Round 8 F08-1). Part of mg_core: no Qt, no locale, no I/O, never throws.
#include <optional>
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

// MG-4869: the text as UTF-8 when it is UTF-16: with a byte order mark, or without one when every other byte is zero (Latin letters).
// A half pair becomes U+FFFD; zeros at the end go. nullopt for any other text.
inline std::optional<std::string> utf16Text(std::string_view s) {
    const auto at = [&s](std::size_t i) { return static_cast<unsigned char>(s[i]); };
    if (s.size() < 2 || s.size() % 2 != 0) return std::nullopt;
    bool little = at(0) == 0xFF && at(1) == 0xFE;
    const bool big = at(0) == 0xFE && at(1) == 0xFF;
    if (little || big) {
        s.remove_prefix(2);
    } else {
        std::size_t end = s.size();
        if (end >= 2 && at(end - 1) == 0 && at(end - 2) == 0) end -= 2;
        if (end < 4) return std::nullopt;
        little = at(1) == 0;
        for (std::size_t i = 0; i < end; ++i)
            if ((at(i) == 0) != ((i % 2 == 1) == little)) return std::nullopt;
    }
    const auto unit = [&](std::size_t i) { return static_cast<unsigned long>(little ? at(i) | (at(i + 1) << 8) : (at(i) << 8) | at(i + 1)); };
    std::string out;
    for (std::size_t i = 0; i + 1 < s.size(); i += 2) {
        unsigned long c = unit(i);
        if (c >= 0xD800 && c <= 0xDFFF) {
            const unsigned long low = c < 0xDC00 && i + 3 < s.size() ? unit(i + 2) : 0;
            if (low >= 0xDC00 && low <= 0xDFFF) c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00), i += 2;
            else c = 0xFFFD;
        }
        const auto tail = [&](int shift) { out.push_back(static_cast<char>(0x80 | ((c >> shift) & 0x3F))); };
        if (c < 0x80) out.push_back(static_cast<char>(c));
        else if (c < 0x800) out.push_back(static_cast<char>(0xC0 | (c >> 6))), tail(0);
        else if (c < 0x10000) out.push_back(static_cast<char>(0xE0 | (c >> 12))), tail(6), tail(0);
        else out.push_back(static_cast<char>(0xF0 | (c >> 18))), tail(12), tail(6), tail(0);
    }
    while (!out.empty() && out.back() == '\0') out.pop_back();
    return out;
}

// MG-4869: whether the text seems to be Japanese in the encoding Shift JIS, which is not read: it is no valid UTF-8, all of it is
// Shift JIS, and it has a Japanese syllable sign or two Chinese characters in a row. Names with accents in Latin-1 rarely pass.
inline bool looksShiftJis(std::string_view s) {
    if (isValidUtf8(s)) return false;
    bool sign = false, before = false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto lead = static_cast<unsigned char>(s[i]);
        if (lead < 0x80 || (lead >= 0xA1 && lead <= 0xDF)) {  // one byte: ASCII or a narrow syllable sign
            before = false;
            continue;
        }
        if (lead == 0x80 || lead == 0xA0 || lead > 0xFC || i + 1 >= s.size()) return false;
        const auto trail = static_cast<unsigned char>(s[++i]);
        if (trail < 0x40 || trail == 0x7F || trail > 0xFC) return false;
        const bool pair = lead <= 0x9F;
        sign = sign || lead == 0x82 || lead == 0x83 || (pair && before);
        before = pair;
    }
    return sign;
}

// MG-4869: a text of a MIDI file as valid UTF-8, read as UTF-8, UTF-16 or Latin-1.
inline std::string fileText(std::string_view s) {
    if (auto wide = utf16Text(s)) return *wide;
    return readableText(s);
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
