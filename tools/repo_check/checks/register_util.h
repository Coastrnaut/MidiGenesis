#pragma once
// Helpers for the register checks (research register, source register, research review, protocol): a match anchored
// with '$' that also accepts a final line feed, and a string-keyed counter that keeps first-insertion order.
// Header-only, standard C++20; no subcommand is registered here. Provenance: MG-854.
#include <algorithm>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "checks/note_text.h"

namespace mg::repo_check::regutil {

// Python re.match/fullmatch of a pattern that ends in '$': '$' also matches just before a final '\n'.
inline bool matchDollar(const std::regex& re, const std::string& s) {
    if (std::regex_match(s, re)) return true;
    return !s.empty() && s.back() == '\n' && std::regex_match(s.substr(0, s.size() - 1), re);
}

// A Counter/dict keyed by string that keeps first-insertion order.
template <typename V>
class Ordered {
public:
    V& operator[](const std::string& k) {
        auto it = index_.find(k);
        if (it == index_.end()) {
            index_[k] = keys_.size();
            keys_.push_back(k);
            vals_.emplace_back();
            return vals_.back();
        }
        return vals_[it->second];
    }
    bool contains(const std::string& k) const { return index_.count(k) != 0; }
    const V& at(const std::string& k) const { return vals_[index_.at(k)]; }
    const std::vector<std::string>& keys() const { return keys_; }
    std::size_t size() const { return keys_.size(); }

private:
    std::map<std::string, std::size_t> index_;
    std::vector<std::string> keys_;
    std::vector<V> vals_;
};

inline std::string pad3(long long n) {
    std::string s = std::to_string(n);
    while (s.size() < 3) s = "0" + s;
    return s;
}

// Splits printed output into lines (the last empty piece dropped).
inline std::vector<std::string> outputLines(const std::string& out) {
    std::vector<std::string> lines = notetext::splitNl(out);
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

inline bool anyContains(const std::vector<std::string>& lines, std::string_view needle) {
    for (const auto& l : lines)
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

// Python 3 `\w` for one code point, approximated: ASCII alphanumerics and "_", and every non-ASCII code point except
// punctuation, symbol and combining-mark blocks (plan Assumption A1).
inline bool wordChar(char32_t c) {
    if (c < 0x80) return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    if (c <= 0xBF) return c == 0xAA || c == 0xB2 || c == 0xB3 || c == 0xB5 || c == 0xB9 || c == 0xBA || c == 0xBC ||
                          c == 0xBD || c == 0xBE;
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x0300 && c <= 0x036F) return false;  // combining marks are not alphanumeric
    if (c >= 0x2000 && c <= 0x206F) return false;  // general punctuation
    if (c >= 0x20A0 && c <= 0x20FF) return false;  // currency, combining marks for symbols
    if (c >= 0x2190 && c <= 0x2BFF) return false;  // arrows, math operators, technical, box drawing, symbols
    if (c >= 0x3000 && c <= 0x303F) return false;  // CJK punctuation
    if (c >= 0xFE30 && c <= 0xFE4F) return false;
    return true;
}

}  // namespace mg::repo_check::regutil
