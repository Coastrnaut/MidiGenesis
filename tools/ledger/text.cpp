// Text helpers reproducing Python behaviour (MG-837, R6-261). See text.h.
#include "text.h"

#include "midigenesis/core/platform.h"

#include <fstream>
#include <iterator>

namespace mgledger {

std::optional<std::string> readFileBytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return std::nullopt;
    return s;
}

bool writeFileBytes(const std::filesystem::path& p, std::string_view bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    return static_cast<bool>(out);
}

std::string universalNewlines(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

namespace {

// Decode one UTF-8 sequence strictly; returns false on error and sets len to the bytes to skip for "replace".
bool utf8One(std::string_view s, size_t i, char32_t& cp, size_t& len) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        cp = c;
        len = 1;
        return true;
    }
    int n;
    char32_t v;
    unsigned char lo = 0x80, hi = 0xBF;
    if (c >= 0xC2 && c <= 0xDF) {
        n = 1;
        v = c & 0x1F;
    } else if (c >= 0xE0 && c <= 0xEF) {
        n = 2;
        v = c & 0x0F;
        if (c == 0xE0) lo = 0xA0;
        if (c == 0xED) hi = 0x9F;  // no surrogates
    } else if (c >= 0xF0 && c <= 0xF4) {
        n = 3;
        v = c & 0x07;
        if (c == 0xF0) lo = 0x90;
        if (c == 0xF4) hi = 0x8F;
    } else {
        len = 1;
        return false;
    }
    size_t k = 1;
    for (; k <= static_cast<size_t>(n); ++k) {
        if (i + k >= s.size()) break;
        unsigned char d = static_cast<unsigned char>(s[i + k]);
        unsigned char l = (k == 1) ? lo : 0x80, h = (k == 1) ? hi : 0xBF;
        if (d < l || d > h) break;
        v = (v << 6) | (d & 0x3F);
    }
    if (k <= static_cast<size_t>(n)) {
        len = k;  // maximal subpart, as Python's decoder
        return false;
    }
    cp = v;
    len = static_cast<size_t>(n) + 1;
    return true;
}

const char32_t kCp1252[32] = {0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
                              0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0,      0x017D, 0,
                              0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
                              0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0,      0x017E, 0x0178};

void appendUtf8(std::string& out, char32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

}  // namespace

std::optional<std::u32string> decodeUtf8Strict(std::string_view s) {
    std::u32string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        char32_t cp = 0;
        size_t len = 0;
        if (!utf8One(s, i, cp, len)) return std::nullopt;
        out.push_back(cp);
        i += len;
    }
    return out;
}

std::u32string decodeUtf8Replace(std::string_view s) {
    std::u32string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        char32_t cp = 0;
        size_t len = 0;
        if (utf8One(s, i, cp, len)) out.push_back(cp);
        else out.push_back(0xFFFD);
        i += len;
    }
    return out;
}

std::optional<std::u32string> decodeCp1252(std::string_view s) {
    std::u32string out;
    out.reserve(s.size());
    for (char ch : s) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 0x80 && c < 0xA0) {
            char32_t m = kCp1252[c - 0x80];
            if (!m) return std::nullopt;
            out.push_back(m);
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::u32string wtf8ToU32(std::string_view s) {
    std::u32string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(c);
            ++i;
            continue;
        }
        int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
        char32_t cp = c & (n == 3 ? 0x07u : n == 2 ? 0x0Fu : 0x1Fu);
        ++i;
        for (int k = 0; k < n && i < s.size(); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3Fu);
        out.push_back(cp);
    }
    return out;
}

std::string u32ToWtf8(std::u32string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char32_t c : s) appendUtf8(out, c);
    return out;
}

std::optional<std::string> encodeStdout(std::u32string_view s) {
    std::string out;
    out.reserve(s.size());
    if constexpr (mg::platform::kWindows) {  // Python's console encoding on Windows: cp1252
        for (char32_t c : s) {
            if (c < 0x80 || (c >= 0xA0 && c <= 0xFF)) {
                out.push_back(static_cast<char>(static_cast<unsigned char>(c)));
                continue;
            }
            bool found = false;
            for (unsigned k = 0; k < 32; ++k) {
                if (kCp1252[k] && kCp1252[k] == c) {
                    out.push_back(static_cast<char>(static_cast<unsigned char>(0x80 + k)));
                    found = true;
                    break;
                }
            }
            if (!found) return std::nullopt;
        }
    } else {
        for (char32_t c : s) {
            if (c >= 0xD800 && c <= 0xDFFF) return std::nullopt;
            appendUtf8(out, c);
        }
    }
    return out;
}

