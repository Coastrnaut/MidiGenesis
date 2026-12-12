#pragma once
// Text helpers of the release gate checks (gate-evidence, quality-gate): word-phrase search with Unicode word and
// space classes, key-shaped token matching, list files and file hashes. Header-only; portable standard C++20; no
// process start, no network. Provenance: MG-858.
//
//   gatetext::WordPhrase    a Python `\b` + words joined by `\s+` pattern, re.IGNORECASE on ASCII words, searched in
//                         UTF-8 text with Python's Unicode word and space classes (approximated by tables)
//   gatetext::keyShaped*    the three key patterns of the quality gate, matched by literal prefix then their tail
//   gatetext::readListFile  NUL- or LF-separated list, order kept (git ls-files -z output)
//   gatetext::fileSha256    lower-case hex SHA-256 of a file's bytes
// The forbidden words and key prefixes are passed in as fragments joined at run time; this file holds none of them.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)

namespace mg::repo_check::gatetext {

// Decodes the code point that ends just before byte position pos (pos > 0). Invalid sequences give U+FFFD.
inline char32_t prevCodepoint(std::string_view s, std::size_t pos) {
    std::size_t start = pos - 1;
    int back = 0;
    while (start > 0 && back < 3 && (static_cast<unsigned char>(s[start]) & 0xC0) == 0x80) {
        --start;
        ++back;
    }
    const auto b0 = static_cast<unsigned char>(s[start]);
    std::size_t len = b0 < 0x80 ? 1 : (b0 >> 5) == 0x6 ? 2 : (b0 >> 4) == 0xE ? 3 : (b0 >> 3) == 0x1E ? 4 : 0;
    if (len == 0 || start + len != pos) return b0 < 0x80 ? b0 : 0xFFFD;
    if (len == 1) return b0;
    char32_t cp = b0 & (len == 2 ? 0x1F : len == 3 ? 0x0F : 0x07);
    for (std::size_t i = 1; i < len; ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[start + i]) & 0x3F);
    return cp;
}

// Decodes the code point starting at pos; sets len (1 for an invalid byte, which counts as U+FFFD).
inline char32_t codepointAt(std::string_view s, std::size_t pos, std::size_t& len) {
    const auto b0 = static_cast<unsigned char>(s[pos]);
    if (b0 < 0x80) {
        len = 1;
        return b0;
    }
    const std::size_t n = (b0 >> 5) == 0x6 ? 2 : (b0 >> 4) == 0xE ? 3 : (b0 >> 3) == 0x1E ? 4 : 0;
    if (n == 0 || pos + n > s.size()) {
        len = 1;
        return 0xFFFD;
    }
    char32_t cp = b0 & (n == 2 ? 0x1F : n == 3 ? 0x0F : 0x07);
    for (std::size_t i = 1; i < n; ++i) {
        const auto b = static_cast<unsigned char>(s[pos + i]);
        if ((b & 0xC0) != 0x80) {
            len = 1;
            return 0xFFFD;
        }
        cp = (cp << 6) | (b & 0x3F);
    }
    len = n;
    return cp;
}

// Python str `\w`: Unicode alphanumerics and '_'. ASCII exact; other code points are word characters except the
// punctuation, symbol, mark and space blocks listed here (an approximation; see plan.md Known issues).
inline bool isWordCp(char32_t c) {
    if (c < 0x80) return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    if (c <= 0xBF) return c == 0xAA || c == 0xB2 || c == 0xB3 || c == 0xB5 || c == 0xB9 || c == 0xBA || (c >= 0xBC && c <= 0xBE);
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2B9 && c <= 0x2BF) return true;
    if ((c >= 0x2C2 && c <= 0x2DF) || (c >= 0x2E5 && c <= 0x2FF) || (c >= 0x300 && c <= 0x36F)) return false;
    if (c >= 0x1680 && c <= 0x1680) return false;
    if (c >= 0x2000 && c <= 0x206F) return false;
    if (c >= 0x20A0 && c <= 0x20FF) return false;
    if (c >= 0x2100 && c <= 0x214F) return c == 0x2102 || c == 0x2107 || (c >= 0x210A && c <= 0x2113) || c == 0x2115 ||
                                            (c >= 0x2119 && c <= 0x211D) || c == 0x2124 || c == 0x2126 || c == 0x2128 ||
                                            (c >= 0x212A && c <= 0x212D) || (c >= 0x212F && c <= 0x2139) ||
                                            (c >= 0x213C && c <= 0x213F) || (c >= 0x2145 && c <= 0x2149) || c == 0x214E;
    if (c >= 0x2190 && c <= 0x245F) return false;
    if (c >= 0x2500 && c <= 0x27FF) return false;
    if (c >= 0x2900 && c <= 0x2BFF) return false;
    if (c >= 0x2E00 && c <= 0x2E7F) return false;
    if (c >= 0x3000 && c <= 0x303F) return c >= 0x3005 && c <= 0x3007;
    if (c >= 0xFE00 && c <= 0xFE0F) return false;
    if (c >= 0xFE30 && c <= 0xFE4F) return false;
    if (c >= 0xFF00 && c <= 0xFF0F) return false;
    if (c == 0xFEFF || c == 0xFFFD || (c >= 0xFFF0 && c <= 0xFFFF)) return false;
    if (c >= 0x1F000 && c <= 0x1FAFF) return false;
    return true;
}