std::optional<std::u32string> decodeLocale(std::string_view s) {
    if constexpr (mg::platform::kWindows) return decodeCp1252(s);
    else return decodeUtf8Strict(s);
}

bool isPySpace(char32_t c) {
    return (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0 || c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

bool isPyDigit(char32_t c) {
    return c >= '0' && c <= '9';
}

bool isPyWord(char32_t c) {
    if (c < 0x80) return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    if (c < 0xA0) return false;  // C1 controls
    if (c < 0xC0) {
        switch (c) {
        case 0xAA: case 0xB2: case 0xB3: case 0xB5: case 0xB9: case 0xBA: case 0xBC: case 0xBD: case 0xBE: return true;
        default: return false;
        }
    }
    if (c == 0xD7 || c == 0xF7) return false;
    if ((c >= 0x02C2 && c <= 0x02C5) || (c >= 0x02D2 && c <= 0x02DF)) return false;
    if (c >= 0x2000 && c <= 0x2BFF) {
        if (c == 0x2071 || c == 0x207F || (c >= 0x2070 && c <= 0x2079) || (c >= 0x2080 && c <= 0x2089) ||
            (c >= 0x2090 && c <= 0x209C))
            return true;
        if (c >= 0x2150 && c <= 0x2189) return true;
        if (c >= 0x2460 && c <= 0x249B) return true;
        if (c >= 0x24EA && c <= 0x24FF) return true;
        return false;
    }
    if (c <= 0x3004 && c >= 0x3000) return false;
    if (c >= 0x3008 && c <= 0x3020) return false;
    if (c == 0x3030 || (c >= 0x303D && c <= 0x303F)) return false;
    if (c >= 0xD800 && c <= 0xF8FF) return false;
    if (c >= 0xFE30 && c <= 0xFE6F) return false;
    if ((c >= 0xFF01 && c <= 0xFF0F) || (c >= 0xFF1A && c <= 0xFF20) || (c >= 0xFF3B && c <= 0xFF40) ||
        (c >= 0xFF5B && c <= 0xFF65))
        return false;
    if (c >= 0xFFF0 && c <= 0xFFFF) return false;
    if (c >= 0x1F000 && c <= 0x1FAFF) return false;
    if (c >= 0xF0000) return false;
    return true;
}

bool isPyPrintable(char32_t c) {
    if (c < 0x20 || (c >= 0x7F && c <= 0xA0) || c == 0xAD) return false;
    if (c == 0x1680 || (c >= 0x2000 && c <= 0x200F) || (c >= 0x2028 && c <= 0x202F) || (c >= 0x205F && c <= 0x206F))
        return false;
    if (c == 0x3000 || (c >= 0xD800 && c <= 0xF8FF) || c == 0xFEFF || (c >= 0xFFF0 && c <= 0xFFFB) || c == 0xFFFE ||
        c == 0xFFFF)
        return false;
    if (c >= 0xE0000) return false;
    return c <= 0x10FFFF;
}

std::u32string pyStrip(std::u32string_view s) {
    size_t a = 0, b = s.size();
    while (a < b && isPySpace(s[a])) ++a;
    while (b > a && isPySpace(s[b - 1])) --b;
    return std::u32string(s.substr(a, b - a));
}

std::u32string pyLower(std::u32string_view s) {
    std::u32string out(s);
    for (auto& c : out) {
        if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) c += 0x20;
    }
    return out;
}

std::vector<std::u32string> pySplitWs(std::u32string_view s) {
    std::vector<std::u32string> out;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && isPySpace(s[i])) ++i;
        if (i >= s.size()) break;
        size_t j = i;
        while (j < s.size() && !isPySpace(s[j])) ++j;
        out.emplace_back(s.substr(i, j - i));
        i = j;
    }
    return out;
}

}  // namespace mgledger