// Python str `\s` (str.isspace plus the separators re treats as whitespace).
inline bool isSpaceCp(char32_t c) {
    return c == ' ' || (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x1F) || c == 0x85 || c == 0xA0 || c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

inline char lowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

// `\b` + re.escape(word1) + `\s+` + re.escape(word2) ... with re.IGNORECASE (ASCII words).
class WordPhrase {
public:
    // phrase: words separated by single spaces, lower case (joined from fragments by the caller).
    explicit WordPhrase(std::string phrase) {
        std::size_t start = 0;
        while (true) {
            const auto sp = phrase.find(' ', start);
            words_.push_back(phrase.substr(start, sp == std::string::npos ? std::string::npos : sp - start));
            if (sp == std::string::npos) break;
            start = sp + 1;
        }
    }
    // True when the pattern matches anywhere in text (re.search).
    bool search(std::string_view text) const {
        const std::string& first = words_.front();
        if (first.empty() || text.size() < first.size()) return false;
        const char f = first[0];
        for (std::size_t i = 0; i + first.size() <= text.size(); ++i) {
            if (lowerAscii(text[i]) != f) continue;
            if (matchAt(text, i)) return true;
        }
        return false;
    }

private:
    bool wordAt(std::string_view text, std::size_t pos, const std::string& w) const {
        if (pos + w.size() > text.size()) return false;
        for (std::size_t k = 0; k < w.size(); ++k)
            if (lowerAscii(text[pos + k]) != w[k]) return false;
        return true;
    }
    bool matchAt(std::string_view text, std::size_t i) const {
        // \b before the first word: the first character is a word character, so the previous one must not be.
        const bool firstIsWord = isWordCp(static_cast<unsigned char>(words_.front()[0]));
        const bool prevIsWord = i > 0 && isWordCp(prevCodepoint(text, i));
        if (firstIsWord == prevIsWord) return false;
        std::size_t pos = i;
        for (std::size_t w = 0; w < words_.size(); ++w) {
            if (w > 0) {
                std::size_t spaces = 0;
                while (pos < text.size()) {
                    std::size_t len = 0;
                    const char32_t cp = codepointAt(text, pos, len);
                    if (!isSpaceCp(cp)) break;
                    pos += len;
                    ++spaces;
                }
                if (spaces == 0) return false;
            }
            if (!wordAt(text, pos, words_[w])) return false;
            pos += words_[w].size();
        }
        return true;
    }

    std::vector<std::string> words_;
};

inline bool isLowerAlnum(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }
inline bool isTokenChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

// prefix + [a-z0-9]{3,} + '-' + [A-Za-z0-9_-]{20,}  (prefix joined from fragments by the caller).
inline bool keyTokenSearch(std::string_view text, std::string_view prefix) {
    for (auto p = text.find(prefix); p != std::string_view::npos; p = text.find(prefix, p + 1)) {
        std::size_t q = p + prefix.size();
        std::size_t run = 0;
        while (q < text.size() && isLowerAlnum(text[q])) {
            ++q;
            ++run;
        }
        if (run < 3 || q >= text.size() || text[q] != '-') continue;
        ++q;
        std::size_t tail = 0;
        while (q < text.size() && isTokenChar(text[q]) && tail < 20) {
            ++q;
            ++tail;
        }
        if (tail >= 20) return true;
    }
    return false;
}

// head + optional one of kinds + tail (private-key armour; parts joined from fragments by the caller).
inline bool armourSearch(std::string_view text, std::string_view head, const std::vector<std::string>& kinds,
                         std::string_view tail) {
    for (auto p = text.find(head); p != std::string_view::npos; p = text.find(head, p + 1)) {
        const std::size_t q = p + head.size();
        if (text.substr(q, tail.size()) == tail) return true;
        for (const auto& k : kinds)
            if (text.substr(q, k.size()) == k && text.substr(q + k.size(), tail.size()) == tail) return true;
    }
    return false;
}

// \b + prefix + [0-9A-Z]{16} + \b  (prefix of word characters joined from fragments by the caller).
inline bool accessKeySearch(std::string_view text, std::string_view prefix) {
    for (auto p = text.find(prefix); p != std::string_view::npos; p = text.find(prefix, p + 1)) {
        if (p > 0 && isWordCp(prevCodepoint(text, p))) continue;
        std::size_t q = p + prefix.size();
        std::size_t n = 0;
        while (n < 16 && q < text.size() && ((text[q] >= '0' && text[q] <= '9') || (text[q] >= 'A' && text[q] <= 'Z'))) {
            ++q;
            ++n;
        }
        if (n < 16) continue;
        if (q < text.size()) {
            std::size_t len = 0;
            if (isWordCp(codepointAt(text, q, len))) continue;
        }
        return true;
    }
    return false;
}

// NUL-separated when the text holds a NUL, otherwise LF/CRLF separated; empty entries dropped, order kept.
inline std::vector<std::string> splitList(std::string_view text) {
    std::vector<std::string> out;
    const char sep = text.find('\0') != std::string_view::npos ? '\0' : '\n';
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find(sep, start);
        if (end == std::string_view::npos) end = text.size();
        std::string item(text.substr(start, end - start));
        if (sep == '\n' && !item.empty() && item.back() == '\r') item.pop_back();
        if (!item.empty()) out.push_back(std::move(item));
        start = end + 1;
    }
    return out;
}

inline std::optional<std::string> readBytes(const std::filesystem::path& p) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

inline std::optional<std::string> fileSha256(const std::filesystem::path& p) {
    const auto bytes = readBytes(p);
    if (!bytes) return std::nullopt;
    return mg::sha256Hex(std::string(*bytes));
}

}  // namespace mg::repo_check::gatetext
